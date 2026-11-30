/* arcapp.h -- serving an APPBANK image: the window, bank select and cart RAM writes.
 * Runs where the bus is served (core1, MAME's read handler), since each changes the very
 * next read. Header-only so core1 inlines it into SRAM. A flat image takes no hotspots. */

#ifndef ARCAPP_H
#define ARCAPP_H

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

#define inline __inline

#include "arcmap.h"
#include "fuji_mailbox.h"

#if ARCMAP_STORE != FN_APP_MAX || ARCMAP_PAGE != FN_APP_PAGE
#error "arcmap.h and fuji_mailbox.h disagree about the APPBANK image"
#endif

typedef struct {
    uint8_t *base;              /* the served image: 8K base, then pages 1.. */
    const uint8_t *win;         /* what $0800-$0FFF shows, biased by -0x0800 */
    const uint8_t *ffpage;      /* FN_APP_PAGE bytes of 0xFF                 */
    uint8_t npages;             /* 0: flat                                   */
    uint8_t own;                /* armed cart RAM register, or 0             */
    uint16_t ptr;               /* cart RAM pointer, 0x000-0x3FF             */
} arcapp_t;

static inline void arcapp_reset(arcapp_t *app, uint8_t *base, uint8_t npages,
                                const uint8_t *ffpage)
{
    app->base = base;
    app->win = base;
    app->ffpage = ffpage;
    app->npages = npages;
    app->own = 0;
    app->ptr = 0;
}

static inline uint8_t arcapp_byte(const arcapp_t *app, unsigned img)
{
    const uint8_t *page = ((img & 0x1800) == FN_APP_WIN) ? app->win : app->base;

    return page[img];
}

static inline void arcapp_select(arcapp_t *app, unsigned page_num)
{
    if (page_num == 0)
        app->win = app->base;
    else if (page_num < app->npages)
        app->win = app->base + ARCMAP_WINDOW + (page_num - 1) * FN_APP_PAGE - FN_APP_WIN;
    else
        app->win = app->ffpage - FN_APP_WIN;
}

static inline unsigned arcapp_ram_offset(unsigned ptr)
{
    return (ptr < FN_RAM_HALF ? FN_RAM_L : FN_RAM_H - FN_RAM_HALF) + ptr;
}

/* True if the hotspot read was taken here and must not be forwarded to fujimail.c. */
static inline bool arcapp_hotspot(arcapp_t *app, unsigned img)
{
    unsigned low = img & 0xFF;

    if (app->npages == 0)
        return false;
    switch (img & FN_H_PAGE_MASK) {
    case FN_H_REGSEL:
        if (low >= FN_HOT_BANK && low <= FN_HOT_BANK_LAST) {
            arcapp_select(app, low - FN_HOT_BANK);
            return true;
        }
        if (low >= FN_REG_RAMPTR0 && low <= FN_REG_RAMPOKE) {
            app->own = (uint8_t) low;
            return true;
        }
        if (low < 0x80)
            app->own = 0;       /* any other register ends a burst */
        return false;
    case FN_H_REGDATA:
        if (app->own == 0)
            return false;
        if (app->own == FN_REG_RAMPOKE) {
            app->base[arcapp_ram_offset(app->ptr)] = (uint8_t) low;
            app->ptr = (uint16_t)((app->ptr + 1) & (FN_RAM_SIZE - 1));
        } else {
            app->ptr = (uint16_t)(((app->own - FN_REG_RAMPTR0) << 8) | low);
            app->own = 0;
        }
        return true;
    default:
        return false;
    }
}

#endif /* ARCAPP_H */
