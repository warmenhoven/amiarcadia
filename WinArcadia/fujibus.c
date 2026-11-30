#ifdef _WIN64

// FujiBus/SLIP codec; the ESP32's FujiBus implementation is the source of truth.
#include "fujibus.h"
#include <string.h>

enum {
    SLIP_END     = 0xC0,
    SLIP_ESCAPE  = 0xDB,
    SLIP_ESC_END = 0xDC,
    SLIP_ESC_ESC = 0xDD,
};

// Field size and count, indexed by descr & 0x07.
static const uint8_t fb_field_size[8]  = {0, 1, 1, 1, 1, 2, 2, 4};
static const uint8_t fb_field_count[8] = {0, 1, 2, 3, 4, 1, 2, 1};

#define FB_DESCR_ADDTL_MASK 0x80
#define FB_DESCR_COUNT_MASK 0x07
#define FB_MAX_DESCRIPTORS  16 /* defensive cap on a malformed/hostile reply */

// 8-bit sum with end-around carry, over the packet with its checksum byte 0.
static uint8_t fb_checksum(const uint8_t *buf, size_t n)
{   uint16_t c = 0;
    size_t   i;

    for (i = 0; i < n; i++)
    {   c += buf[i];
        c = (uint16_t) ((c >> 8) + (c & 0xFF));
    }
    return (uint8_t) c;
}

size_t fujibus_build_request(uint8_t device, uint8_t command,
                              const fb_param_t *params, unsigned nparams,
                              const uint8_t *payload, uint16_t payload_len,
                              uint8_t *out, size_t out_cap)
{   uint8_t  b, d,
             descr[FB_MAX_DESCRIPTORS];
    unsigned i;
    size_t   ii,
             w;

    // SLIP encoding grows the data, so build unescaped here first.
    uint8_t pkt[384];
    size_t off = 6; // header size

    if (nparams > 0) {
        if (nparams > FB_MAX_DESCRIPTORS)
            return 0;

        // One descriptor per param: the ESP32 accepts any legal chain, though its own
        // encoder groups same-size params.
        for (i = 0; i < nparams; i++) {
            uint8_t size = params[i].size;
            if (size != 1 && size != 2 && size != 4)
                return 0;
            d = 1;
            if (size > 1) d += 0x04;
            if (size > 2) d += 0x02;
            descr[i] = (uint8_t)(d | ((i + 1 < nparams) ? FB_DESCR_ADDTL_MASK : 0));
        }

        pkt[5] = descr[0]; // first descriptor lives in the header
        for (i = 1; i < nparams; i++) {
            if (off >= sizeof(pkt)) return 0;
            pkt[off++] = descr[i];
        }
        for (i = 0; i < nparams; i++) {
            uint8_t size = params[i].size;
            uint32_t v = params[i].value;
            if (off + size > sizeof(pkt)) return 0;
            for (b = 0; b < size; b++)
                pkt[off++] = (uint8_t)((v >> (8 * b)) & 0xFF);
        }
    } else {
        pkt[5] = 0;
    }

    if (payload_len) {
        if (off + payload_len > sizeof(pkt)) return 0;
        memcpy(&pkt[off], payload, payload_len);
        off += payload_len;
    }

    if (off > 0xFFFF) return 0;
    pkt[0] = device;
    pkt[1] = command;
    pkt[2] = (uint8_t)(off & 0xFF);
    pkt[3] = (uint8_t)((off >> 8) & 0xFF);
    pkt[4] = 0;
    pkt[4] = fb_checksum(pkt, off);

    w = 0;
    if (w >= out_cap) return 0;
    out[w++] = SLIP_END;
    for (ii = 0; ii < off; ii++) {
        uint8_t v = pkt[ii];
        if (v == SLIP_END || v == SLIP_ESCAPE) {
            if (w + 2 > out_cap) return 0;
            out[w++] = SLIP_ESCAPE;
            out[w++] = (v == SLIP_END) ? SLIP_ESC_END : SLIP_ESC_ESC;
        } else {
            if (w + 1 > out_cap) return 0;
            out[w++] = v;
        }
    }
    if (w + 1 > out_cap) return 0;
    out[w++] = SLIP_END;

    return w;
}

bool fujibus_parse_reply(const uint8_t *in_const, size_t in_len, fb_reply_t *reply)
{
    // Decoding only shrinks the data, so it runs in place in the caller's buffer.
    uint16_t length;
    uint8_t  ck1, ck2,
             dsc,
             descr[FB_MAX_DESCRIPTORS],
             device,
             command;
    uint8_t* in = (uint8_t*) in_const;
    size_t   decoded_len,
             offset,
             r, w;
    unsigned count,
             f, i,
             idx,
             ndescr,
             size;

    // The frame starts at the first END; the caller must already have cut the buffer at
    // the closing END.
    size_t start = 0;
    while (start < in_len && in[start] != SLIP_END)
        start++;
    if (start == in_len)
        return false;
    if (in_len - start < 6 + 2) // sizeof(fujibus_header) + 2
        return false;
    if (in[in_len - 1] != SLIP_END)
        return false;

    r = start + 1;
    w = 0;
    while (r < in_len && in[r] != SLIP_END) {
        uint8_t v = in[r];
        if (v == SLIP_ESCAPE) {
            r++;
            if (r >= in_len)
                break; // truncated escape
            v = in[r];
            if (v == SLIP_ESC_END)
                in[w++] = SLIP_END;
            else if (v == SLIP_ESC_ESC)
                in[w++] = SLIP_ESCAPE;
            // else: drop a malformed escape, as the ESP32 does
        } else {
            in[w++] = v;
        }
        r++;
    }
    decoded_len = w;
    if (decoded_len < 6)
        return false;

    length = (uint16_t) (in[2] | (in[3] << 8));
    if (length != decoded_len)
        return false;

    ck1 = in[4];
    in[4] = 0;
    ck2 = fb_checksum(in, decoded_len);
    if (ck1 != ck2)
        return false;

    device = in[0];
    command = in[1];

    // First descriptor in the header, more after it while bit 7 is set, then the param
    // values, then payload.
    ndescr = 0;
    dsc = in[5];
    descr[ndescr++] = dsc;
    offset = 6;
    while (dsc & FB_DESCR_ADDTL_MASK) {
        if (ndescr >= FB_MAX_DESCRIPTORS)
            return false;
        if (offset >= decoded_len)
            return false;
        dsc = in[offset++];
        descr[ndescr++] = dsc;
    }

    for (i = 0; i < ndescr; i++) {
        idx = descr[i] & FB_DESCR_COUNT_MASK;
        count = fb_field_count[idx];
        size = fb_field_size[idx];
        for (f = 0; f < count; f++) {
            if (offset + size > decoded_len)
                return false;
            offset += size;
        }
    }

    reply->device = device;
    reply->command = command;
    reply->data = (offset < decoded_len) ? &in[offset] : NULL;
    reply->data_len = (uint16_t)(decoded_len - offset);
    return true;
}

// ---------------------------------------------------------------------
// Self-test
// ---------------------------------------------------------------------

static bool fb_bytes_eq(const uint8_t *a, const uint8_t *b, size_t n)
{
    return memcmp(a, b, n) == 0;
}

bool fujibus_selftest(void)
{   uint8_t    decoded[6 + FUJI_ADAPTERCONFIG_EXTENDED_SIZE],
               frame[2 + 2 * sizeof(decoded)],
               frame2[sizeof(decoded) + 2],
               buf[512];
    uint16_t   len;
    int        i;
    size_t     ii, w;
    fb_reply_t reply;

    // GET_ADAPTERCONFIG_EXTENDED to Fuji, no params:
    //   decoded: 70 C4 06 00 3B 00  (device, cmd, len=6 LE, checksum, descr=0)
    //   on wire: C0 70 C4 06 00 3B 00 C0
    static const uint8_t want_getcfg[] = {
        0xC0, 0x70, 0xC4, 0x06, 0x00, 0x3B, 0x00, 0xC0,
    };
    size_t n = fujibus_build_request(FUJI_DEVICEID_FUJINET,
                                      CMD_FUJI_GET_ADAPTERCONFIG_EXTENDED,
                                      NULL, 0, NULL, 0, buf, sizeof(buf));
    if (n != sizeof(want_getcfg) || !fb_bytes_eq(buf, want_getcfg, n))
        return false;

    // Bare ACK reply: C0 70 06 06 00 7C 00 C0 (device 0x70 echoed, no data).
    {
        uint8_t frame[] = {0xC0, 0x70, 0x06, 0x06, 0x00, 0x7C, 0x00, 0xC0};
        fb_reply_t reply;
        if (!fujibus_parse_reply(frame, sizeof(frame), &reply))
            return false;
        if (reply.device != FUJI_DEVICEID_FUJINET || reply.command != CMD_FUJI_ACK)
            return false;
        if (reply.data_len != 0)
            return false;
    }

    // Bare NAK reply: C0 70 15 06 00 8B 00 C0.
    {
        uint8_t frame[] = {0xC0, 0x70, 0x15, 0x06, 0x00, 0x8B, 0x00, 0xC0};
        fb_reply_t reply;
        if (!fujibus_parse_reply(frame, sizeof(frame), &reply))
            return false;
        if (reply.command != CMD_FUJI_NAK)
            return false;
    }

    // A 246-byte ACK carrying a 240-byte AdapterConfigExtended-sized payload.
    {
        decoded[0] = FUJI_DEVICEID_FUJINET;
        decoded[1] = CMD_FUJI_ACK;
        len = sizeof(decoded);
        decoded[2] = (uint8_t) (len & 0xFF);
        decoded[3] = (uint8_t) (len >> 8);
        decoded[4] = 0;
        decoded[5] = 0;
        for (i = 0; i < FUJI_ADAPTERCONFIG_EXTENDED_SIZE; i++)
            decoded[6 + i] = 0xA5;
        decoded[4] = fb_checksum(decoded, sizeof(decoded));

        w = 0;
        frame[w++] = SLIP_END;
        for (ii = 0; ii < sizeof(decoded); ii++) {
            uint8_t v = decoded[ii];
            if (v == SLIP_END || v == SLIP_ESCAPE) {
                frame[w++] = SLIP_ESCAPE;
                frame[w++] = (v == SLIP_END) ? SLIP_ESC_END : SLIP_ESC_ESC;
            } else {
                frame[w++] = v;
            }
        }
        frame[w++] = SLIP_END;

        if (!fujibus_parse_reply(frame, w, &reply))
            return false;
        if (reply.data_len != FUJI_ADAPTERCONFIG_EXTENDED_SIZE)
            return false;
        for (i = 0; i < FUJI_ADAPTERCONFIG_EXTENDED_SIZE; i++)
            if (reply.data[i] != 0xA5)
                return false;
    }

    // The ESP32's reference vector: 5xu8 + 1xu16 params, no payload, grouped
    // [4xu8],[1xu8],[1xu16] -> descriptors 0x84,0x81,0x05;
    // decoded: 70 C4 0F 00 <ck> 84 81 05 01 02 03 04 05 CD AB (len=15).
    {
        uint8_t decoded[] = {
            0x70, 0xC4, 0x0F, 0x00, 0x00, 0x84,
            0x81, 0x05,
            0x01, 0x02, 0x03, 0x04, 0x05, 0xCD, 0xAB,
        };
        decoded[4] = fb_checksum(decoded, sizeof(decoded));

        frame2[0] = SLIP_END;
        memcpy(&frame2[1], decoded, sizeof(decoded));
        frame2[sizeof(frame2) - 1] = SLIP_END;

        if (!fujibus_parse_reply(frame2, sizeof(frame2), &reply))
            return false;
        if (reply.data_len != 0) // all 15 bytes were header+descriptors+params
            return false;
    }

    // Corrupted checksum must be rejected.
    {
        uint8_t frame[] = {0xC0, 0x70, 0x06, 0x06, 0x00, 0x00, 0x00, 0xC0};
        fb_reply_t reply;
        if (fujibus_parse_reply(frame, sizeof(frame), &reply))
            return false;
    }

    return true;
}

#endif // _WIN64
