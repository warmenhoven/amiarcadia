#ifdef _WIN64

#define WIN32_LEAN_AND_MEAN

#if _MSC_VER >= 1400
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <winsock2.h>
#endif

#include <windows.h>

#if _MSC_VER < 1400
    #include "ws2tcpip.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// stdbool.h
typedef unsigned char bool;
#define true 1
#define false 0

// stdint.h
typedef signed char     int8_t;
typedef unsigned char   uint8_t;
typedef signed short    int16_t;
typedef unsigned short  uint16_t;
typedef signed long     int32_t;
typedef unsigned long   uint32_t;
#ifdef _MSC_VER
typedef signed __int64   int64_t;
typedef unsigned __int64 uint64_t;
#else
typedef signed long long int64_t;
typedef unsigned long long uint64_t;
#endif
typedef unsigned char   uint8_t;
typedef unsigned short  uint_least16_t;
typedef unsigned long   uint_least32_t;
#define INT8_MIN    (-127 - 1)
#define INT8_MAX    127
#define UINT8_MAX   255
#define INT16_MIN   (-32767 - 1)
#define INT16_MAX   32767
#define UINT16_MAX  65535
#define INT32_MIN   (-2147483647L - 1)
#define INT32_MAX   2147483647L
#define UINT32_MAX  4294967295UL

#ifdef _MSC_VER
#define snprintf _snprintf
#endif

#include <stddef.h>

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

typedef SOCKET fn_socket_t;
typedef int fn_io_result_t;

#define FN_INVALID_SOCKET INVALID_SOCKET
#define FN_BAD_SOCKET(s) ((s) == INVALID_SOCKET)
#define FN_CLOSE_SOCKET closesocket
#define FN_SELECT_NFDS(s) 0

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#ifndef MSG_DONTWAIT
#define MSG_DONTWAIT 0
#endif

static int fn_winsock_started = 0;

#include "fujitcp.h"
#include "fujimail.h"
#include "fujibus.h"
#include "fuji_mailbox.h"

#define RX_RAW_MAX (2 * (6 + 1024) + 2)

static fn_socket_t fd = FN_INVALID_SOCKET;
static void (*idle_fn)(void);

static uint64_t fn_now_us(void)
{   return (uint64_t) GetTickCount() * (uint64_t) 1000;
}

void fujitcp_set_idle(void (*hook)(void))
{
    idle_fn = hook;
}

bool fujitcp_active(void)
{
    return !FN_BAD_SOCKET(fd);
}

void fujitcp_close(void)
{   if (!FN_BAD_SOCKET(fd))
    {   FN_CLOSE_SOCKET(fd);
        fd = FN_INVALID_SOCKET;
    }
    if (fn_winsock_started)
    {   WSACleanup();
        fn_winsock_started = 0;
}   }

int fujitcp_init(const char *hostport)
{   char host[256];
    char portstr[16];
    char *colon;
    int port = 9995;
    int one = 1;
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    struct addrinfo *ai;
    WSADATA wsa;

    fujitcp_close();

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return -1;

    fn_winsock_started = 1;

    if (hostport == NULL)
        hostport = getenv("FUJINET_TCP");

    if (hostport == NULL)
        hostport = "127.0.0.1:9995";

    snprintf(host, sizeof host, "%s", hostport);

    colon = strrchr(host, ':');

    if (colon)
    {
        *colon = '\0';
        port = atoi(colon + 1);
    }

    if (host[0] == '\0')
        snprintf(host, sizeof host, "127.0.0.1");

    if (port < 1 || port > 65535)
    {
        fujitcp_close();
        return -1;
    }

    snprintf(portstr, sizeof portstr, "%d", port);

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, portstr, &hints, &res) != 0 || res == NULL)
    {
        fujitcp_close();
        return -1;
    }

    for (ai = res; ai != NULL; ai = ai->ai_next)
    {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);

        if (FN_BAD_SOCKET(fd))
            continue;

        if (connect(fd, ai->ai_addr, (int)ai->ai_addrlen) == 0)
            break;

        FN_CLOSE_SOCKET(fd);
        fd = FN_INVALID_SOCKET;
    }

    freeaddrinfo(res);

    if (FN_BAD_SOCKET(fd))
    {
        fujitcp_close();
        return -1;
    }

    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY,
               (const char *)&one, sizeof one);

    return 0;
}

void fujitcp_abort(void)
{
    if (!FN_BAD_SOCKET(fd))
        shutdown(fd, SD_BOTH);
}

static int fn_send_all(const uint8_t *buf, size_t len)
{
    size_t sent = 0;

    while (sent < len)
    {
        fn_io_result_t n = send(
            fd,
            (const char *)buf + sent,
            (int)((len - sent) > 0x7fffffff
                  ? 0x7fffffff : len - sent),
            MSG_NOSIGNAL
        );

        if (n <= 0)
            return -1;

        sent += (size_t)n;
    }

    return 0;
}

static fb_status_t read_frame(uint8_t* buf, size_t cap, size_t* out_len, int secs)
{   size_t   n        = 0;
    int      ends     = 0,
             sel;
    uint64_t deadline = fn_now_us() + (uint64_t) secs * (uint64_t) 1000000;

    for (;;)
    {
        fd_set rf;
        struct timeval tv;
        uint64_t now = fn_now_us();
        uint64_t remain;

        if (now >= deadline)
            return FB_ETIMEOUT;

        remain = deadline - now;

        if (idle_fn && remain > 2000)
            remain = 2000;

        tv.tv_sec  = (long) (remain / (uint64_t) 1000000);
        tv.tv_usec = (long) (remain % (uint64_t) 1000000);

        FD_ZERO(&rf);
        FD_SET(fd, &rf);

        sel = select(
            FN_SELECT_NFDS(fd),
            &rf, NULL, NULL, &tv
        );

        if (sel == 0)
        {
            if (idle_fn)
            {
                idle_fn();
                continue;
            }

            return FB_ETIMEOUT;
        }

        if (sel < 0)
            return FB_ENOLINK;

        while (n < cap)
        {
            unsigned char c;

            fn_io_result_t r = recv(
                fd, (char *)&c, 1, MSG_DONTWAIT
            );

            if (r == 0)
                return FB_ENOLINK;

            if (r < 0)
            {   if (WSAGetLastError() == WSAEWOULDBLOCK)
                    break;
                return FB_ENOLINK;
            }

            buf[n++] = c;

            if (c == 0xC0 && ++ends == 2)
            {
                *out_len = n;
                return FB_OK;
            }
        }

        if (n >= cap)
            return FB_ETOOBIG;
    }
}

fb_status_t fujitcp_transact(
    uint8_t device,
    uint8_t command,
    const fb_param_t *params,
    unsigned nparams,
    const uint8_t *payload,
    uint16_t payload_len,
    uint32_t timeout_ms,
    fb_reply_t *reply)
{
    static uint8_t req[FN_TX_MAX + 64];
    static uint8_t raw[RX_RAW_MAX];

    size_t reqlen, rawlen;
    fb_status_t st;

    int secs = (int)((timeout_ms + 999) / 1000);

    if (!fujitcp_active())
        return FB_ENOLINK;

    reqlen = fujibus_build_request(
        device, command, params, nparams,
        payload, payload_len, req, sizeof req
    );

    if (reqlen == 0)
        return FB_ETOOBIG;

    if (fn_send_all(req, reqlen) != 0)
        return FB_ENOLINK;

    for (;;)
    {
        st = read_frame(raw, sizeof raw, &rawlen, secs);

        if (st != FB_OK)
            return st;

        if (!fujibus_parse_reply(raw, rawlen, reply))
            return FB_EBADFRAME;

        if (!fujimail_inbound(reply))
            return FB_OK;
    }
}

void fujitcp_send_bare(
    uint8_t device,
    uint8_t command,
    const uint8_t *payload,
    uint16_t payload_len)
{
    uint8_t frame[64];

    size_t n = fujibus_build_request(
        device, command, NULL, 0,
        payload, payload_len,
        frame, sizeof frame
    );

    if (n && fujitcp_active())
        fn_send_all(frame, n);
}

#endif // _WIN64
