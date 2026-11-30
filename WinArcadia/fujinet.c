// INCLUDES---------------------------------------------------------------

#ifdef _WIN64

#include <stdio.h>

#include "ibm.h"
#define EXEC_TYPES_H
#include "aa.h"
#include "fujinet.h"

#include <stdlib.h>
#include <string.h>

#include "arcmap.h"
#include "arcapp.h"
#include "fujitcp.h"
#include "fujimail.h"
#include "fuji_mailbox.h"

// DEFINES----------------------------------------------------------------

#define FN_ARCMAP_WINDOW  0x2000
#define FN_ARCMAP_PAGE    0x0800
#define FN_ARCMAP_STORE   0x11800
#define FN_APP_WIN        0x0800
#define FN_RAM_L          0x0600
#define FN_RAM_H          0x1900
#define FN_RAM_HALF       0x0200
#define FN_RAM_SIZE       0x0400

#define FN_SLOT_COUNT 2

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT UBYTE memory[32 * KILOBYTE];

// MODULE VARIABLES-------------------------------------------------------

MODULE int fn_initialized = 0;
MODULE int fn_mailbox_live = 0;
MODULE UBYTE fn_slot[FN_SLOT_COUNT][ARCMAP_STORE];
MODULE UBYTE fn_ff[ARCMAP_PAGE];
MODULE UBYTE fn_rx[2][ARCMAP_STORE];
MODULE unsigned fn_rx_size[2];
MODULE unsigned fn_npages[FN_SLOT_COUNT] = { 0, 0 };
MODULE int fn_live = 0;
MODULE int fn_have_staged = 0;
MODULE int fn_staged_claims = 0;
MODULE int fn_swap_armed = 0;
MODULE uint16_t fn_ticks = 0;
MODULE arcapp_t fn_app;
MODULE int fn_app_own = 0;
MODULE unsigned fn_app_ptr = 0;
MODULE const UBYTE* fn_app_window = 0;
MODULE fujimail_port_t fn_port;
MODULE HMODULE fujinet_dll = NULL;

typedef BOOL (*FN_START_RUNTIME)
(   const char *root,
    const char *config,
    const char *sd,
    const char *data,
    int listen_port
);

typedef void (*FN_STOP_RUNTIME)(void);
typedef const char *(*FN_LAST_ERROR)(void);

MODULE FN_START_RUNTIME fn_start_runtime = NULL;
MODULE FN_STOP_RUNTIME fn_stop_runtime = NULL;
MODULE FN_LAST_ERROR fn_last_error = NULL;

// MODULE FUNCTIONS-------------------------------------------------------

MODULE void fn_arcadia_shutdown(void);
MODULE void fn_arcadia_enable(int enabled);
MODULE int fn_arcadia_cart_address(int address, unsigned* a14);
MODULE void fn_port_init(void);
MODULE void fn_sync_memory(void);

// CODE-------------------------------------------------------------------

EXPORT void fn_arcadia_reset(void)
{   if (!fn_initialized)
        return;

    arcapp_reset(
        &fn_app,
        fn_slot[fn_live],
        (UBYTE)fn_npages[fn_live],
        fn_ff
    );

    fn_sync_memory();
}

MODULE int fn_arcadia_cart_address(int address, unsigned* a14)
{
    if (a14 == 0 || address < 0 || address > 0x7FFF)
        return 0;

    /* A12 high: cartridge deselected. */
    if (address & 0x1000)
        return 0;

    *a14 = (unsigned)address & 0x3FFF;
    return 1;
}

EXPORT int fn_arcadia_load_image(const UBYTE* image, unsigned size)
{
    arcmap_plan_t plan;

    if (!fn_initialized || image == 0)
        return 0;

    if (arcmap_plan(image, size, &plan) != ARCMAP_OK)
        return 0;

    memset(fn_slot[0], 0xFF, ARCMAP_STORE);

    arcmap_apply(image, &plan, fn_slot[0]);

    fn_npages[0] = plan.npages;
    fn_live = 0;

    fn_mailbox_live = plan.mailbox_ok;

    fn_have_staged = 0;
    fn_swap_armed = 0;

    arcapp_reset(&fn_app, fn_slot[0], (UBYTE) fn_npages[0], fn_ff);
    fn_sync_memory();

    if (fn_mailbox_live)
    {
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "Mailbox is alive!\n");
#endif
        fn_port_init();
        fujimail_init(&fn_port);
        if (fujitcp_init("127.0.0.1:11522") != 0)
        {   zprintf(TEXTPEN_ERROR, "FujiNet TCP connection failed: error %d!\n", WSAGetLastError());
        }
#ifdef VERBOSE
        else
        {   zprintf(TEXTPEN_VERBOSE,  "FujiNet TCP connection established.\n");
        }
#endif
        fujimail_paint();
    } else
    {   zprintf(TEXTPEN_ERROR, "Mailbox is dead!\n");
    }
    return 1;
}

EXPORT int fn_arcadia_read(int address, UBYTE* value)
{
    unsigned a14;
    int img;
    UBYTE data;

    if (!fn_initialized || value == 0)
        return 0;

    if (!fn_arcadia_cart_address(address, &a14))
        return 0;

    img = arcmap_decode(a14);

    if (img < 0)
        return 0;

    if (fn_mailbox_live &&
        (img == FN_R_TICK_LO || img == FN_R_TICK_HI))
    {
        *value = (img == FN_R_TICK_LO)
               ? (UBYTE)fn_ticks
               : (UBYTE)(fn_ticks >> 8);
        return 1;
    }

    data = arcapp_byte(&fn_app, (unsigned)img);

    if ((unsigned)img >= FN_H_REGSEL)
    {
        if (img == FN_H_REGSEL + FN_HOT_SWAP)
        {
            if (fn_swap_armed && fn_have_staged)
            {
                fn_live ^= 1;

                arcapp_reset(&fn_app,
                    fn_slot[fn_live],
                    (UBYTE)fn_npages[fn_live],
                    fn_ff);
                fn_sync_memory();

                fn_mailbox_live = fn_staged_claims;
                fn_swap_armed = 0;
                fn_have_staged = 0;
            }
        }
        else if (fn_mailbox_live &&
                 !arcapp_hotspot(&fn_app, (unsigned)img))
        {
            fujimail_read_hotspot((uint16_t)img);
        }
    }

    *value = data;
    return 1;
}

MODULE void fn_poke(unsigned offset, uint8_t value)
{
    if (offset == FN_R_TICK_LO || offset == FN_R_TICK_HI)
        return;

    fn_slot[fn_live][offset & 0x1FFF] = value;

    if (fn_have_staged && fn_staged_claims)
        fn_slot[fn_live ^ 1][offset & 0x1FFF] = value;
}

MODULE bool fn_link_up(void)
{
    return fujitcp_active();
}

MODULE uint8_t fn_stream_open(int stream, uint32_t size)
{
    stream &= 1;

    if (stream == 0)
    {
        uint8_t err = arcmap_gate(size);
        if (err)
            return err;
    }

    fn_rx_size[stream] = 0;
    return 0;
}

MODULE void fn_stream_write(int stream, const uint8_t* data, unsigned len)
{
    unsigned available;

    stream &= 1;
    available = ARCMAP_STORE - fn_rx_size[stream];

    if (len > available)
        len = available;

    memcpy(fn_rx[stream] + fn_rx_size[stream], data, len);
    fn_rx_size[stream] += len;
}

MODULE uint8_t fn_stream_close(int stream, uint32_t got, bool aborted)
{
    arcmap_plan_t plan;
    unsigned target;

    stream &= 1;

    if (aborted || stream != 0)
    {
        fn_rx_size[stream] = 0;
        return 0;
    }

    switch (arcmap_plan(fn_rx[0], fn_rx_size[0], &plan))
    {
        case ARCMAP_OK:
            break;

        case ARCMAP_ETOOBIG:
            fn_rx_size[0] = 0;
            return FN_BOOT_ERR_TOOBIG;

        case ARCMAP_ENOMAP:
        case ARCMAP_ENOCLAIM:
            fn_rx_size[0] = 0;
            return FN_BOOT_ERR_NOMAP;

        default:
            fn_rx_size[0] = 0;
            return FN_BOOT_ERR_TRUNCATED;
    }

    target = fn_live ^ 1;

    memset(fn_slot[target], 0xFF, ARCMAP_STORE);

    arcmap_apply(fn_rx[0], &plan, fn_slot[target]);

    if (plan.mailbox_ok)
        arcmap_carry_status(fn_slot[target], fn_slot[fn_live]);

    fn_npages[target] = plan.npages;
    fn_staged_claims = plan.mailbox_ok;
    fn_have_staged = 1;

    fn_rx_size[0] = 0;

    (void)got;

    return 0;
}

MODULE void fn_arm_swap(void)
{
    if (fn_have_staged)
        fn_swap_armed = 1;
}

EXPORT int fn_arcadia_init(void)
{   int i;

    fujitcp_close();

    memset(fn_slot, 0xFF, sizeof(fn_slot));
    memset(fn_ff, 0xFF, sizeof(fn_ff));
    memset(fn_rx_size, 0, sizeof(fn_rx_size));

    for (i = 0; i < FN_SLOT_COUNT; i++)
        fn_npages[i] = 0;

    fn_live = 0;
    fn_mailbox_live = 0;
    fn_have_staged = 0;
    fn_staged_claims = 0;
    fn_swap_armed = 0;
    fn_ticks = 0;

    arcapp_reset(&fn_app, fn_slot[0], 0, fn_ff);

    fn_initialized = 1;

    return 1;
}

MODULE void fn_arcadia_shutdown(void)
{   fujitcp_close();

    fn_initialized = 0;
    fn_mailbox_live = 0;
    fn_have_staged = 0;
    fn_swap_armed = 0;
}

EXPORT void fn_arcadia_set_ticks(ULONG ticks)
{   fn_ticks = (uint16_t) ticks;
}

MODULE int fn_arcadia_load_file(const char* filename)
{
    FILE* f;
    long size;
    UBYTE* buffer;
    size_t got;
    int result;

    if (!fn_initialized || filename == NULL)
        return 0;

    f = fopen(filename, "rb");

    if (!f)
        return 0;

    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return 0;
    }

    size = ftell(f);

    if (size <= 0 || size > FN_APP_MAX)
    {
        fclose(f);
        return 0;
    }

    rewind(f);

    buffer = (UBYTE*)malloc((size_t)size);

    if (!buffer)
    {
        fclose(f);
        return 0;
    }

    got = fread(buffer, 1, (size_t)size, f);
    fclose(f);

    if (got != (size_t)size)
    {
        free(buffer);
        return 0;
    }

    result = fn_arcadia_load_image(
        buffer, (unsigned)size
    );

    free(buffer);

    return result;
}

MODULE void fn_port_init(void)
{   memset(&fn_port, 0, sizeof(fn_port));

    fn_port.poke = fn_poke;
    fn_port.link_up = fn_link_up;

    fn_port.transact = fujitcp_transact;
    fn_port.send_bare = fujitcp_send_bare;

    fn_port.stream_open = fn_stream_open;
    fn_port.stream_write = fn_stream_write;
    fn_port.stream_close = fn_stream_close;

    fn_port.arm_swap = fn_arm_swap;
}

EXPORT int fujinet_load(void)
{   if (fujinet_dll) // already loaded
    {   return 1;
    }

    fujinet_dll = LoadLibraryExA(
        "fujinet.dll",
        NULL,
        LOAD_WITH_ALTERED_SEARCH_PATH
    );

    if (!fujinet_dll)
    {   zprintf(TEXTPEN_ERROR, "Can't load FujiNet.DLL (error %lu)!\n", GetLastError());
        return 0;
    }
#ifdef VERBOSE
    else
    {   zprintf(TEXTPEN_VERBOSE, "Loaded FujiNet.DLL.\n");
    }
#endif

    fn_start_runtime = (FN_START_RUNTIME) GetProcAddress(fujinet_dll, "fujinet_desktop_start_runtime");
    fn_stop_runtime  = (FN_STOP_RUNTIME ) GetProcAddress(fujinet_dll, "fujinet_desktop_stop_runtime");
    fn_last_error    = (FN_LAST_ERROR   ) GetProcAddress(fujinet_dll, "fujinet_desktop_last_error_message");

    if (!fn_start_runtime || !fn_stop_runtime || !fn_last_error)
    {   zprintf(TEXTPEN_ERROR, "FujiNet.DLL is missing required exports!\n");
        return 0;
    }

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "FujiNet.DLL loaded successfully.\n");
#endif

    return fujinet_start();
}

EXPORT int fujinet_start(void)
{   char root[MAX_PATH];
    char fnroot[MAX_PATH];
    char config[MAX_PATH];
    char sd[MAX_PATH];
    char data[MAX_PATH];
    char* p;

    if (!fn_start_runtime)
        return 0;

    GetModuleFileNameA(NULL, root, MAX_PATH);
    p = strrchr(root, '\\');
    if (p) *p = '\0';

    sprintf(fnroot, "%s\\fujinet", root);
    sprintf(config, "%s\\fnconfig.ini", fnroot);
    sprintf(sd, "%s\\SD", fnroot);
    sprintf(data, "%s\\data", fnroot);

    if (!fn_start_runtime(fnroot, config, sd, data, 11500))
    {   zprintf(TEXTPEN_ERROR, "FujiNet startup error: %s!\n", fn_last_error());
        return 0;
    }

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Starting FujiNet...\n");
#endif

    return 1;
}

EXPORT void fujinet_stop(void)
{   if (fn_stop_runtime)
        fn_stop_runtime();

    /* Do not FreeLibrary: FujiNet owns background threads. */
}

MODULE void fn_sync_memory(void)
{   unsigned address;
    unsigned a14;
    int img;

    /* Clear cartridge ROM regions */
    memset(&memory[0x0000], 0xFF, 0x1000);
    memset(&memory[0x2000], 0xFF, 0x1000);

    /* Populate using the same address decoding as FujiNet */
    for (address = 0; address <= 0x7FFF; address++)
    {
        if (!fn_arcadia_cart_address((int)address, &a14))
            continue;

        img = arcmap_decode(a14);

        if (img < 0)
            continue;

        if (address <= 0x0FFF)
            memory[address] = arcapp_byte(&fn_app, (unsigned)img);
        else if (address >= 0x2000 && address <= 0x2FFF) // or perhaps should be $7FFF?
            memory[address] = arcapp_byte(&fn_app, (unsigned)img);
    }
}

#endif // _WIN64
