// INCLUDES---------------------------------------------------------------

#ifdef WIN32
    #include "ibm.h"
    #include "RA_Interface.h"
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#ifdef AMIGA
    #include <intuition/intuition.h>
    #define ALL_REACTION_CLASSES
    #define ALL_REACTION_MACROS
    #include <reaction/reaction.h>
    #include <proto/gadtools.h>
    #include <proto/intuition.h>
    #include <proto/locale.h>        // GetCatalogStr()
#endif

#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#ifdef WIN32
    #define EXEC_TYPES_H
    #include "aa_strings.h"
    #undef EXEC_TYPES_H
#endif
#ifdef AMIGA
    #include "aa_strings.h"
    #include "amiga.h"
#endif

#ifdef WIN32
    #include <commctrl.h>
    #include "resource.h"
#endif

#include "engine1.h"
#include "games.h"
#include "labels.h"
#include "codecomments.h"
#include "datacomments.h"

// DEFINES----------------------------------------------------------------

#define INTERLEAVED
// whether to write interleaved YM files (otherwise non-interleaved)

// #define SHOWTONES
// whether to show played tones in scientific pitch notation (requires sound to be enabled)

// #define DEBUGMIDI
// whether to log MIDI events to the output window

#define KABOOMCLICKS
// whether to play the click sample instead of a very short tone
// (sounds more authentic)

// #define TESTINVERSIONS
// whether to rapidly flash the keys as an aid to adjusting the key rectangles

#define HSENTRYSIZE      (24 + MAX_USERNAMELEN + 1)
#define HISCORESLENGTH   (1 + (HSENTRYSIZE * HISCORES))
#ifdef AMIGA
    #define FN_HISCORES "PROGDIR:Configs/AmiArcadia.hgh"
#endif
#ifdef WIN32
    #define FN_HISCORES "Configs\\WinArcadia.hgh"
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE UBYTE  HiScoresBuffer[HISCORESLENGTH],
              oldguestvolume[GUESTCHANNELS];
MODULE UWORD  oldguestpitch[GUESTCHANNELS];
MODULE ULONG  crc32_table[256];

// EXPORTED VARIABLES-----------------------------------------------------

// variables which correspond to ReAction gadgets must be ULONGs
EXPORT ULONG  analog                   = FALSE,
              paused                   = FALSE,
              region                   = REGION_PAL,
              sound                    = TRUE,
              tape_hz,
              turbo                    = FALSE,
// other ULONGs go here
              bangfrom,
              crc64_h,
              crc64_l,
              frames;
EXPORT TEXT   asciiname_long[259][9 + 1],
              friendly[FRIENDLYLENGTH + 1],
           // "$1234 (DRAWBALLLOWERHALF)"
           //  0123456789012345678901234
              file_game[MAX_PATH + 1],
              fn_save[MAX_PATH + 1],
              fn_sym[MAX_PATH + 1]     = "",
              fromstr[5 + 1 + 1],
              MemoryStr[MEMGADGETS][2 + 1],
              olduserinput[HISTORYLINES][MAX_PATH + 80 + 1],
              recent[8][MAX_PATH + 1],
              StatusText[4][80 + 1],
              thequeue[QUEUESIZE],
              titlebartext[MAX_PATH + TITLEBARTEXTLENGTH],
              tostr[LABELLIMIT + 1 + 1];
EXPORT int    autosave                 = TRUE,
              ax[2], ay[4],
              coinop_1p,
              coinop_2p,
              coinop_coina,
              coinop_coinb,
              coinop_joy1left,
              coinop_joy1right,
              coinop_joy1up,
              coinop_joy1down,
              coinop_joy2left,
              coinop_joy2right,
              coinop_button1,
              coinop_button2,
              coinop_button3,
              coinop_button4,
              connected                = NET_OFF,
              console_start            = 0,
              console_a                = 0,
              console_b                = 0,
              console_reset            = 0,
              cpux,
              cpuy,
              crippled                 = FALSE,
              editscreen               = FALSE,
              emuid                    = TRUE,
              erasedel                 = TRUE,
              exactspeed               = FALSE,
              fromnum,
              foundgames               = 0,
              game                     = FALSE,
              logbios                  = FALSE,
              logwrites                = FALSE,
              lowercase                = FALSE,
              machine                  = ARCADIA,
              memmap                   = MEMMAP_ARCADIA,
              offset,
              p1rumble                 = 0,
              p2rumble                 = 0,
              papertapemode[2]         = { TAPEMODE_NONE, TAPEMODE_NONE },
              phunsy_biosver           = PHUNSY_PHUNSY, // needed by ISQWERTY
              pipbug_biosver           = PIPBUG_PIPBUG1BIOS,
              queuekeystrokes          = TRUE,
              recentmemmap[8],
              recmode                  = RECMODE_NORMAL,
              recsize,
              retune                   = FALSE,
              selbst_biosver           = SELBST_BIOS20, // needed by ISQWERTY
              sensitivity[2]           = { SENSITIVITY_DEFAULT, SENSITIVITY_DEFAULT },
              showsidebars[2]          = { TRUE, FALSE },
              showstatusbars[2]        = { TRUE, FALSE },
              sidebar[FOUNDGAMES_MAX],
              size                     = 1,
              springloaded             = FALSE,
              spritemode               = SPRITEMODE_VISIBLE,
              step                     = FALSE,
              style                    = STYLE_SIGNETICS1,
              supercpu                 = 0,
              tapemode                 = TAPEMODE_NONE,
              tolimit,
              tonum,
              trace                    = FALSE,
           // twin_baudrate            = TWIN_BAUDRATE_110,
              userlabels               = 0,
              viewingsprite            = VERBOSITY_MAXIMUM,
              viewspeedas              = VIEWAS_PERCENTS,
              wheremouse               = -1,
              wheremusicmouse[2]       = { -2, - 2 }, // -2 means button is not down, -1 means button is down but not on a valid note
              whichgame                = -1,
              wide                     = 2,
              wsm                      = 0; // windowed
EXPORT UBYTE  blank,
              coverage_io[258],
              guestvolume[GUESTCHANNELS],
              OutputBuffer[18],
              PapertapeBuffer[2][PAPERTAPEMAX],
              tone                     = 0;
EXPORT UWORD  console[4],
              guestpitch[GUESTCHANNELS],
              joystate;
EXPORT FLAG   axes[2]                  = { FALSE, FALSE },
              bangercharging           = FALSE,
              forcepause               = FALSE,
              ignore_cout,
              inframe                  = FALSE,
              modal                    = FALSE;
EXPORT signed int              dx[2], dy[2];
EXPORT float                   dividend;
EXPORT struct AuditStruct      auditlist[FOUNDGAMES_MAX];
EXPORT struct EquivalentStruct symlabel[SYMLABELS_MAX + 1];
EXPORT struct IOPortStruct     ioport[258];
EXPORT struct PrinterStruct    printer[2];
EXPORT UBYTE*                  IOBuffer     = NULL;
EXPORT FILE*                   MacroHandle  = NULL;

EXPORT struct MachineStruct machines[MACHINES] =                                                                                      // --labels-- keys     vers   cpf pvis ppc digits                             [--code--] [--data--]                                                                                                                                          hiscores                                      [---------------------------------------------------------------------------------------------------player 1 keys-------------------------------------------------------------------------------------------------------------------------------------------]  [---------------------------------------------------------------------------------------------------player 2 keys--------------------------------------------------------------------------------------------------------------------------------------------]
{ { "ARCADIA"   ,                   0,                    0, MEMMAP_ARCADIA,     REGION_NTSC, { 60.1867202475031, 50.0804105952784 }, 2,   0,   29, 50, 0xFF, 39,     0.0, 0,  4, 0, { 1, 112, 254 },      0, FALSE,  -1,   -1, 355, 382, { "START" , "A"     , "B"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },   ARCADIA_FIRSTHISCORE,   ARCADIA_HISCORES, TRUE,  FALSE, 0,               0, { { "1st"  , "1"    , "2"    , "3"    , "4"    , "5"    , "6"    , "7"    , "8"    , "9"    , "Cl"   , "0"    , "En"   , "x1"   , "x2"   , "x3"   , "x4"   , "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt" }, { "1st"  , "1"    , "2"    , "3"    , "4"    , "5"    , "6"    , "7"    , "8"    , "9"    , "Cl"   , "0"    , "En"   , "x1"   , "x2"   , "x3"   , "x4"   , "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt"  } } }, // ARCADIA
  { "INTERTON"  ,                   0,                    0, MEMMAP_D,           REGION_PAL , {  0.0            , 50.0804105952784 }, 2,  30,   37, 42,    0, 38,     0.0, 1,  4, 0, { 1, 112, 225 }, 0x1F00, FALSE,  -1,   -1,  98, 120, { "START" , "SELECT", "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, TRUE , FALSE, 0,               0, { { "1st"  , "1"    , "2"    , "3"    , "4"    , "5"    , "6"    , "7"    , "8"    , "9"    , "Cl"   , "0"    , "En"   , "x1"   , "x2"   , "x3"   , "x4"   , "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt" }, { "1st"  , "1"    , "2"    , "3"    , "4"    , "5"    , "6"    , "7"    , "8"    , "9"    , "Cl"   , "0"    , "En"   , "x1"   , "x2"   , "x3"   , "x4"   , "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt"  } } }, // INTERTON
  { "ELEKTOR"   ,                   0,                    0, MEMMAP_F,           REGION_PAL , {  0.0            , 50.0804105952784 }, 2,  -1,   -1, 36,    0, 38,     0.0, 1,  4, 0, { 1, 111, 225 }, 0x1F00, FALSE,  -1,   -1,  -1,  -1, { "START" , "UC"    , "LC"    , "RESET"    }, { IMAGE_START, IMAGE_UC  , IMAGE_LC   , IMAGE_RESET   },                     -1,                  0, TRUE , FALSE, 0,               0, { { "1st"  , "RCAS" , "WCAS" , "C"    , "BP"   , "REG"  , "8"    , "PC"   , "MEM"  , "4"    , "-"    , "+"    , "0"    , "-----", "-----", "-----", "-----", "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt" }, { "1st"  , "D"    , "E"    , "F"    , "9"    , "A"    , "B"    , "5"    , "6"    , "7"    , "1"    , "2"    , "3"    , "-----", "-----", "-----", "-----", "Up"   , "Dn"   , "Lt"   , "Rt"   , "2nd"  , "3rd"  , "4th"  , "UpLt" , "UpRt" , "DnLt" , "DnRt"  } } }, // ELEKTOR
  { "PIPBUG"    ,                   0,                    0, MEMMAP_PIPBUG1,     REGION_PAL , {  0.0            , 50.0             }, 1,  -1,   -1,  0,    0, 43, 20000.0, 0,  0, 4, { 0, 128, 255 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, TRUE , 0,               0,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // PIPBUG
  { "BINBUG"    ,                   0,                    0, MEMMAP_BINBUG,      REGION_PAL , {  0.0            , 50.0             }, 1,  -1,   -1, 16,    0, 45, 20000.0, 0,  0, 0, { 0, 128, 255 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, TRUE , FALSE, BINBUG_DISKSIZE, 2, { { "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----"}, { "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----" } } }, // BINBUG
  { "INSTRUCTOR", INSTRUCTOR_BOXWIDTH, INSTRUCTOR_BOXHEIGHT, MEMMAP_O,           REGION_PAL , {  0.0            , 50.0             }, 1,FIRSTSI50EQUIV,LASTSI50EQUIV,32,0,36,17900.0,0,0,8,{0,0, 0 },      0, FALSE,1922, 2692, 305, 354, { "SENS"  , "INT"   , "MON"   , "RST"      }, { IMAGE_START, IMAGE_INT , IMAGE_MON  , IMAGE_RESET   },                     -1,                  0, FALSE, FALSE, 0,               0, { { "-----", "WCAS" , "BKPT" , "C"    , "RCAS" , "REG"  , "8"    , "STEP" , "MEM"  , "4"    , "RUN"  , "NXT"  , "0"    , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----"}, { "-----", "D"    , "E"    , "F"    , "9"    , "A"    , "B"    , "5"    , "6"    , "7"    , "1"    , "2"    , "3"    , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----" } } }, // INSTRUCTOR
  { "TWIN"      ,                   0,                    0, MEMMAP_TWIN,        REGION_NTSC, { 60.0            ,  0.0             }, 1,  -1,   -1, 55,    0, 41, 20800.0, 0,  0, 0, { 0,   0,   0 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, FALSE, TWIN_DISKSIZE,   4,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // TWIN
  { "CD2650"    ,                   0,                    0, MEMMAP_CD2650,      REGION_NTSC, { 59.4690265486726,  0.0             }, 1,  -1,   -1,  0,    0, 45, 19888.0, 0, 12, 0, { 0,   0,   0 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, FALSE, CD2650_DISKSIZE, 4,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // CD2650
  { "ZACCARIA"  ,     COINOP_BOXWIDTH,     COINOP_BOXHEIGHT, MEMMAP_ASTROWARS,   REGION_PAL , { 60.0            , 50.0             }, 1,  -1,   -1,  0,    0, 34, 23608.0, 0,  0, 0, { 0, 128, 255 }, 0x1500, TRUE ,  -1,   -1,  -1,  -1, { "1UP"   , "2UP"   , "Coin A", "Coin B"   }, { IMAGE_1UP  , IMAGE_2UP , IMAGE_COINA, IMAGE_COINB   },    COINOP_FIRSTHISCORE,    COINOP_HISCORES, TRUE,  FALSE, 0,               0,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // ZACCARIA
  { "MALZAK"    ,     COINOP_BOXWIDTH,     COINOP_BOXHEIGHT, MEMMAP_MALZAK1,     REGION_PAL , { 60.0            , 50.0             }, 1,  -1,   -1, 11,    0, 34,     0.0, 2,  0, 0, { 0, 128, 255 }, 0x1400, TRUE ,  -1,   -1,FIRSTMALZAKDATACOMMENT,LASTMALZAKDATACOMMENT,{"1UP","2UP","Coin","Switch"},{IMAGE_1UP,IMAGE_2UP,IMAGE_COINA,IMAGE_DIPS},COINOP_FIRSTHISCORE, COINOP_HISCORES, TRUE,  FALSE, 0,               0,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // MALZAK
  { "PHUNSY"    ,                   0,                    0, MEMMAP_PHUNSY,      REGION_PAL,  {  0.0            , 50.0             }, 1,FIRSTPHUNSYEQUIV,LASTPHUNSYEQUIV,24,0,36,20032.0,0,0,0,{0,0,0},    0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, FALSE, 0,               0, { { "-----", "0"    , "4"    , "8"    , "1"    , "5"    , "9"    , "2"   , "6"     , "A"    , "3"    , "7"    , "B"    , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----"}, { "-----", "C"    , "D->M" , "RESET", "D"    , "M->D" , "HALT" , "E"    , "GO TO", "DUMPC", "F"    , "CLEAR", "LOADC", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----" } } }, // PHUNSY
  { "PONG"      ,                   0,                    0, MEMMAP_8550,        REGION_PAL,  { 60.0            , 50.0             }, 2,  -1,   -1, 15,    0, 34,     1.0, 0,  0, 0, { 0, 128, 255 },      0, FALSE,  -1,   -1,  -1,  -1, { "Start" , "Game"  , "Serve" , "Bat size" }, { IMAGE_START2,IMAGE_GAME, IMAGE_SERVE, IMAGE_BATSIZE },      PONG_FIRSTHISCORE,      PONG_HISCORES, TRUE,  FALSE, 0,               0,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // PONG
  { "SELBST"    ,     SELBST_BOXWIDTH,     SELBST_BOXHEIGHT, MEMMAP_SELBST,      REGION_PAL,  { 60.0            , 50.0             }, 1,  -1,   -1, 24,    0, 39, 20000.0, 0,  0, 6, { 0,   0,   0 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, TRUE , 0,               0, { { "-----", "C"    , "D"    , "E"    , "8"    , "9"    , "A"    , "4"   , "5"     , "6"    , "0"    , "1"    , "2"    , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----"}, { "-----", "F"    , "CMD"  , "FLAG" , "B"    , "RUN"  , "MON"  , "7"    , "GOTO" , "PC"   , "3"    , "RST"  , "NXT"  , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----" } } }, // SELBST
  { "MIKIT"     ,      MIKIT_BOXWIDTH,      MIKIT_BOXHEIGHT, MEMMAP_MIKIT,       REGION_PAL,  { 60.0            , 50.0             }, 1,  -1,   -1, 24,    0, 39, 20000.0, 0,  0, 6, { 0,   0,   0 },      0, FALSE,  -1,   -1,  -1,  -1, { "-"     , "-"     , "-"     , "-"        }, { IMAGE_START, IMAGE_A   , IMAGE_B    , IMAGE_RESET   },                     -1,                  0, FALSE, FALSE, 0,               0, { { "-----", "BLANK", "R"    , "C"    , "+"    , "G"    , "8"    , "H"   , "P"     , "4"    , "L"    , "S"    , "0"    , "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----"}, { "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----", "-----" } } }, // MIKIT
  { "TYPERIGHT" ,  TYPERIGHT_BOXWIDTH,  TYPERIGHT_BOXHEIGHT, MEMMAP_TYPERIGHT,   REGION_PAL,  {  0.0            , 50.0             }, 1,  -1,   -1, 52,    0, 33,     1.0, 0,  0, 0, { 0,   0,   0 },      0, FALSE,  -1,   -1,  -1,  -1, { "Class" , "Game"  , "Speed" , "Accuracy" }, { IMAGE_CLASS, IMAGE_GAME, IMAGE_START, IMAGE_A       }, TYPERIGHT_FIRSTHISCORE, TYPERIGHT_HISCORES, FALSE, FALSE, 0,               0,                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   }, // TYPERIGHT
};

                                                                                                                       // S A B R                                 ------tones------  ----noises--- -----samples----
EXPORT struct MemMapInfoStruct memmapinfo[MEMMAPS] = {                                                                 // 0 1 2 3   rotate                        0 1 2 3 4 5 6 7 8  9101112131415 16171819202122232425     1s1 2 3 4 5 6 7 8 9 Cl0 EnX1X2X3X4UpDnLtRt2n3r4tULURDLDR
{ INTERTON  , "Interton VC 4000, type \"A\" (2K ROM + 0K RAM)",     0,    INTERTON_OVERLAY, ""                         , {1,1,0,0}, FALSE, MENUOPT_INTERTON    , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 1,0,0,0,0,1,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  0 MEMMAP_A
{ INTERTON  , "Interton VC 4000, type \"B\" (4K ROM + 0K RAM)",     0,    INTERTON_OVERLAY, ""                         , {1,1,0,0}, FALSE, MENUOPT_INTERTON    , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 1,0,0,0,0,1,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  1 MEMMAP_B
{ INTERTON  , "Interton VC 4000, type \"C\" (4K ROM + 1K RAM)",     0,    INTERTON_OVERLAY, ""                         , {1,1,0,0}, FALSE, MENUOPT_INTERTON    , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 1,0,0,0,0,1,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  2 MEMMAP_C
{ INTERTON  , "Interton VC 4000, type \"D\" (6K ROM + 1K RAM)",     0,    INTERTON_OVERLAY, ""                         , {1,1,0,0}, FALSE, MENUOPT_INTERTON    , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 1,0,0,0,0,1,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  3 MEMMAP_D
{ ELEKTOR   , "Elektor TV Games Computer (basic)"             ,     0,     ELEKTOR_OVERLAY, ""                         , {1,1,1,1}, FALSE, MENUOPT_ELEKTOR     , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  4 MEMMAP_E
{ ELEKTOR   , "Elektor TV Games Computer (expanded)"          ,     0,     ELEKTOR_OVERLAY, ""                         , {1,1,1,1}, FALSE, MENUOPT_ELEKTOR     , {1,0,0,1,1,1,1,1,1, 1,1,1,1,1,1,1, 1,0,0,0,0,1,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, //  5 MEMMAP_F
{ ARCADIA   , "Emerson Arcadia 2001, type \"G\" (Emerson)"    ,     0,     ARCADIA_OVERLAY, ""                         , {1,1,1,0}, FALSE, MENUOPT_ARCADIA     , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 } }, //  6 MEMMAP_G
{ ARCADIA   , "Emerson Arcadia 2001, type \"H\" (Tele-Fever)" ,     0,     ARCADIA_OVERLAY, ""                         , {1,1,1,0}, FALSE, MENUOPT_ARCADIA     , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 } }, //  7 MEMMAP_H
{ ARCADIA   , "Emerson Arcadia 2001, type \"I\" (Palladium)"  ,     0,     ARCADIA_OVERLAY, ""                         , {1,1,1,0}, FALSE, MENUOPT_ARCADIA     , {1,0,0,0,0,0,0,0,0, 1,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 } }, //  8 MEMMAP_I
#ifdef KEYCLICKS
{ PIPBUG    , "PIPBUG 1-based machine"                        ,     0,      PIPBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PIPBUG      , {1,1,1,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,1,0,0,0,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, //  9 MEMMAP_PIPBUG1
{ PIPBUG    , "PIPBUG 2-based machine (modified ABC1500)"     ,     0,      PIPBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PIPBUG      , {0,1,1,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,1,0,0,0,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 10 MEMMAP_PIPBUG2
{ BINBUG    , "BINBUG-based machine"                          ,     0,      BINBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_BINBUG      , {0,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,1,0,1,1,1}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,1,1,1,1 } }, // 11 MEMMAP_BINBUG
#else
{ PIPBUG    , "PIPBUG 1-based machine"                        ,     0,      PIPBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PIPBUG      , {1,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,0,0,0,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, //  9 MEMMAP_PIPBUG1
{ PIPBUG    , "PIPBUG 2-based machine (modified ABC1500)"     ,     0,      PIPBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PIPBUG      , {0,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,0,0,0,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 10 MEMMAP_PIPBUG2
{ BINBUG    , "BINBUG-based machine"                          ,     0,      BINBUG_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_BINBUG      , {0,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,0,1,1,1}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,1,1,1,1 } }, // 11 MEMMAP_BINBUG
#endif
{ TWIN      , "Signetics TWIN"                                ,     0,      QWERTY_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_TWIN        , {0,1,1,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,1,1,1,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 12 MEMMAP_TWIN
{ PIPBUG    , "Artemis"                                       ,     0,      QWERTY_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PIPBUG      , {0,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,0,0,0,1}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 13 MEMMAP_ARTEMIS
{ INSTRUCTOR, "Signetics Instructor 50 (basic)"               ,     0,        SI50_OVERLAY, ""                         , {1,1,1,1}, FALSE, MENUOPT_INSTRUCTOR  , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 14 MEMMAP_N
{ INSTRUCTOR, "Signetics Instructor 50 (expanded)"            ,     0,        SI50_OVERLAY, ""                         , {1,1,1,1}, FALSE, MENUOPT_INSTRUCTOR  , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 15 MEMMAP_O
{ CD2650    , "Central Data 2650"                             ,     0,      CD2650_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_CD2650      , {1,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,1,0,0,1,1,0}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 16 MEMMAP_CD2650
{ 0         , ""                                              ,     0,                   0, ""                         , {0,0,0,0}, FALSE, 0                   , {0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 17 spare
{ 0         , ""                                              ,     0,                   0, ""                         , {0,0,0,0}, FALSE, 0                   , {0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 18 spare
{ PHUNSY    , "PHUNSY"                                        ,     0,      PHUNSY_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_PHUNSY      , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 19 MEMMAP_PHUNSY
{ SELBST    , "Selbstbaucomputer"                             ,     0,      SELBST_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_SELBST      , {0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 20 MEMMAP_SELBST
{ MIKIT     , "MIKIT 2650"                                    ,     0,       MIKIT_OVERLAY, ""                         , {0,0,0,0}, FALSE, MENUOPT_MIKIT       , {0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 21 MEMMAP_MIKIT
{ ZACCARIA  , "Coin-op (Astro Wars)"                          , 12800,   ASTROWARS_OVERLAY, "Zaccaria, 1980"           , {1,1,1,1}, TRUE , MENUOPT_ASTROWARS   , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,1,1,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0 } }, // 22 MEMMAP_ASTROWARS
{ ZACCARIA  , "Coin-op (Galaxia)"                             , 12800,     GALAXIA_OVERLAY, "Zaccaria, 1979"           , {1,1,1,1}, TRUE , MENUOPT_GALAXIA     , {1,1,1,1,1,0,0,0,0, 0,0,0,0,0,0,0, 0,1,1,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0 } }, // 23 MEMMAP_GALAXIA
{ ZACCARIA  , "Coin-op (Laser Battle)"                        , 20480, LASERBATTLE_OVERLAY, "Zaccaria, 1981"           , {1,1,1,1}, FALSE, MENUOPT_LASERBATTLE , {1,1,1,1,1,1,1,0,0, 0,0,0,0,0,0,0, 0,0,0,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, // 24 MEMMAP_LASERBATTLE
{ ZACCARIA  , "Coin-op (Lazarian)"                            , 22528, LASERBATTLE_OVERLAY, "Zaccaria/Midway, 1981"    , {1,1,1,1}, FALSE, MENUOPT_LAZARIAN    , {1,1,1,1,1,1,1,0,0, 0,0,0,0,0,0,0, 0,0,0,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, // 25 MEMMAP_LAZARIAN
{ MALZAK    , "Coin-op (Malzak 1)"                            ,  8704,     MALZAK1_OVERLAY, "Kitronix, 1981?"          , {1,1,1,0}, FALSE, MENUOPT_MALZAK1     , {1,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, // 26 MEMMAP_MALZAK1
{ MALZAK    , "Coin-op (Malzak 2)"                            ,  8192,     MALZAK2_OVERLAY, "Kitronix, 1981?"          , {1,1,1,1}, FALSE, MENUOPT_MALZAK2     , {1,1,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,1,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, // 27 MEMMAP_MALZAK2
{ PONG      , "AY-3-8500/8550/8550-1 + AY-3-8515"             ,     0,      AY8550_OVERLAY, "General Instrument, 1975?", {1,1,1,1}, FALSE, MENUOPT_8550        , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1 } }, // 28 MEMMAP_8550 (Tennis/Soccer/Squash/Practice/Handicap/Rifle.)
{ PONG      , "AY-3-8600/AY-3-8600-1 + AY-3-8615"             ,     0,      AY8600_OVERLAY, "General Instrument, 1976?", {1,1,0,1}, FALSE, MENUOPT_8600        , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,1,1,1,1 } }, // 29 MEMMAP_8600 (Tns/Hcky/Scr/Sqsh/Prctce/Grdbl/Bsktbl/BsktblPrctce/Trgt.)
{ TYPERIGHT , "VTech Type-right"                              ,     0,   TYPERIGHT_OVERLAY, "VTech, 1985"              , {1,1,1,1}, FALSE, MENUOPT_TYPERIGHT   , {1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0}, { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } }, // 30 MEMMAP_TYPERIGHT
}; // There is no "s" at the end of "General Instrument"                                                                                                                                                                    1s1 2 3 4 5 6 7 8 9 Cl0 EnX1X2X3X4UpDnLtRt2n3r4tULURDLDR

EXPORT struct CanvasStruct canvas[CANVASES] = {
{       AXESWIDTH,       AXESHEIGHT, IDC_AXES    , SUBWINDOW_MONITOR_XVI }, //  0
{ INDUSTRIALWIDTH, INDUSTRIALHEIGHT, IDC_WFC     , SUBWINDOW_INDUSTRIAL  },
{  MAGNIFIERWIDTH,  MAGNIFIERHEIGHT, -1          , -1                    },
{     MEMMAPWIDTH,     MEMMAPHEIGHT, IDC_MEMMAP  , SUBWINDOW_MEMORY      },
{       MINIWIDTH,       MINIHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    },
{    PREVIEWWIDTH,    PREVIEWHEIGHT, IDC_PREVIEW , SUBWINDOW_SPRITES     }, //  5
{ PRINTERWIDTH_VIEW,PRINTERHEIGHT_VIEW,IDC_PRINTER,SUBWINDOW_PRINTER     },
{       ROLLWIDTH,       ROLLHEIGHT, IDC_ROLL    , SUBWINDOW_PAPERTAPE   },
{       ROLLWIDTH,       ROLLHEIGHT, IDC_ROLL2   , SUBWINDOW_PAPERTAPE   },
{   WAVEFORMWIDTH,   WAVEFORMHEIGHT, IDC_WAVEFORM, SUBWINDOW_TAPEDECK    },
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    }, // 10
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    },
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    },
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    },
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    },
{      SPLITWIDTH,      SPLITHEIGHT, IDC_CONTROLS, SUBWINDOW_CONTROLS    }, // 15
#ifdef AMIGA
{       BLOXWIDTH,       BLOXHEIGHT, IDC_PLATTER , SUBWINDOW_FLOPPYDRIVE }, // 16
#endif
};

EXPORT struct ChannelStruct channel[TOTALCHANNELS] =
{ // synthetic sounds
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  { TRUE  },
  // samples
  { FALSE }, // explode
  { FALSE }, // shoot
  { FALSE }, // bang
  { FALSE }, // coin
  { FALSE }, // printer
  { FALSE }, // click
  { TRUE  }, // spin
  { FALSE }, // step
  { TRUE  }, // grind
  { TRUE  }, // punch
};

#define PASSABLE FALSE
// TRUE or FALSE depending on whether to pass input to guest
// for subwindows where it doesn't matter much (WinArcadia only)
EXPORT struct SubWindowStruct subwin[SUBWINDOWS] = {
{   MENUITEM_CONTROLS,         TRUE     }, //  0
{   MENUITEM_DIPSWITCHES,      PASSABLE }, //  1
{   MENUITEM_GAMEINFO,         TRUE     }, //  2
{   MENUITEM_EDITMEMORY,       FALSE    }, //  3
{   MENUITEM_VIEWMONITOR_CPU,  PASSABLE }, //  4
{   MENUITEM_OPCODES,          PASSABLE }, //  5
{   MENUITEM_PALETTE,          PASSABLE }, //  6
{   MENUITEM_TAPEDECK,         FALSE    }, //  7
{   MENUITEM_SPRITEVIEWER,     PASSABLE }, //  8
{   MENUITEM_ADJUSTSPEED,      PASSABLE }, //  9
{   MENUITEM_HOSTKYBD,         TRUE     }, // 10
{   MENUITEM_HOSTPADS,         PASSABLE }, // 11
{   MENUITEM_VIEWMONITOR_XVI,  PASSABLE }, // 12
{   MENUITEM_VIEWMONITOR_PSGS, PASSABLE }, // 13
{   MENUITEM_MUSIC,            PASSABLE }, // 14
{   -1,                        FALSE    }, // 15 output subwindow
{   MENUITEM_PRINTER,          PASSABLE }, // 16
{   MENUITEM_FLOPPYDRIVE,      PASSABLE }, // 17
{   MENUITEM_PAPERTAPE,        PASSABLE }, // 18
{   MENUITEM_INDUSTRIAL,       FALSE    }, // 19
};

EXPORT const int speedupnum[SPEED_MAX - SPEED_MIN + 1] =
{    25,
     50,
     75,
    100,
    125,
    150,
    200,
    400,
    800
};

EXPORT struct PathStruct paths[PATHS] = {
#ifdef AMIGA
{ "PROGDIR:Disks"      , IDC_PATH_DISKS       },
{ "PROGDIR:Games"      , IDC_PATH_GAMES       },
{ "PROGDIR:Projects"   , IDC_PATH_PROJECTS    },
{ "PROGDIR:Screenshots", IDC_PATH_SCREENSHOTS },
{ "PROGDIR:ARexx"      , IDC_PATH_SCRIPTS     },
{ "PROGDIR:Tapes"      , IDC_PATH_TAPES       },
#endif
#ifdef WIN32
{ "Disks"              , IDC_PATH_DISKS       },
{ "Games"              , IDC_PATH_GAMES       },
{ "Projects"           , IDC_PATH_PROJECTS    },
{ "Screenshots"        , IDC_PATH_SCREENSHOTS },
{ "Scripts"            , IDC_PATH_SCRIPTS     },
{ "Tapes"              , IDC_PATH_TAPES       },
{ "Backgrounds"        , IDC_PATH_BKGRND      },
#endif
};

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                     capslock,
                                      d3d,
                                      midiplaying[GUESTCHANNELS],
                                      paperreaderenabled,
                                      rexx,
                                      twin_escaped,
                                      upgrade;
IMPORT       UBYTE                    acca,
                                      accb,
                                      cc,
                                      chan_volume[GUESTCHANNELS],
                                      dg640_chars[128][DG640_CHARHEIGHT],
                                      guestkey,
                                      keys_column[7],
                                      memory[32768],
                                      papertapebyte[2],
                                      psu,
                                      psl,
                                      r[7],
                                      squeal,
                                      smusnote[GUESTCHANNELS],
                                      smusplaying[GUESTCHANNELS],
                                      smusvolume[GUESTCHANNELS],
                                      vdu[MAX_VDUCOLUMNS][MAX_VDUROWS];
IMPORT       ASCREEN                  screen[BOXWIDTH][BOXHEIGHT];
IMPORT       TEXT                     autotext[GAMEINFOLINES][80 + 1],
                                      Clock2650Str[COMMASTRLEN],
                                      gtempstring[1024],
                                      pgmtext[6 * KILOBYTE],
                                      FrameStr[COMMASTRLEN],
                                      userinput[MAX_PATH + 80 + 1],
                                      username[MAX_USERNAMELEN + 1];
IMPORT       UWORD                    iar,
                                      ix,
                                      mirror_w[32768],
                                      pc,
                                      ras[8],
                                      sp;
IMPORT       ULONG                    arcadia_bigctrls,
                                      asicreads[32768],
                                      asicwrites[32768],
                                      cd2650_downtill,
                                      cycles_2650,
                                      keyframes[SCANCODES],
                                      lb_snd,
                                      mtrk[GUESTCHANNELS],
                                      miditime[GUESTCHANNELS],
                                      papertapelength[2],
                                      papertapewhere[2],
                                      smusduration,
                                      smustime[GUESTCHANNELS],
                                      strk[GUESTCHANNELS];
IMPORT       int                      angles,
                                      belling[2],
                                      chan_status[GUESTCHANNELS],
                                      fastbinbug,
                                      fastcd2650,
                                      fastpipbug,
                                      fastselbst,
                                      filesize,
                                      fujinet,
                                      horn,
                                      hornpitch,
                                      hostcontroller[2],
                                      hostvolume,
                                      key1,
                                      key2,
                                      key3,
                                      key4,
                                      n1, n2, n3, n4,
                                      poketoken,
                                      ponghertz,
                                      pong_variant,
                                      pvibase,
                                      queuepos,
                                      rastn,
                                      score[2],
                                      slice_2650,
                                      speedup,
                                      step,
                                      useff[2],
                                      vdu_rows_total,
                                      vdu_x, vdu_y,
                                      whichoverlay;
IMPORT       float                    chan_hertz[GUESTCHANNELS];
IMPORT       double                   tapespeed;
IMPORT       FILE                    *MIDIHandle,
                                     *MIDITrackHandle[GUESTCHANNELS],
                                     *SMUSHandle,
                                     *SMUSTrackHandle[GUESTCHANNELS];
IMPORT       MEMFLAG                  memflags[ALLTOKENS];
IMPORT       struct KindStruct        filekind[KINDS];
IMPORT       struct KeyTableStruct    keytable[NUMKEYS];
IMPORT const struct LBNoteStruct      lb_note[13 + 1];
IMPORT       struct MonitorStruct     monitor[MONITORGADS];
IMPORT const struct VolumeStruct      volume_3to16[8],
                                      volume_4to16[16];
IMPORT       struct NoteStruct        notes[NOTES + 1];
IMPORT       struct OpcodeStruct      opcodes[3][256];
IMPORT const UWORD                    pvi_spritedata[4];
IMPORT const STRPTR                   overlays[OVERLAYS][33],
                                      tokenname[LASTTOKEN - FIRSTTOKEN + 1][STYLES];
IMPORT       struct HostMachineStruct hostmachines[MACHINES];

#ifdef AMIGA
    IMPORT       int                  currentgame,
                                      morphos,
                                      throb;
    IMPORT       UWORD                InvisiblePointerData[6];
    IMPORT       ULONG                pending;
    IMPORT       struct Gadget*       gadgets[GIDS];
    IMPORT       struct MenuItem*     ItemPtr;
    IMPORT       struct Screen*       ScreenPtr;
    IMPORT       struct Catalog*      CatalogPtr;
    IMPORT       struct Window*       MainWindowPtr;
    IMPORT const int                  memmap_to_smlimage[MEMMAPS];
#endif
#ifdef WIN32
    IMPORT FLAG           incli,
                          opening,
                          unit[2];
    IMPORT HWND           hStatusBar,
                          hToolbar,
                          MainWindowPtr;
    IMPORT int            candy[CANDIES],
                          cheevos,
                          language,
                          memmap_to_smlimage[MEMMAPS],
                          realwide,
                          statusbarheight,
                          CatalogPtr; // APTR doesn't work
#endif

/* MODULE STRUCTURES------------------------------------------------------

(none)

MODULE ARRAYS-------------------------------------------------------------

(see engine1.h)

MODULE FUNCTIONS------------------------------------------------------- */

MODULE void readhiscore(int src, int dest);

// CODE-------------------------------------------------------------------

EXPORT FLAG poke_start(STRPTR thestring, FLAG quiet, FLAG doke)
{   int i;

    DISCARD strupr(thestring);

    poketoken = 0; // ie. memory
    for (i = 0; i < LASTTOKEN - FIRSTTOKEN + 1; i++)
    {   if (!strcmp(thestring, (const char*) tokenname[i][style]))
        {   poketoken = i + FIRSTTOKEN;
            switch (poketoken)
            {
            case  TOKEN_PSU: fromnum = (int)  psu             ; tolimit =   255;
            acase TOKEN_PSL: fromnum = (int)  psl             ; tolimit =   255;
            acase TOKEN_SP:  fromnum = (int) (psu &    7)     ; tolimit =     7;
            acase TOKEN_CC:  fromnum = (int) (psl & 0xC0) >> 6; tolimit =     3;
            acase TOKEN_IAR: fromnum = (int)  iar             ; tolimit = 32767;
            adefault:
                if     (poketoken >= TOKEN_R0   && poketoken <= TOKEN_R6  )
                {            fromnum = (int)  r[   poketoken -  TOKEN_R0  ]; tolimit =   255;
                } elif (poketoken >= TOKEN_RAS0 && poketoken <= TOKEN_RAS7)
                {            fromnum = (int)  ras[ poketoken -  TOKEN_RAS0]; tolimit = 32767;
            }   }
            break;
    }   }

    if (doke && poketoken != 0)
    {   if (!quiet)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_DOKEMEMORY, "You can only DOKE memory!\n\n"));
        }
        return FALSE;
    }

    if (poketoken == 0)
    {   if (doke)
        {   tolimit = 65535;
            poketoken = parse_expression(thestring, MAX_ADDR - 1, FALSE);
        } else
        {   tolimit = 255;
            poketoken = parse_expression(thestring, MAX_ADDR    , FALSE);
#ifdef ADVENTURETRAINER
            if (machine == BINBUG && whichgame == -1 && poketoken == 0x1E4F)
            {   tolimit = 0x63;
            } else
#endif
            tolimit = 255;
    }   }
    if (poketoken == OUTOFRANGE)
    {   if (!quiet)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_INVALIDRANGE, "Valid range is $%X..$%X!\n\n"), 0, doke ? (MAX_ADDR - 1) : MAX_ADDR);
        }
        return FALSE;
    }

    if (doke)
    {   if
        (   machine   == ELEKTOR
         && poketoken >= 0x1D00
         && poketoken <= 0x1D1E
        )
        {   fromnum = (int) ((memory[poketoken + 1] * 256) + memory[poketoken    ]); // little-endian
        } else
        {   fromnum = (int) ((memory[poketoken    ] * 256) + memory[poketoken + 1]);
    }   }
    elif (poketoken <= 32767) // memory
    {   fromnum = (int) memory[poketoken];
    }

    sprintf(fromstr, "$%X", (unsigned int) fromnum);
    tonum = fromnum;
    strcpy((char*) tostr, (const char*) fromstr);

    return TRUE;
}

EXPORT void poke_end(FLAG quiet, FLAG doke)
{   if (tonum >= -256 && tonum < 0)
    {   tonum += 256;
    }

    if (poketoken == OUTOFRANGE || tonum < 0 || tonum > tolimit)
    {   if
        (   !quiet
#ifdef ADVENTURETRAINER
         || (machine == BINBUG && whichgame == -1 && poketoken == 0x1E4F)
#endif
        )
        {   zprintf
            (   TEXTPEN_DEBUG,
                LLL(
                    MSG_ENGINE_OUTOFBOUNDS,
                    "Value is out of bounds (limit is %d)!\n\n"
                ),
                tolimit
            );
        }
        return;
    } // implied else

    switch (poketoken)
    {
    case TOKEN_PSU:
        psu = (UBYTE) tonum;
    acase TOKEN_PSL:
        psl = (UBYTE) tonum;
    acase TOKEN_SP:
        psu &= 0xF8;
        psu |= (UBYTE) tonum;
    acase TOKEN_CC:
        psl &= 0x3F;
        psl |= (UBYTE) (tonum << 6);
    acase TOKEN_IAR:
        iar = (UWORD) tonum;
    acase TOKEN_RAS0:
    case TOKEN_RAS1:
    case TOKEN_RAS2:
    case TOKEN_RAS3:
    case TOKEN_RAS4:
    case TOKEN_RAS5:
    case TOKEN_RAS6:
    case TOKEN_RAS7:
        ras[poketoken - TOKEN_RAS0] = (UWORD) tonum;
    acase TOKEN_R0:
    case TOKEN_R1:
    case TOKEN_R2:
    case TOKEN_R3:
    case TOKEN_R4:
    case TOKEN_R5:
    case TOKEN_R6:
        r[poketoken - TOKEN_R0] = (UBYTE) tonum;
    adefault:
        if (tonum <= 65535)
        {   poketoken = mirror_w[poketoken];
            if (doke)
            {   if
                (   machine == ELEKTOR
                 && (poketoken >= 0x1D00 && poketoken <= 0x1D1E) // little-endian
                )
                {   memory[poketoken + 1] = (UBYTE) (tonum / 256);
                    memory[poketoken    ] = (UBYTE) (tonum % 256);
                } else
                {   memory[poketoken    ] = (UBYTE) (tonum / 256);
                    memory[poketoken + 1] = (UBYTE) (tonum % 256);
                }
                if
                (   (memflags[poketoken    ] & AUDIBLE)
                 || (memflags[poketoken + 1] & AUDIBLE)
                )
                {   playsound(TRUE);
            }   }
            else
            {   memory[poketoken] = (UBYTE) tonum;
                if (memflags[poketoken] & AUDIBLE)
                {   playsound(TRUE);
            }   }
            DISCARD number_to_friendly(poketoken, friendly, TRUE, 0, 0, FALSE);
    }   }

    if (poketoken >= FIRSTTOKEN)
    {   strcpy(friendly, tokenname[poketoken - FIRSTTOKEN][style]);
    }

    if (fromnum != tonum)
    {   if (!quiet)
        {   if (doke)
            {   zprintf
                (   TEXTPEN_DEBUG,
                    LLL(
                        MSG_ENGINE_DOKECHANGED,
                        "Changed contents of %s..$%04X from $%04X to $%04X.\n\n"
                    ),
                    friendly,
                    (ULONG) (poketoken + 1),
                    (ULONG) fromnum,
                    (ULONG) tonum
                );
            } else
            {   zprintf
                (   TEXTPEN_DEBUG,
                    LLL(
                        MSG_ENGINE_CHANGEDCONTENTS,
                        "Changed contents of %s from $%X to $%X.\n\n" // can be more than 2 hex digits because we support eg. E IAR 1234
                    ),
                    friendly,
                    (ULONG) fromnum,
                    (ULONG) tonum
                );
        }   }

        update_monitor(FALSE);
    } else
    {   if (!quiet)
        {   zprintf
            (   TEXTPEN_DEBUG,
                LLL(
                    MSG_ENGINE_NOCHANGE,
                    "No effect (no change to contents of address).\n\n"
            )   );
}   }   }

EXPORT void emu_pause(void)
{   if ((!rexx && !paused) || forcepause)
    {   paused = TRUE;
        if (inframe && !crippled)
        {   cripple();
        }
        clearruntos();
        sound_off(FALSE);
        updatesmlgad(GADPOS_PAUSED, paused, TRUE);
        updatemenu(MENUITEM_PAUSED);
        settitle();
        blanker_on();
        updatepointer(FALSE, TRUE);
        draw_guide_ray(FALSE);
        redrawscreen(); // helpful in frame skipping mode (ensures most
        // recent executed frame is shown, not a frame from a while ago).
        // And also needed for guide ray.
        update_monitor(FALSE); // perhaps there are other subwindows we should update too
#ifdef WIN32
        if (cheevos)
        {
#ifdef LOGCHEEVOS
           zprintf(TEXTPEN_VERBOSE, "RA_SetPaused(TRUE)\n");
#endif
           RA_SetPaused(TRUE);
        }
        if (forcepause)
        {   do
            {   wa_checkinput();
                process_code();
            } while (paused);
        }
#endif
}   }

EXPORT void emu_unpause(void)
{   if ((!rexx && paused) || forcepause)
    {   paused = FALSE;
        sound_on(TRUE);
        updatesmlgad(GADPOS_PAUSED, paused, TRUE);
        updatemenu(MENUITEM_PAUSED);
        settitle();
        blanker_off();
        updatepointer(FALSE, TRUE);
        draw_guide_ray(TRUE);
        redrawscreen(); // for guide ray
        clearkybd(); // so that we don't have keys stuck down if they released them while paused
#ifdef WIN32
        if (cheevos)
        {
#ifdef LOGCHEEVOS
           zprintf(TEXTPEN_VERBOSE, "RA_SetPaused(FALSE)\n");
#endif
           RA_SetPaused(FALSE);
        }
#endif
}   }

EXPORT void cripple(void)
{   crippled = TRUE;
    updatemenus();
    update_toolbar();
}
EXPORT void uncripple(void)
{   crippled = FALSE;
    updatemenus();
    update_toolbar();
}

EXPORT void fixextension(STRPTR extension, STRPTR passedfn, FLAG force, STRPTR suffix)
{   FLAG   found = FALSE;
    int    i;
    size_t length;

    // This routine should really only be used on the file component of the pathname.

    // force means we will replace an existing extension
    //  (typically used before showing an ASL save requester)
    // otherwise, we just add an extension if there is no recognised extension
    //  (typically used after showing an ASL load requester)

    length = strlen(passedfn);
    if (force) // saving
    {   if (length >= 1)
        {   // find extension
            for (i = (int) (length - 1); i >= 0; i--)
            {   /* if (passedfn[i] == '/' || passedfn[i] == '\\' || passedfn[i] == ':')
                {   break;
                } else */ if (passedfn[i] == '.')
                {   found = TRUE;
                    break;
            }   }
            if (found)
            {   passedfn[i] = EOS;
        }   }
        strcat(passedfn, suffix);
        strcat(passedfn, extension);
    } else // loading
    {   for (i = 0; i < KINDS; i++) // this is why filekind[].extension[0] needs to be fully populated
        {   if
            (   length > strlen(filekind[i].extension[0])
             && !stricmp(&passedfn[length - strlen(filekind[i].extension[0])], filekind[i].extension[0])
            )
            {   found = TRUE;
                break; // for speed
        }   }
        if (!found)
        {   strcat(passedfn, extension); // add extension
}   }   }

EXPORT ULONG crc32(UBYTE* address, int thesize)
{   ULONG crc = 0xFFFFFFFF;
    int   i;

    for (i = 0; i < thesize; i++)
    {   crc = ((crc >> 8) & 0x00FFFFFF) ^ crc32_table[(         crc        ^ *(address + i)) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
}

EXPORT ULONG crc32_cont(UBYTE* address, int thesize, ULONG oldcrc)
{   ULONG crc;
    int   i;

    crc = oldcrc ^ 0xFFFFFFFF;
    for (i = 0; i < thesize; i++)
    {   crc = ((crc >> 8) & 0x00FFFFFF) ^ crc32_table[(         crc        ^ *(address + i)) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
}

/* EXPORT UHUGE crc64(UBYTE* address, int thesize)
{   UHUGE crc = 0xFFFFFFFFFFFFFFFF;
    int   i;

    for (i = 0; i < thesize; i++)
    {   crc =  (crc << 8)               ^ crc64_table[((ULONG) (crc >> 56) ^ *(address + i)) & 0xFF];
    }
    return crc ^ 0xFFFFFFFFFFFFFFFF;
} */
EXPORT void crc64(UBYTE* address, int thesize)
{   ULONG index;
    int   i;

    crc64_h = 0xFFFFFFFF;
    crc64_l = 0xFFFFFFFF;
    for (i = 0; i < thesize; i++)
    {   index   = ((crc64_h >> 24) ^ *(address + i)) & 0xFF;
        crc64_h = ((crc64_h << 8) | (crc64_l >> 24)) ^ crc64_table_h[index];
        crc64_l =  (crc64_l << 8)                    ^ crc64_table_l[index];
    }
    crc64_h ^= 0xFFFFFFFF;
    crc64_l ^= 0xFFFFFFFF;
}

EXPORT void generate_crc32table(void)
{   ULONG crc;
    int   i, j;

    for (i = 0; i < 256; i++)
    {   crc = (ULONG) i;
        for (j = 8; j > 0; j--)
        {   if (crc & 1)
            {   crc = (crc >> 1) ^ 0xEDB88320L;
            } else
            {   crc >>= 1;
        }   }
        crc32_table[i] = crc;
}   }

EXPORT void hex1(char* out, UBYTE value)
{   ULONG digit;

    digit = value / 16;
    if (digit <= 9)
    {   *(out) = (char) ('0' + digit);
    } else
    {   *(out) = (char) ('A' + digit - 10);
    }

    digit = value % 16;
    if (digit <= 9)
    {   *(out + 1) = (char) ('0' + digit);
    } else
    {   *(out + 1) = (char) ('A' + digit - 10);
    }

    *(out + 2) = EOS;
}

EXPORT void hex2(char* out, UWORD value)
{   ULONG digit;

    // This routine deliberately doesn't append an EOS, for speed.

    digit = value / 4096;
    if (digit <= 9)
    {   *(out) = (char) ('0' + digit);
    } else
    {   *(out) = (char) ('A' + digit - 10);
    }

    digit = (value % 4096) / 256;
    if (digit <= 9)
    {   *(out + 1) = (char) ('0' + digit);
    } else
    {   *(out + 1) = (char) ('A' + digit - 10);
    }

    digit = (value % 256) / 16;
    if (digit <= 9)
    {   *(out + 2) = (char) ('0' + digit);
    } else
    {   *(out + 2) = (char) ('A' + digit - 10);
    }

    digit = value % 16;
    if (digit <= 9)
    {   *(out + 3) = (char) ('0' + digit);
    } else
    {   *(out + 3) = (char) ('A' + digit - 10);
}   }

EXPORT void engine_setup(void)
{   int i, j;

    srand((unsigned int) time(NULL));

    generate_crc32table();

    Clock2650Str[COMMASTRLEN - 1] =
    FrameStr[    COMMASTRLEN - 1] = EOS;
    for (i = 0; i < MONITORGADS; i++)
    {   monitor[i].string[2] =
        monitor[i].string[4] = EOS; // both are needed
    }
    for (i = 0; i < MEMGADGETS; i++)
    {   MemoryStr[i][2] = EOS;
    }
    for (i = 0; i < SUBWINDOWS; i++)
    {   subwin[i].hwnd = NULL;
        subwin[i].need = FALSE;
    }
    StatusText[0][0] =
    StatusText[1][0] =
    StatusText[2][0] =
    StatusText[3][0] = EOS;

    for (i = 0; i < 2; i++)
    {   printer[i].condensed = TRUE;
        printer[i].ribbon = 0; // means black
    }

    for (i = 0; i < 2; i++)
    {   for (j = 0; j < NUMKEYS; j++)
        {   keytable[j].keypads[i] = default_keypads[i][j];
    }   }
    for (i = 0; i < 4; i++)
    {   console[i] = default_console[i];
    }

    pgmtext[0] = EOS;
    for (i = 0; i < GAMEINFOLINES; i++)
    {   strcpy((char*) autotext[i], "-");
    }

    for (i = 0; i < HISTORYLINES; i++)
    {   olduserinput[i][0] = EOS;
    }

    for (i = 0; i < HISCORES; i++)
    {   hiscore[i].score          =
        hiscore[i].played         =
        hiscore[i].playedmicro    = 0;
        hiscore[i].thedatetime[0] =
        hiscore[i].username[0]    = '-';
        hiscore[i].thedatetime[1] =
        hiscore[i].username[1]    = EOS;
    }

    for (i = 0; i < SCANCODES; i++)
    {   keyframes[i] = 0;
    }

    for (i = 0; i < TOTALCHANNELS; i++)
    {   channel[i].playing        = FALSE;
    }

    for (i = 0; i < GUESTCHANNELS; i++)
    {   oldguestpitch[i]   =
        oldguestvolume[i]  = 0;
        MIDITrackHandle[i] =
        SMUSTrackHandle[i] = NULL;
    }

    for (i = 0; i < PATHS; i++)
    {   strcpy((char*) paths[i].path, paths[i].defpath);
        paths[i].filename[0] = EOS;
    }

#ifdef WIN32
    strcpy(recent[0], "&1 ");
    strcpy(recent[1], "&2 ");
    strcpy(recent[2], "&3 ");
    strcpy(recent[3], "&4 ");
    strcpy(recent[4], "&5 ");
    strcpy(recent[5], "&6 ");
    strcpy(recent[6], "&7 ");
    strcpy(recent[7], "&8 ");
#endif
#ifdef AMIGA
    strcpy((char*) recent[0], "1: ");
    strcpy((char*) recent[1], "2: ");
    strcpy((char*) recent[2], "3: ");
    strcpy((char*) recent[3], "4: ");
    strcpy((char*) recent[4], "5: ");
    strcpy((char*) recent[5], "6: ");
    strcpy((char*) recent[6], "7: ");
    strcpy((char*) recent[7], "8: ");
#endif
    recentmemmap[0] =
    recentmemmap[1] =
    recentmemmap[2] =
    recentmemmap[3] =
    recentmemmap[4] =
    recentmemmap[5] =
    recentmemmap[6] =
    recentmemmap[7] = -1;

    for (i = 32; i <= 255; i++)
    {   asciiname_short[i][0] =
        asciiname_short[i][2] = QUOTE;
#ifdef WIN32
        asciiname_short[i][1] = (i <= 127) ? i : '.';
#endif
#ifdef AMIGA
        asciiname_short[i][1] = i;
#endif
        asciiname_short[i][3] = EOS;
    }
    strcpy((char*) asciiname_short[127], "DEL");
    strcpy((char*) asciiname_short[149], "MW" ); // because 'ò' emits a beep, under Windows 7 at least
    strcpy((char*) asciiname_short[164], "CQ" ); // curved quote. otherwise a linefeed, under Windows 8.1 at least
    strcpy((char*) asciiname_short[165], "ELL"); // ellipsis. otherwise a linefeed, under Windows 8.1 at least
    strcpy((char*) asciiname_short[NC ], "NC" ); // user should never see this
    strcpy((char*) asciiname_short[BRK], "Brk");
    strcpy((char*) asciiname_short[HI ], "HI" );
    for (i = 0; i < 259; i++)
    {   strcpy((char*) asciiname_long[i], (const char*) asciiname_short[i]);
        if (i < 256)
        {   sprintf((char*) ENDOF(asciiname_long[i]), " ($%02X)", i);
        } else
        {   strcat((char*) asciiname_long[i], " (-)");
    }   }

    for (i = 0; i < MEMMAPS; i++)
    {   memmapinfo[i].channels = 0;
        for (j = 0; j < TOTALCHANNELS; j++)
        {   if (memmapinfo[i].channelused[j] == 1)
            {   memmapinfo[i].channels++;
    }   }   }

    cpu_setup();
    gfx_setup();
}

EXPORT void project_open(void)
{   FLAG found;
    int  i,
         length,
         rc;

    if (crippled)
    {   return;
    }

    macro_stop();
    // asl() turns sound off and on for us
    strcpy((char*) paths[PATHS_GAMES].temppath, (const char*) paths[PATHS_GAMES].path);
    rc = asl
    (   (STRPTR) LLL(
            MSG_ENGINE_OPEN,
            "Open Game/State/Recording/Tape/Disk" // perhaps append "/Background" or "/Bitmap" as well on WinArcadia
        ),
        PATTERN_OPEN,
        FALSE,
        (STRPTR) paths[PATHS_GAMES].path,
        (STRPTR) file_game,
        (STRPTR) paths[PATHS_GAMES].filename
    );
    if (rc == 5)
    {   audit(FALSE);
    }
    if (rc != EXIT_SUCCESS)
    {   return;
    }

    length = (int) strlen((const char*) paths[PATHS_GAMES].filename);
    found = FALSE;
    if (length)
    {   for (i = 0; i < length; i++)
        {   if (paths[PATHS_GAMES].filename[i] == '.')
            {   found = TRUE;
                break;
    }   }   }

    if (found)
    {   if (!((rc = engine_load(FALSE))))
        {   beep();
            return;
    }   }
    else
    {   switch (machine)
        {
        case ELEKTOR:
            fixextension(filekind[KIND_TVC].extension[0], (STRPTR) paths[PATHS_GAMES].filename, FALSE, "");
            if (!((rc = engine_load(FALSE))))
            {   fixextension(filekind[KIND_ZIP].extension[0], (STRPTR) paths[PATHS_GAMES].filename, TRUE, "");
                if (!engine_load(FALSE))
                {   beep();
                    return;
            }   }
        acase PIPBUG:
        case BINBUG:
        case CD2650:
        case MIKIT:
        case SELBST:
            fixextension(filekind[KIND_AOF].extension[0], (STRPTR) paths[PATHS_GAMES].filename, FALSE, "");
            if (!((rc = engine_load(FALSE))))
            {   fixextension(filekind[KIND_ZIP].extension[0], (STRPTR) paths[PATHS_GAMES].filename, TRUE, "");
                if (!engine_load(FALSE))
                {   beep();
                    return;
            }   }
        adefault: // eg. ARCADIA, INTERTON, INSTRUCTOR, coin-ops, PHUNSY
            fixextension(filekind[KIND_BIN].extension[0], (STRPTR) paths[PATHS_GAMES].filename, FALSE, "");
            if (!((rc = engine_load(FALSE))))
            {   fixextension(filekind[KIND_ZIP].extension[0], (STRPTR) paths[PATHS_GAMES].filename, TRUE, "");
                if (!engine_load(FALSE))
                {   beep();
                    return;
    }   }   }   }

    if (rc == 1 || rc == 3)
    {   break_pathname((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game);
        add_recent();
    }
    if (stricmp((const char*) paths[PATHS_GAMES].temppath, (const char*) paths[PATHS_GAMES].path)) // if directory path has changed
    {   audit(FALSE);
    }
#ifdef AMIGA
    else
    {   if (showsidebars[wsm])
        {   DISCARD SetGadgetAttrs
            (   gadgets[GID_MA_LB1],
                MainWindowPtr,
                NULL,
                LISTBROWSER_Selected, (ULONG) ~0,
            TAG_END); // this autorefreshes
        }

        currentgame = -1;
    }
#endif
// how to do this for IBM-PC?
    setselection();

    sound_off(FALSE);
    sound_on(TRUE);
}

/* This routine returns its results in ax[dest] and ay[dest]. */
EXPORT void engine_dopaddle(int source, int dest)
{   FLAG kybdonly;

    if (axes[0] || axes[1])
    {   return;
    }

    // centred value of >= $70 is needed for Interton SUPERINV
    // centred value of <= $6F is needed for Elektor JOYSTICK
    // very low left X-value is needed for Interton INVADERS
    // 2636 PVI datasheet recommends 20 and 225 as min and max values

    dx[dest] = dy[dest] = 0;
    kybdonly = system_dopaddle(source, dest);
    if
    (    KeyDown(keytable[GUESTKEY_UPLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_UPRT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNRT].keypads[source])
    )
    {   dx[dest] =
        dy[dest] = -1;
    } elif
    (   !KeyDown(keytable[GUESTKEY_UPLT].keypads[source])
     &&  KeyDown(keytable[GUESTKEY_UPRT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNRT].keypads[source])
    )
    {   dx[dest] =  1;
        dy[dest] = -1;
    } elif
    (   !KeyDown(keytable[GUESTKEY_UPLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_UPRT].keypads[source])
     &&  KeyDown(keytable[GUESTKEY_DNLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNRT].keypads[source])
    )
    {   dx[dest] = -1;
        dy[dest] =  1;
    } elif
    (   !KeyDown(keytable[GUESTKEY_UPLT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_UPRT].keypads[source])
     && !KeyDown(keytable[GUESTKEY_DNLT].keypads[source])
     &&  KeyDown(keytable[GUESTKEY_DNRT].keypads[source])
    )
    {   dx[dest] =
        dy[dest] =  1;
    } else
    {   if   ( KeyDown(keytable[GUESTKEY_UP].keypads[source]) && !KeyDown(keytable[GUESTKEY_DN].keypads[source])) dy[dest] = -1;
        elif (!KeyDown(keytable[GUESTKEY_UP].keypads[source]) &&  KeyDown(keytable[GUESTKEY_DN].keypads[source])) dy[dest] =  1;
        if   ( KeyDown(keytable[GUESTKEY_LT].keypads[source]) && !KeyDown(keytable[GUESTKEY_RT].keypads[source])) dx[dest] = -1;
        elif (!KeyDown(keytable[GUESTKEY_LT].keypads[source]) &&  KeyDown(keytable[GUESTKEY_RT].keypads[source])) dx[dest] =  1;
    }

    if   (wheremouse == 28 + (dest * 4)) dy[dest] = -1;
    elif (wheremouse == 29 + (dest * 4)) dx[dest] = -1;
    elif (wheremouse == 30 + (dest * 4)) dy[dest] =  1;
    elif (wheremouse == 31 + (dest * 4)) dx[dest] =  1;

    if
    (   dest == 0
     && p1rumble
     && useff[source]
#ifdef WIN32
     && (hostcontroller[source] == CONTROLLER_1STDJOY || hostcontroller[source] == CONTROLLER_2NDDJOY)
#endif
#ifdef AMIGA
     && (hostcontroller[source] == CONTROLLER_1STAPAD || hostcontroller[source] == CONTROLLER_2NDAPAD)
#endif
    )
    {   ff_on(guest_to_host_joy(source), p1rumble);
    } elif
    (   dest == 1
     && p2rumble
     && useff[source]
#ifdef WIN32
     && (hostcontroller[source] == CONTROLLER_1STDJOY || hostcontroller[source] == CONTROLLER_2NDDJOY)
#endif
#ifdef AMIGA
     && (hostcontroller[source] == CONTROLLER_1STAPAD || hostcontroller[source] == CONTROLLER_2NDAPAD)
#endif
    )
    {   ff_on(guest_to_host_joy(source), p2rumble);
    } else
    {   ff_decay(guest_to_host_joy(source));
    }

    if (dx[dest] == 0 && dy[dest] == 0 && !kybdonly)
    {   return;
    }

    if (analog)
    {   // host is digital or keyboard, guest is analog
        if (dx[dest] == 0 && dy[dest] == 0)
        {   if (springloaded)
            {   ax[dest] = ay[dest] = machines[machine].digipos[1];
        }   }
        else
        {   if   (dx[dest] == -1) { ax[dest] -= sensitivity[source]; if (ax[dest] <   0) ax[dest] =   0; }
            elif (dx[dest] ==  1) { ax[dest] += sensitivity[source]; if (ax[dest] > 255) ax[dest] = 255; }

            if   (dy[dest] == -1) { ay[dest] -= sensitivity[source]; if (ay[dest] <   0) ay[dest] =   0; }
            elif (dy[dest] ==  1) { ay[dest] += sensitivity[source]; if (ay[dest] > 255) ay[dest] = 255; }
    }   }
    else
    {   // host is digital or keyboard, guest is digital
        ax[dest] = machines[machine].digipos[dx[dest] + 1];
        ay[dest] = machines[machine].digipos[dy[dest] + 1];
}   }

EXPORT void music_mousedown(int whichbutton, int mousex, int mousey)
{   FAST UBYTE t;
    FAST int   i;
#ifdef WIN32
    FAST POINT thepoint;
    FAST RECT  therect;
#endif

    if (recmode == RECMODE_PLAY)
    {   return;
    }

    // assert(subwin[SUBWINDOW_MUSIC].hwnd);

#ifdef WIN32
    thepoint.x = mousex;
    thepoint.y = mousey;
    ClientToScreen(subwin[SUBWINDOW_MUSIC].hwnd, &thepoint);
    DISCARD GetWindowRect(GetDlgItem(subwin[SUBWINDOW_MUSIC].hwnd, IDC_MUSIC), &therect);
    mousex = thepoint.x - therect.left;
    mousey = thepoint.y - therect.top;
#endif
    mousex /= 2;
    mousey /= 2;

    for (i = 0; i < NOTES; i++)
    {   if
        (   (   mousex >= notes[i].first_leftx   -  6
             && mousex <= notes[i].first_rightx  -  6
             && mousey >= NOTES_FIRST_TOPY       - 11
             && mousey <= NOTES_FIRST_BOTTOMY    - 11
            )
         || (   notes[i].colour == EMUBRUSH_WHITE
             && mousex >= notes[i].second_leftx  -  6
             && mousex <= notes[i].second_rightx -  6
             && mousey >= NOTES_SECOND_TOPY      - 11
             && mousey <= NOTES_SECOND_BOTTOMY   - 11
        )   )
        {   t = (region == REGION_NTSC) ? (notes[i].ntscval) : (notes[i].palval);
            if (t == 0 || (machine == ARCADIA && t >= 0x80))
            {   return; // ghosted note
            }

            wheremusicmouse[whichbutton] = i;

            if (whichbutton == 0) // LMB
            {   if (machine == ARCADIA)
                {   memory[A_PITCH ] &= 0x80;
                    memory[A_PITCH ] |= t;
                    memory[A_VOLUME] |= 8; // turn tone on
                    if (!(memory[A_VOLUME] & 0x07)) // if guest volume is silent
                    {   memory[A_VOLUME] |= 7; // set guest volume to maximum
                }   }
                elif (machines[machine].pvis)
                {   memory[pvibase + PVI_PITCH] = t;
                    if (machine == INTERTON || memmap == MEMMAP_F)
                    {   memory[IE_NOISE] |= 4; // turn tone on
                        if (memmap == MEMMAP_F)
                        {   memory[0x1D0E] |= 0xF; // set guest tone volume to maximum
            }   }   }   }
            else // RMB
            {   if (machine == ARCADIA)
                {   memory[A_PITCH ] &= 0x80;
                    memory[A_PITCH ] |= t;
                    memory[A_VOLUME] |= 0x10; // turn noise on
                    if (!(memory[A_VOLUME] & 0x07)) // if guest volume is silent
                    {   memory[A_VOLUME] |= 7; // set guest volume to maximum
                }   }
                elif (machine == INTERTON || memmap == MEMMAP_F)
                {   memory[pvibase + PVI_PITCH] = t;
                    memory[IE_NOISE] |= 8; // turn noise on
            }   }

            playsound(FALSE);
            return;
    }   }

    wheremusicmouse[whichbutton] = -1;
}

EXPORT void music_mouseup(int whichbutton)
{   if (wheremusicmouse[whichbutton] != -2)
    {   if (whichbutton == 0) // LMB
        {   if (machine == ARCADIA)
            {   memory[A_VOLUME] &= 0xF7; // turn tone off
            } elif (machines[machine].pvis)
            {   memory[pvibase + PVI_PITCH] = 0; // set tone to rest
                if (machine == INTERTON || memmap == MEMMAP_F)
                {   memory[IE_NOISE] &= 0xFB; // turn tone off
                    if (memmap == MEMMAP_F)
                    {   memory[0x1D0E] &= 0xF0; // set guest tone volume to silent
        }   }   }   }
        else // RMB
        {   if (machine == ARCADIA)
            {   memory[A_VOLUME] &= 0xEF; // turn noise off
            } elif (machine == INTERTON || memmap == MEMMAP_F)
            {   memory[IE_NOISE] &= 0xF7; // turn noise off
        }   }

        playsound(FALSE);
        wheremusicmouse[whichbutton] = -2;
}   }

EXPORT void playsound(FLAG force)
{   FAST          FLAG   firstchan;
    FAST          ULONG  temp1, temp2;
    FAST          UBYTE  MIDIBuffer[4],
                         midivolume,
                         oldsmusvolume,
                         SMUSBuffer[2];
    FAST          int    i,
                         length;
    FAST          float  hertz;
#ifdef DEBUGMIDI
    FAST          int    j;
#endif
    PERSIST const float  lb_div[13 + 1] =
{   0.0, // $0000
  478.0, // $0001
  451.0, // $0002
  426.0, // $0004
  402.0, // $0008
  379.0, // $0010
  358.0, // $0020
  338.0, // $0040
  319.0, // $0080
  301.0, // $0100
  284.0, // $0200
  268.0, // $0400
  253.0, // $0800
  239.0  // $1000
};
    /* guestvolume[]: indexed by guest channel.
                      contents are stored in guest format.
       guestpitch[]:  indexed by guest channel.
                      contents are stored in guest format.

       Although Arcadia/PIPBUG/CD2650 and Interton/Elektor volumes do not match,
       this is unimportant as playsound(TRUE) is called when changing
       machines. Thus, Arcadia/PIPBUG/CD2650 volumes are never compared against
       Interton/Elektor volumes. */

    if (!sound)
    {   return;
    }

    for (i = 0; i < GUESTCHANNELS; i++)
    {   guestpitch[i]  =
        guestvolume[i] = 0;
    }

    if (machines[machine].pvis >= 1)
    {   if ((whichgame == KABOOM1POS || whichgame == KABOOM2POS) && memory[pvibase + PVI_PITCH] == 0)
        {
#ifdef KABOOMCLICKS
            play_sample(SAMPLE_CLICK);
#else
            guestpitch[TONE_1STXVI] = 1;
#endif
        } else
        {   guestpitch[TONE_1STXVI] = (UWORD) memory[pvibase + PVI_PITCH];
        }
        if
        (   memmap == MEMMAP_F
         && (memory[PSG_MIXER1] & 0x40)
        )
        {   guestvolume[TONE_1STXVI] = memory[PSG_PORTA1] & 0xF;
        } elif (machine == INTERTON || memmap == MEMMAP_F)
        {   if     ((memory[IE_NOISE] & 0x04) == 0x00)
            {   guestvolume[TONE_1STXVI] =  0; // 0%
            } elif ((memory[IE_NOISE] & 0xC0) == 0xC0)
            {   guestvolume[TONE_1STXVI] =  4; // 25%
            } elif ((memory[IE_NOISE] & 0xC0) == 0x80)
            {   guestvolume[TONE_1STXVI] =  6; // 37.5% (not 50%! See Elektor mag, Jul 1982, p. 78.)
            } elif ((memory[IE_NOISE] & 0xC0) == 0x40)
            {   guestvolume[TONE_1STXVI] = 12; // 75%
            } else
            {   guestvolume[TONE_1STXVI] = 15; // 100%
        }   }
        else
        {   guestvolume[TONE_1STXVI] = 15; // 4/4
        }
        if (machines[machine].pvis >= 2)
        {   guestpitch[TONE_2NDXVI]      = memory[pvibase + 0x100 + PVI_PITCH];
            guestvolume[TONE_2NDXVI]     = 15;
            if (machines[machine].pvis >= 3)
            {   guestpitch[TONE_3RDXVI]  = memory[pvibase + 0x200 + PVI_PITCH];
                guestvolume[TONE_3RDXVI] = 15;
    }   }   }

    switch (machine)
    {
    case ARCADIA:
        if ((memory[A_VOLUME]) & 0x08)
        {   guestpitch[TONE_1STXVI]   = memory[A_PITCH]  & 0x7F;
            guestvolume[TONE_1STXVI]  = memory[A_VOLUME] & 0x07; // 0..7
        }
        if ((memory[A_VOLUME]) & 0x10)
        {   guestpitch[NOISE_1STXVI]  = memory[A_PITCH]  & 0x7F;
            guestvolume[NOISE_1STXVI] = memory[A_VOLUME] & 0x07; // 0..7
        }
    acase INTERTON:
    case ELEKTOR:
        if (memmap == MEMMAP_E)
        {   guestpitch[NOISE_1STXVI]  =
            guestvolume[NOISE_1STXVI] = 0;
            break;
        }

        if (bangercharging)
        {   if (!(memory[IE_NOISE] & 0x10))
            {   bangercharging = FALSE;
                temp1 = cycles_2650 - bangfrom;
             /* Typical values are:
                          66         for Kaboom
                       7,623.. 7,638 for Noise Explosion
                About 16,818..16,992 for Hunting
                About 35,499..35,520 for Grand Prix */
                if (temp1 >= 7500)
                {   play_sample(SAMPLE_EXPLOSION);
                } else
                {   sound_stop(GUESTCHANNELS + SAMPLE_EXPLOSION);
                    play_sample(SAMPLE_CLICK);
        }   }   }
        else
        {   if (memory[IE_NOISE] & 0x10)
            {   bangercharging = TRUE;
                bangfrom       = cycles_2650;
        }   }

        if ((memory[IE_NOISE] & 0x8) && memory[pvibase + PVI_PITCH])
        {   guestpitch[NOISE_1STXVI]      = (UWORD) memory[pvibase + PVI_PITCH];
            if     ((memory[IE_NOISE] & 0xC0) == 0xC0)
            {   guestvolume[NOISE_1STXVI] =  4; // 1/4
            } elif ((memory[IE_NOISE] & 0xC0) == 0x80)
            {   guestvolume[NOISE_1STXVI] =  8; // 2/4
            } elif ((memory[IE_NOISE] & 0xC0) == 0x40)
            {   guestvolume[NOISE_1STXVI] = 12; // 3/4
            } else
            {   guestvolume[NOISE_1STXVI] = 15; // 4/4
        }   }
        else
        {   guestpitch[NOISE_1STXVI]  =
            guestvolume[NOISE_1STXVI] = 0;
        }
    acase ZACCARIA:
        if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
        {   temp1 =  lb_snd & 0x00001FFF;
            guestpitch[TONE_1STLB1] =
            guestpitch[TONE_1STLB2] = 0;
            firstchan = TRUE;
            for (i = 1; i <= 13; i++)
            {   if (temp1 & (1 << (i - 1)))
                {   if (firstchan)
                    {   guestpitch[TONE_1STLB1] = i;
                        firstchan = FALSE;
                    } else
                    {   guestpitch[TONE_1STLB2] = i;
                        break;
            }   }   }

            temp2 = (lb_snd & 0x03FFE000) >> 12;
            guestpitch[TONE_2NDLB1] =
            guestpitch[TONE_2NDLB2] = 0;
            firstchan = TRUE;
            for (i = 1; i <= 13; i++)
            {   if (temp2 & (1 << (i - 1)))
                {   if (firstchan)
                    {   guestpitch[TONE_2NDLB1] = i;
                        firstchan = FALSE;
                    } else
                    {   guestpitch[TONE_2NDLB2] = i;
                        break;
            }   }   }

            guestvolume[TONE_1STLB1] =
            guestvolume[TONE_1STLB2] =
            guestvolume[TONE_2NDLB1] =
            guestvolume[TONE_2NDLB2] = 15;

#ifdef DEBUGSOUND
            view_tms();
#endif
        } elif (memmap == MEMMAP_GALAXIA)
        {   // squealer
            guestpitch[TONE_A1] = squeal;
            if (squeal)
            {   guestvolume[TONE_A1] =  6;
            } else
            {   guestvolume[TONE_A1] =  0;
            }

            // throbber
            if (ioport[PORTD].contents & 8)
            {
#ifdef WIN32
                guestpitch[ TONE_B1] = 0xFF; // arbitrary meaningless value
#endif
#ifdef AMIGA
                guestpitch[ TONE_B1] = throb;
#endif
                guestvolume[TONE_B1] =  4;
            } else
            {   guestpitch[ TONE_B1] =  0;
                guestvolume[TONE_B1] =  0;
        }   }
    acase PIPBUG:
        if (whichgame == MUSIC1POS || whichgame == MUSIC2POS)
        {   if (iar == 0x4A5)
            {   guestpitch[TONE_1STXVI] = r[0];
                if (pipbug_getpitch(guestpitch[TONE_1STXVI]) != 0.0)
                {   guestvolume[TONE_1STXVI] = 7;
                } else
                {   guestvolume[TONE_1STXVI] = 0;
            }   }
            else
            {   guestpitch[TONE_1STXVI]  = oldguestpitch[TONE_1STXVI];
                guestvolume[TONE_1STXVI] = oldguestvolume[TONE_1STXVI];
        }   }
        elif (whichgame == PIPBUG_MORSEPOS && iar == 0x49B)
        {   guestpitch[TONE_1STXVI]  = 0x55; // middle A (440 Hz)
            guestvolume[TONE_1STXVI] = 7;
        }
        if (horn)
        {   guestpitch[TONE_3RDXVI] = hornpitch ? 2 : 1;
            guestvolume[TONE_3RDXVI] = 7;
        }
    acase INSTRUCTOR:
        if (whichgame == SI50_THEMEPOS)
        {   if (iar == 0x1F)
            {   guestpitch[TONE_1STXVI]  = r[3] + 1;
                guestvolume[TONE_1STXVI] = 7;
            } else
            {   guestpitch[TONE_1STXVI]  = oldguestpitch[TONE_1STXVI];
                guestvolume[TONE_1STXVI] = oldguestvolume[TONE_1STXVI];
        }   }
    acase CD2650:
    case SELBST:
        if (tone)
        {   guestpitch[TONE_1STXVI]  = 0x55; // middle A (440 Hz)
            guestvolume[TONE_1STXVI] = 7;
        } else
        {   guestpitch[TONE_1STXVI]  =
            guestvolume[TONE_1STXVI] = 0;
        }
    acase PHUNSY:
        if (whichgame == PIANOPOS)
        {   if (iar == 0x1816)
            {   guestpitch[TONE_1STXVI] = r[3] + 1;
                if (phunsy_getpianopitch(guestpitch[TONE_1STXVI]) != 0.0)
                {   guestvolume[TONE_1STXVI] = 7;
                } else
                {   guestvolume[TONE_1STXVI] = 0;
            }   }
            elif (iar == 0x1827)
            {   guestpitch[TONE_1STXVI]  =
                guestvolume[TONE_1STXVI] = 0;
            } // else don't change from previous value
        } elif (whichgame == PHUNSY_THEMEPOS)
        {   // assert(iar == 0x1827);
            guestpitch[TONE_1STXVI]  = r[3] + 1;
            guestvolume[TONE_1STXVI] = 7;
        } elif (whichgame == BELMACHPOS || whichgame == BELMACH0POS)
        {   if ((r[0] & 0x3E) == 0x3E) // rest
            {   guestpitch[TONE_1STXVI]  =
                guestvolume[TONE_1STXVI] = 0;
            } else
            {   guestpitch[TONE_1STXVI]  = r[0] & 0x3F;
                guestvolume[TONE_1STXVI] = 7;
        }   }
    acase PONG:
    case TYPERIGHT:
        if (ponghertz)
        {   guestpitch[TONE_1STXVI]  = ponghertz;
            guestvolume[TONE_1STXVI] = 7;
        }
    acase MIKIT:
        if (whichgame == MIKITMUSICPOS)
        {   if (iar >= 0x528 && iar <= 0x560)
            {   guestpitch[TONE_1STXVI]  = r[3];
                guestvolume[TONE_1STXVI] = 7;
            } else
            {   guestpitch[TONE_1STXVI]  = oldguestpitch[TONE_1STXVI];
                guestvolume[TONE_1STXVI] = oldguestvolume[TONE_1STXVI];
    }   }   }

    if (belling[0]) // machine bell
    {   guestpitch[TONE_2NDXVI] = 1;
        guestvolume[TONE_2NDXVI] = 7; // full
    }
    if (belling[1]) // printer bell
    {   guestpitch[TONE_3RDXVI] = 1;
        guestvolume[TONE_3RDXVI] = 7; // full
    }

    if (memmap == MEMMAP_F)
    {   // 1st PSG, output channel A
        if (!(memory[PSG_AMPLITUDEA1] & 0x10))
        {   guestvolume[TONE_A1]  =
            guestvolume[NOISE_A1] = memory[PSG_AMPLITUDEA1] & 0x0F;
        } else
        {   guestvolume[TONE_A1]  =
            guestvolume[NOISE_A1] = 15;
        }
        if (!(memory[PSG_MIXER1] &    1)) // 1st tone A enable
        {   guestpitch[TONE_A1] = ((memory[PSG_PITCHA1_H] & 0x0F) * 256) + memory[PSG_PITCHA1_L];
            if (guestpitch[TONE_A1] == 0)
            {   guestpitch[TONE_A1] = 1;
        }   }
        else
        {   guestpitch[TONE_A1] = 0;
        }
        if (!(memory[PSG_MIXER1] &    8)) // 1st noise A enable
        {   guestpitch[NOISE_A1] = memory[PSG_PITCHD1] & 0x1F;
        } else
        {   guestpitch[NOISE_A1] = 0;
        }

        // 1st PSG, output channel B
        if (!(memory[PSG_AMPLITUDEB1] & 0x10))
        {   guestvolume[TONE_B1] =
            guestvolume[NOISE_B1] = memory[PSG_AMPLITUDEB1] & 0x0F;
        } else
        {   guestvolume[TONE_B1] =
            guestvolume[NOISE_B1] = 15;
        }
        if (!(memory[PSG_MIXER1] &    2)) // 1st tone B enable
        {   guestpitch[TONE_B1] = ((memory[PSG_PITCHB1_H] & 0x0F) * 256) + memory[PSG_PITCHB1_L];
        } else
        {   guestpitch[TONE_B1] = 0;
        }
        if (!(memory[PSG_MIXER1] & 0x10)) // 1st noise B enable
        {   guestpitch[NOISE_B1] = memory[PSG_PITCHD1] & 0x1F;
        } else
        {   guestpitch[NOISE_B1] = 0;
        }

        // 1st PSG, output channel C
        if (!(memory[PSG_AMPLITUDEC1] & 0x10))
        {   guestvolume[TONE_C1]  =
            guestvolume[NOISE_C1] = memory[PSG_AMPLITUDEC1] & 0x0F;
        } else
        {   guestvolume[TONE_C1]  =
            guestvolume[NOISE_C1] = 15;
        }
        if (!(memory[PSG_MIXER1] &    4)) // 1st tone C enable
        {   guestpitch[TONE_C1] = ((memory[PSG_PITCHC1_H] & 0x0F) * 256) + memory[PSG_PITCHC1_L];
        } else
        {   guestpitch[TONE_C1] = 0;
        }
        if (!(memory[PSG_MIXER1] & 0x20)) // 1st noise C enable
        {   guestpitch[NOISE_C1] = memory[PSG_PITCHD1] & 0x1F;
        } else
        {   guestpitch[NOISE_C1] = 0;
        }

        // 2nd PSG, output channel A
        if (!(memory[PSG_AMPLITUDEA2] & 0x10))
        {   guestvolume[TONE_A2]  =
            guestvolume[NOISE_A2] = memory[PSG_AMPLITUDEA2] & 0x0F;
        } else
        {   guestvolume[TONE_A2]  =
            guestvolume[NOISE_A2] = 15;
        }
        if (!(memory[PSG_MIXER2] &    1)) // 2nd tone A enable
        {   guestpitch[TONE_A2] = ((memory[PSG_PITCHA2_H] & 0x0F) * 256) + memory[PSG_PITCHA2_L];
        } else
        {   guestpitch[TONE_A2] = 0;
        }
        if (!(memory[PSG_MIXER2] &    8)) // 2nd noise A enable
        {   guestpitch[NOISE_A2] = memory[PSG_PITCHD2] & 0x1F;
        } else
        {   guestpitch[NOISE_A2] = 0;
        }

        // 2nd PSG, output channel B
        if (!(memory[PSG_AMPLITUDEB2] & 0x10))
        {   guestvolume[TONE_B2]  =
            guestvolume[NOISE_B2] = memory[PSG_AMPLITUDEB2] & 0x0F;
        } else
        {   guestvolume[TONE_B2]  =
            guestvolume[NOISE_B2] = 15;
        }
        if (!(memory[PSG_MIXER2] &    2)) // 2nd tone B enable
        {   guestpitch[TONE_B2] = ((memory[PSG_PITCHB2_H] & 0x0F) * 256) + memory[PSG_PITCHB2_L];
        } else
        {   guestpitch[TONE_B2] = 0;
        }
        if (!(memory[PSG_MIXER2] & 0x10)) // 2nd noise B enable
        {   guestpitch[NOISE_B2] = memory[PSG_PITCHD2] & 0x1F;
        } else
        {   guestpitch[NOISE_B2] = 0;
        }

        // 2nd PSG, output channel C
        if (!(memory[PSG_AMPLITUDEC2] & 0x10))
        {   guestvolume[TONE_C2]  =
            guestvolume[NOISE_C2] = memory[PSG_AMPLITUDEC2] & 0x0F;
        } else
        {   guestvolume[TONE_C2]  =
            guestvolume[NOISE_C2] = 15;
        }
        if (!(memory[PSG_MIXER2] &    4)) // 2nd tone C enable
        {   guestpitch[TONE_C2] = ((memory[PSG_PITCHC2_H] & 0x0F) * 256) + memory[PSG_PITCHC2_L];
        } else
        {   guestpitch[TONE_C2] = 0;
        }
        if (!(memory[PSG_MIXER2] & 0x20)) // 2nd noise C enable
        {   guestpitch[NOISE_C2] = memory[PSG_PITCHD2] & 0x1F;
        } else
        {   guestpitch[NOISE_C2] = 0;
    }   }

    for (i = FIRSTGUESTTONE; i <= LASTGUESTTONE; i++)
    {   if (guestpitch[i] && guestvolume[i])
        {   if
            (   force
             || !channel[i].playing
             || guestpitch[i]  != oldguestpitch[i]
             || guestvolume[i] != oldguestvolume[i]
            )
            {   switch (i)
                {
                case TONE_1STXVI: // 0
                    switch (machine)
                    {
                    case PIPBUG:
                    case CD2650:
                    case SELBST:
                        hertz = pipbug_getpitch(guestpitch[i]);
                    acase INSTRUCTOR:
                        if (whichgame == SI50_THEMEPOS)
                        {   hertz = (float) ((dividend * 1.5) / guestpitch[i]);
                        }
                    acase PHUNSY:
                        if (whichgame == PIANOPOS)
                        {   hertz = phunsy_getpianopitch(guestpitch[i]);
                        } elif (whichgame == PHUNSY_THEMEPOS)
                        {   hertz = (float) (dividend / guestpitch[i]);
                        } else
                        {   // assert(whichgame == BELMACHPOS || whichgame == BELMACH0POS);
                            hertz = phunsy_getbelmachpitch(guestpitch[i]);
                        }
                    acase MIKIT:
                        if (retune)
                        {   hertz = mikit_retune((UBYTE) guestpitch[i]);
                        } else
                        {   hertz = (float) guestpitch[i];
                        }
                    acase PONG:
                    case TYPERIGHT:
                        hertz = (float) ponghertz;
                    adefault: // ARCADIA, INTERTON, ELEKTOR, coin-ops
#ifdef SHOWTONES
                        if (region == REGION_NTSC)
                        {   zprintf(TEXTPEN_VERBOSE, "Playing note %s.\n", idealfreq_ntsc[guestpitch[i]].name);
                        } else
                        {   zprintf(TEXTPEN_VERBOSE, "Playing note %s.\n", idealfreq_pal[guestpitch[i]].name);
                        }
#endif
                        if (retune)
                        {   hertz = (region == REGION_NTSC) ? (idealfreq_ntsc[guestpitch[i]].hertz) : (idealfreq_pal[guestpitch[i]].hertz);
                        } else
                        {   hertz = (float) (dividend / (guestpitch[i] + 1)); // desired frequency of the waveform
                    }   }
                acase TONE_2NDXVI: // 1
                case  TONE_3RDXVI: // 2
                    if (machines[machine].pvis)
                    {   if (retune)
                        {   hertz = (region == REGION_NTSC) ? (idealfreq_ntsc[guestpitch[i]].hertz) : (idealfreq_pal[guestpitch[i]].hertz);
                        } else
                        {   hertz = (float) (dividend / (guestpitch[i] + 1)); // desired frequency of the waveform
                    }   }
                    else // bells
                    {   if (i == TONE_2NDXVI) // machine bell
                        {   hertz = 800.0;
                        } else
                        {   // assert(i == TONE_3RDXVI);
                            if (machine == TWIN) // C306C printer bell
                            {   hertz = 2000.0; // guess
                            } elif (machine == PIPBUG) // robot horn
                            {   hertz = hornpitch ? (float) 505.0 : (float) 320.0;
                    }   }   }
                acase 3: // TONE_1STLB1 and TONE_A1
                    if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                    {   hertz = (float) ( 62500.0 / lb_div[guestpitch[i]]);
                    } elif (memmap == MEMMAP_F)
                    {   hertz = (float) (110837.0 / guestpitch[i]); // desired frequency of the waveform
                    } elif (memmap == MEMMAP_GALAXIA) // squealer
                    {   hertz = (float) (    16.0 * guestpitch[i]); // 16..4080 Hz
                    }
                acase 4: // TONE_1STLB2 and TONE_B1
                    if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                    {   hertz = (float) ( 62500.0 / lb_div[guestpitch[i]]);
                    } elif (memmap == MEMMAP_F)
                    {   hertz = (float) (110837.0 / guestpitch[i]); // desired frequency of the waveform
                    } elif (memmap == MEMMAP_GALAXIA) // throbber
                    {
#ifdef WIN32
                        hertz = (float) 220.0; // arbitrary meaningless value
#endif
#ifdef AMIGA
                        if (throb <= 7) // 1.. 7 -> 220..244
                        {   hertz = 216.0 + (throb * 4.0);
                        } else      // 8..12 -> 240..224
                        {   hertz = 272.0 - (throb * 4.0);
                        }
#endif
                    }
                acase 5: // TONE_2NDLB1 and TONE_C1
                case  6: // TONE_2NDLB2 and TONE_A2
                    if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                    {   hertz = (float) (125000.0 / lb_div[guestpitch[i]]);
                    } elif (memmap == MEMMAP_F)
                    {   hertz = (float) (110837.0 / guestpitch[i]); // desired frequency of the waveform
                    }
                acase TONE_B2: // 7
                case  TONE_C2: // 8
                    hertz = (float) (110837.0 / guestpitch[i]); // desired frequency of the waveform
                }

#ifdef DEBUGSOUND
                zprintf(TEXTPEN_VERBOSE, "Channel %d is playing tone at pitch %f, vol %d on cycle %u.\n", i, hertz, guestvolume[i], cycles_2650);
#endif
                chan_status[i] = CHAN_PLAY;
                chan_hertz[i]  = hertz;
                chan_volume[i] = guestvolume[i];
        }   }
        else
        {   if (chan_status[i] == CHAN_PLAY)
            {   chan_status[i] = CHAN_PLAYTHENSTOP;
                // don't touch chan_hertz[i] nor chan_volume[i]
            } else
            {   chan_status[i] = CHAN_STOP;
    }   }   }

    for (i = FIRSTGUESTNOISE; i <= LASTGUESTNOISE; i++)
    {   if (guestpitch[i] && guestvolume[i])
        {   if
            (   force
             || !channel[i].playing
             || guestvolume[i] != oldguestvolume[i]
             || guestpitch[i] != oldguestpitch[i]
            )
            {   if (i == NOISE_1STXVI)
                {   hertz = (float) (dividend / (guestpitch[i] + 1)); // desired frequency of the waveform
                } else
                {   hertz = (float) (110837.0 / guestpitch[i]);
                }

#ifdef DEBUGSOUND
                zprintf(TEXTPEN_VERBOSE, "Channel %d is playing noise at pitch %f, vol %d on cycle %u.\n", i, hertz, guestvolume[i], cycles_2650);
#endif
                chan_status[i] = CHAN_PLAY;
                chan_hertz[i]  = hertz;
                chan_volume[i] = guestvolume[i];
        }   }
        else
        {   if (chan_status[i] == CHAN_PLAY)
            {   chan_status[i] = CHAN_PLAYTHENSTOP;
                // don't touch chan_hertz[i] nor chan_volume[i]
            } else
            {   chan_status[i] = CHAN_STOP;
    }   }   }

    if (MIDIHandle)
    {   for (i = 0; i < GUESTCHANNELS; i++)
        {   if
            (   memmapinfo[memmap].channelused[i]
             && (   oldguestpitch[i]  != guestpitch[i]
                 || oldguestvolume[i] != guestvolume[i]
            )   )
            {   if (guestpitch[i])
                {   length = variablelength(frames - miditime[i], MIDIBuffer);
                    DISCARD fwrite(MIDIBuffer, length, 1, MIDITrackHandle[i]);
                    mtrk[i] += length;
#ifdef DEBUGMIDI
                    zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d, delay:", frames, i);
                    for (j = 0; j < 4; j++)
                    {   if (j < length)
                        {   zprintf(TEXTPEN_VERBOSE, " $%02X", MIDIBuffer[j]);
                        } else
                        {   zprintf(TEXTPEN_VERBOSE, "    ");
                    }   }
#endif

                    if (oldguestpitch[i] && midiplaying[i]) // we were already playing a note, so we need to insert a rest (and a zero delay) first
                    {   MIDIBuffer[0] = 0x80 + i; // note off
                        if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                        {   if (i == TONE_1STLB1 || i == TONE_1STLB2)
                            {   MIDIBuffer[1] = lb_note[oldguestpitch[i]].lowmidi;
                            } else
                            {   // assert(i == TONE_2NDLB1 || i == TONE_2NDLB2);
                                MIDIBuffer[1] = lb_note[oldguestpitch[i]].highmidi;
                        }   }
                        else
                        {   MIDIBuffer[1] = (region == REGION_NTSC) ? (idealfreq_ntsc[oldguestpitch[i]].midi) : (idealfreq_pal[oldguestpitch[i]].midi);
                        }
                        MIDIBuffer[2] = 0x40; // volume
                        MIDIBuffer[3] = 0x00; // delay
                        DISCARD fwrite(MIDIBuffer, 4, 1, MIDITrackHandle[i]);
                        mtrk[i] += 4;
#ifdef DEBUGMIDI
                        zprintf
                        (   TEXTPEN_VERBOSE,
                            ", rest: $8%X $%02X $40\n" \
                            "Frame %d, channel #%2d, delay: $00            ",
                            i,
                            (region == REGION_NTSC) ? (idealfreq_ntsc[oldguestpitch[i]].midi) : (idealfreq_pal[oldguestpitch[i]].midi),
                            frames,
                            i
                        );
#endif
                    }

                    if (machines[machine].pvis)
                    {   midivolume = volume_4to16[guestvolume[i]].up8 - 128; // volume is 0..127
                    } else
                    {   switch (machine)
                        {
                        case ARCADIA:
                        case PIPBUG:
                        case INSTRUCTOR:
                        case CD2650:
                        case PHUNSY:
                        case SELBST:
                        case MIKIT:
                        case PONG:
                        case TYPERIGHT:
                            midivolume = volume_3to16[guestvolume[i]].up8 - 128; // volume is 0..127
                        adefault: // eg. BINBUG, TWIN
                            midivolume = 0;
                    }   }
                    MIDIBuffer[0] = 0x90 + i; // note on
                    if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                    {   if (i == TONE_1STLB1 || i == TONE_1STLB2)
                        {   MIDIBuffer[1] = lb_note[guestpitch[i]].lowmidi;
                        } else
                        {   // assert(i == TONE_2NDLB1 || i == TONE_2NDLB2);
                            MIDIBuffer[1] = lb_note[guestpitch[i]].highmidi;
                    }   }
                    else
                    {   MIDIBuffer[1] = (region == REGION_NTSC) ? (idealfreq_ntsc[guestpitch[i]].midi) : (idealfreq_pal[guestpitch[i]].midi);
                    }
                    MIDIBuffer[2] = midivolume;
                    DISCARD fwrite(MIDIBuffer, 3, 1, MIDITrackHandle[i]);
                    mtrk[i] += 3;
#ifdef DEBUGMIDI
                    zprintf
                    (   TEXTPEN_VERBOSE,
                        ", note: $9%X $%02X $%02X\n",
                        i,
                        (region == REGION_NTSC) ? (idealfreq_ntsc[guestpitch[i]].midi) : (idealfreq_pal[guestpitch[i]].midi),
                        midivolume
                    );
#endif

                    miditime[i] = frames;
                    midiplaying[i] = TRUE;
                } else // a rest
                {   if (midiplaying[i])
                    {   length = variablelength(frames - miditime[i], MIDIBuffer);
                        DISCARD fwrite(MIDIBuffer, length, 1, MIDITrackHandle[i]);
                        mtrk[i] += length;
#ifdef DEBUGMIDI
                        zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d, delay:", frames, i);
                        for (j = 0; j < 4; j++)
                        {   if (j < length)
                            {   zprintf(TEXTPEN_VERBOSE, " $%02X", MIDIBuffer[j]);
                            } else
                            {   zprintf(TEXTPEN_VERBOSE, "    ");
                        }   }
#endif
                        MIDIBuffer[0] = 0x80 + i; // note off
                        if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                        {   if (i == TONE_1STLB1 || i == TONE_1STLB2)
                            {   MIDIBuffer[1] = lb_note[oldguestpitch[i]].lowmidi;
                            } else
                            {   // assert(i == TONE_2NDLB1 || i == TONE_2NDLB2);
                                MIDIBuffer[1] = lb_note[oldguestpitch[i]].highmidi;
                        }   }
                        else
                        {   MIDIBuffer[1] = (region == REGION_NTSC) ? (idealfreq_ntsc[oldguestpitch[i]].midi) : (idealfreq_pal[oldguestpitch[i]].midi);
                        }
                        MIDIBuffer[2] = 0x40;
                        DISCARD fwrite(MIDIBuffer, 3, 1, MIDITrackHandle[i]);
                        mtrk[i] += 3;
#ifdef DEBUGMIDI
                        zprintf
                        (   TEXTPEN_VERBOSE,
                            ", rest: $8%X $%02X $40\n",
                            i,
                            (region == REGION_NTSC) ? (idealfreq_ntsc[oldguestpitch[i]].midi) : (idealfreq_pal[oldguestpitch[i]].midi)
                        );
#endif

                        miditime[i] = frames;
                        midiplaying[i] = FALSE;
    }   }   }   }   }

    if (SMUSHandle)
    {   for (i = 0; i < GUESTCHANNELS; i++)
        {   if
            (   memmapinfo[memmap].channelused[i]
             && (   smusplaying[i]    == 0
                 || oldguestpitch[i]  != guestpitch[i]
                 || oldguestvolume[i] != guestvolume[i]
            )   )
            {   if (smusplaying[i] != 0)
                {   // write duration of old note/rest
                    smusduration = (frames - smustime[i]) * 4;
                    SMUSBuffer[0] = ticks2smus();
                    if (smusduration && smusnote[i] != 0x80)
                    {   SMUSBuffer[0] |= 0x40; // tied note
                    }
                    DISCARD fwrite(SMUSBuffer, 1, 1, SMUSTrackHandle[i]);
                    strk[i]++;
#ifdef DEBUGSMUS
                    zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: duration       $%02X\n", frames, i, SMUSBuffer[0]);
#endif
                    while (smusduration)
                    {   SMUSBuffer[0] = smusnote[i];
                        SMUSBuffer[1] = ticks2smus(); // reduces smusduration
                        if (smusduration && smusnote[i] != 0x80)
                        {   SMUSBuffer[1] |= 0x40; // tied note
                        }
                        DISCARD fwrite(SMUSBuffer, 2, 1, SMUSTrackHandle[i]);
                        strk[i] += 2;
#ifdef DEBUGSMUS
                        zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: note pitch $%02X\n", frames, i, SMUSBuffer[0]);
                        zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: duration       $%02X\n", frames, i, SMUSBuffer[1]);
#endif
                }   }

                if (guestpitch[i] && guestvolume[i])
                {   oldsmusvolume = smusvolume[i];
                    if (machines[machine].pvis)
                    {   smusvolume[i] = volume_4to16[guestvolume[i]].up8 - 128; // volume is 0..127
                    } else
                    {   switch (machine)
                        {
                        case ARCADIA:
                        case INSTRUCTOR:
                        case PIPBUG:
                        case CD2650:
                        case PHUNSY:
                        case SELBST:
                        case MIKIT:
                        case PONG:
                        case TYPERIGHT:
                            smusvolume[i] = volume_3to16[guestvolume[i]].up8 - 128; // volume is 0..127
                        adefault: // eg. BINBUG, TWIN
                            smusvolume[i] = 0;
                    }   }
                    if (smusvolume[i] != oldsmusvolume)
                    {   SMUSBuffer[0] = 0x84; // volume change event
                        SMUSBuffer[1] = smusvolume[i];
#ifdef DEBUGSMUS
                        zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: volume     $%02X\n", frames, i, SMUSBuffer[1]);
#endif
                        DISCARD fwrite(SMUSBuffer, 2, 1, SMUSTrackHandle[i]);
                        strk[i] += 2;
                    }
                    // write pitch of new note
                    if (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
                    {   if (i == TONE_1STLB1 || i == TONE_1STLB2)
                        {   SMUSBuffer[0] = lb_note[guestpitch[i]].lowmidi;
                        } else
                        {   // assert(i == TONE_2NDLB1 || i == TONE_2NDLB2);
                            SMUSBuffer[0] = lb_note[guestpitch[i]].highmidi;
                    }   }
                    else
                    {   SMUSBuffer[0] = (region == REGION_NTSC) ? (idealfreq_ntsc[guestpitch[i]].midi) : (idealfreq_pal[guestpitch[i]].midi);
                    }
#ifdef DEBUGSMUS
                    zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: note pitch $%02X\n", frames, i, SMUSBuffer[0]);
#endif
                    smusplaying[i] = 2;
                } else
                {   // write "pitch" of new rest
                    SMUSBuffer[0] = 0x80;
#ifdef DEBUGSMUS
                    zprintf(TEXTPEN_VERBOSE, "Frame %d, channel #%2d: rest       $80\n", frames, i);
#endif
                    if (smusplaying[i] == 0)
                    {   smusplaying[i] = 1;
                }   }
                DISCARD fwrite(SMUSBuffer, 1, 1, SMUSTrackHandle[i]);
                strk[i]++;

                smusnote[i] = SMUSBuffer[0];
                smustime[i] = frames;
    }   }   }

    for (i = 0; i < GUESTCHANNELS; i++)
    {   oldguestvolume[i] = guestvolume[i];
        oldguestpitch[i]  = guestpitch[i];
}   }

EXPORT UBYTE get_guest_key(void)
{   int   i;
    FLAG  papertapeenabled;
    UBYTE inchar;

    /* assert
    (   machine == PIPBUG
     || machine == BINBUG
     || machine == TWIN
     || machine == CD2650
     || machine == PHUNSY
     || machine == SELBST
    ); */

    if (machine == CD2650 && queuekeystrokes && cycles_2650 < cd2650_downtill)
    {   return NC;
    } 

    switch (machine)
    {
    case PIPBUG:
    case BINBUG:
        papertapeenabled = ((ioport[PORTC].contents & 0x80) && paperreaderenabled) ? TRUE : FALSE;
    acase TWIN:
        papertapeenabled = ((ioport[ 0xE9].contents & 0x01) && paperreaderenabled) ? TRUE : FALSE;
    adefault: // eg. CD2650, PHUNSY, SELBST
        papertapeenabled = FALSE;
    }

    if (recmode == RECMODE_PLAY)
    {   inchar = (TEXT) IOBuffer[offset++];
    } elif (papertapeenabled && papertapemode[0] == TAPEMODE_PLAY)
    {   papertapebyte[0] = inchar = PapertapeBuffer[0][papertapewhere[0]];
        papertapewhere[0]++;
        if (papertapewhere[0] == papertapelength[0])
        {   papertape_stop(0); // this calls update_papertape()
        } else
        {   update_papertape(0, FALSE, FALSE);
        }
        if (machine == TWIN)
        {   ioport[0xE9].contents &= 0xFE;
    }   }
    elif (queuekeystrokes)
    {   if (queuepos)
        {   inchar = (UBYTE) thequeue[0];
            // if ((whichgame != CHESS3POS1 && whichgame != CHESS3POS2) || iar != 0x27BD)
            {   queuepos--;
                if (queuepos)
                {   for (i = 0; i < queuepos; i++)
                    {   thequeue[i] = thequeue[i + 1];
        }   }   }   }
        else
        {   inchar = NC;
    }   }
    else
    {   inchar = guestkey;
    }

    if
    (   (    machine == TWIN
         || (machine == PIPBUG && pipbug_biosver == PIPBUG_PIPBUG2BIOS)
    )   )
    {   if (inchar == BS)
        {   inchar = DEL;
        }
        if
        (   inchar == DEL
         && erasedel
         && (   (machine == PIPBUG && pipbug_biosver == PIPBUG_PIPBUG2BIOS          )
             || (machine == TWIN   && memory[0x3FFE] == '1' && memory[0x3FFF] == '6') // UDOS 1.6
             || (machine == TWIN   && memory[0x3FFE] == '2' && memory[0x3FFF] == '0') // SDOS 2.0
             || (machine == TWIN   && memory[0x3FFE] == '4' && memory[0x3FFF] == '0') // SDOS 4.0
        )   )
        {   thecout(DEL);
            ignore_cout = TRUE;
    }   }

    if ((whichgame == PIPBUG_MASTERMIND1POS || whichgame == PIPBUG_MASTERMIND2POS) && inchar == CR)
    {   inchar = 0x0C; // Form Feed
    } elif (machine == TWIN && inchar == ESC)
    {   inchar = NC;
        twin_escaped = TRUE;
    }
        
    if (inchar != NC && (whichgame == MINIDISASM1POS || whichgame == MINIDISASM2POS))
    {   // assert(machine == PIPBUG);
        thecout(inchar);
    }

    if ((trace || logbios) && (machine != CD2650 || inchar != NC)) // CD2650 gets trapped in endless loop without even changing IAR
    {   zprintf
        (   TEXTPEN_TRACE,
            LLL(
                MSG_ENGINE_CHIN,
                "Returning from %s with input of %s.\n\n"
            ),
            (machine == CD2650) ? "KBIN" : "CHIN", // CD2650 note: they may not actually be using KBIN.
            asciiname_long[inchar]
        );
    }
    if (recmode == RECMODE_RECORD)
    {   OutputBuffer[0] = inchar;
        DISCARD fwrite(OutputBuffer, 1, 1, MacroHandle);
    }

    return inchar;
}

EXPORT void updatehiscores(int resolved)
{   int bestscore  = 0,
        i, j,
        multiplier = 0,  // initialized to avoid spurious SAS/C compiler warnings
        newscore;

    // assert(resolved != -1);

    if (machine == PONG)
    {   switch (pong_variant)
        {
        case  VARIANT_8550_PRACTICE:   bestscore = score[1];
        acase VARIANT_8550_RIFLE1:     bestscore = score[0];
        acase VARIANT_8550_RIFLE2:     bestscore = score[0];
        acase VARIANT_8600_PRACTICE:   bestscore = score[1];
        acase VARIANT_8600_BBPRACTICE: bestscore = score[0];
        acase VARIANT_8600_TARGET1:    bestscore = score[1];
    }   }
    else
    {   for (i = 0; i < 4; i++)
        {   if (hiscore[resolved].hipos[i] == 0)
            {   break;
            } // implied else

            // assert(whichgame != -1);
            if (resolved == known[BASEBALLPOS].hiscore)
            {   // assert(machine == ARCADIA);

                if
                (   (memory[hiscore[resolved].hipos[i] + 1] & 0x3F) >= 0x10 // '0'
                 && (memory[hiscore[resolved].hipos[i] + 1] & 0x3F) <= 0x19 // '9'
                )
                {   newscore = (((memory[hiscore[resolved].hipos[i]    ] & 0x3F) - 0x10) * 10)
                             +  ((memory[hiscore[resolved].hipos[i] + 1] & 0x3F) - 0x10);
                } else
                {   newscore =   (memory[hiscore[resolved].hipos[i]    ] & 0x3F) - 0x10;
            }   }
            else
            {   newscore = 0;

                switch (hiscore[resolved].length)
                {
                case  1: multiplier =      1;
                acase 2: multiplier =     10;
                acase 3: multiplier =    100;
                acase 4: multiplier =   1000;
                acase 5: multiplier =  10000;
                acase 6: multiplier = 100000;
                }

                switch (machine)
                {
                case ARCADIA:
                    for (j = 0; j < hiscore[resolved].length; j++)
                    {   if
                        (   (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x3F) >= 0x10 // '0'
                         && (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x3F) <= 0x19 // '9'
                        )
                        {   newscore += ((memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x3F) - 0x10) * multiplier;
                        }
                        multiplier /= 10;
                    }
                acase MALZAK:
                    for (j = 0; j < hiscore[resolved].length; j++)
                    {   if
                        (   (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) >= 0x30 // '0'
                         && (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) <= 0x39 // '9'
                        )
                        {   newscore += ((memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) - 0x30) * multiplier;
                        }
                        multiplier /= 10;
                    }
                acase ZACCARIA:
                    if (memmap == MEMMAP_GALAXIA)
                    {   for (j = 0; j < hiscore[resolved].length; j++)
                        {   if
                            (   (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x7F) >= 0x60 // '0'
                             && (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x7F) <= 0x69 // '9'
                            )
                            {   newscore += ((memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)] & 0x7F) - 0x60) * multiplier;
                            }
                            multiplier /= 10;
                    }   }
                    else
                    {   // assert(memmap == MEMMAP_ASTROWARS || memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN);
                        for (j = 0; j < hiscore[resolved].length; j++)
                        {   if
                            (   (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) >= 0xB0 // '0'
                             && (memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) <= 0xB9 // '9'
                            )
                            {   newscore += ((memory[hiscore[resolved].hipos[i] + (j * hiscore[resolved].nextdigit)]) - 0xB0) * multiplier;
                            }
                            multiplier /= 10;
            }   }   }   }

            if (newscore > bestscore)
            {   bestscore = newscore;
    }   }   }

    if (bestscore > (int) hiscore[resolved].score)
    {   hiscore[resolved].score = (ULONG) bestscore;
        datestamp(resolved);
        strcpy(hiscore[resolved].username, username);
}   }

EXPORT void hiscore_register(int slot, int score)
{   if
    (   speedup >= SPEED_4QUARTERS
     && recmode != RECMODE_PLAY
     && score > (int) hiscore[slot].score
    )
    {   hiscore[slot].score = (ULONG) score;
        datestamp(slot);
}   }

EXPORT void loadhiscores(void)
{   TRANSIENT ULONG thesize;
    TRANSIENT FILE* TheLocalHandle /* = NULL */ ; // LocalHandle is a variable of winbase.h
    TRANSIENT int   i;
    PERSIST   TEXT  tempstring[80 + 1];

    thesize = getsize(FN_HISCORES);
    if (thesize == (ULONG) HISCORESLENGTH)
    {   if ((TheLocalHandle = fopen(FN_HISCORES, "rb")))
        {   if (fread(HiScoresBuffer, (size_t) thesize, 1, TheLocalHandle) == 1)
            {   if   (HiScoresBuffer[0] == 16) // 16 means V36.31 beta+
                {   for (i = 0; i <= 86; i++)
                    {   readhiscore(i, i);
                }   }
                elif (HiScoresBuffer[0] == 15) // 15 means V35.5-36.3
                {   for (i = 0; i <= 25; i++)
                    {   readhiscore(i, i);
                    }
                    for (i = 26; i <= 85; i++)
                    {   readhiscore(i, i + 1);
                }   }
                else
                {   sprintf((char*) tempstring, LLL(MSG_UNSUPPORTEDVER2, "Unsupported %s version (obsolete/future version)!"), "HGH");
                    say((STRPTR) tempstring);
            }   }

            DISCARD fclose(TheLocalHandle);
            // TheLocalHandle = NULL;
}   }   }

MODULE void readhiscore(int src, int dest)
{   int i;

    hiscore[dest].score          = (ULONG)
                                 ( (   65536 * HiScoresBuffer[1 + (src * HSENTRYSIZE) +  0])
                                 + (     256 * HiScoresBuffer[1 + (src * HSENTRYSIZE) +  1])
                                 +             HiScoresBuffer[1 + (src * HSENTRYSIZE) +  2]);
    for (i = 0; i < 15; i++)
    {   hiscore[dest].thedatetime[i] = (TEXT)  HiScoresBuffer[1 + (src * HSENTRYSIZE) +  3 + i] ; // 3..17
    }
    hiscore[dest].played         = (ULONG)
                                 ( (   65536 * HiScoresBuffer[1 + (src * HSENTRYSIZE) + 18])
                                 + (     256 * HiScoresBuffer[1 + (src * HSENTRYSIZE) + 19])
                                 +             HiScoresBuffer[1 + (src * HSENTRYSIZE) + 20]);
    hiscore[dest].playedmicro    = (ULONG)
                                 ( (   65536 * HiScoresBuffer[1 + (src * HSENTRYSIZE) + 21])
                                 + (     256 * HiScoresBuffer[1 + (src * HSENTRYSIZE) + 22])
                                 +             HiScoresBuffer[1 + (src * HSENTRYSIZE) + 23]);

    for (i = 0; i < MAX_USERNAMELEN; i++)
    {   hiscore[dest].username[i]    = (TEXT)  HiScoresBuffer[1 + (src * HSENTRYSIZE) + 24 + i] ; // 24..53
    }
    hiscore[dest].username[MAX_USERNAMELEN] = EOS;
}

EXPORT void savehiscores(void)
{   FILE* TheLocalHandle /* = NULL */ ; // LocalHandle is a variable of winbase.h
    int   i, j;

    if ((TheLocalHandle = fopen(FN_HISCORES, "wb")))
    {   HiScoresBuffer[0] = 16; // 16 means V36.31 beta+
        for (i = 0; i < HISCORES; i++)
        {   HiScoresBuffer[     0 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].score / 65536);
            HiScoresBuffer[     1 +     (i * HSENTRYSIZE) + 1] = (UBYTE) ((hiscore[i].score % 65536) / 256);
            HiScoresBuffer[     2 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].score %   256);
            for (j = 0; j < 15; j++)
            {   HiScoresBuffer[ 3 + j + (i * HSENTRYSIZE) + 1] = (UBYTE)   hiscore[i].thedatetime[j]; // 3..17
            }
            HiScoresBuffer[    18 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].played / 65536);
            HiScoresBuffer[    19 +     (i * HSENTRYSIZE) + 1] = (UBYTE) ((hiscore[i].played % 65536) / 256);
            HiScoresBuffer[    20 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].played %   256);
            HiScoresBuffer[    21 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].playedmicro / 65536);
            HiScoresBuffer[    22 +     (i * HSENTRYSIZE) + 1] = (UBYTE) ((hiscore[i].playedmicro % 65536) / 256);
            HiScoresBuffer[    23 +     (i * HSENTRYSIZE) + 1] = (UBYTE)  (hiscore[i].playedmicro %   256);
            for (j = 0; j < MAX_USERNAMELEN; j++)
            {   HiScoresBuffer[24 +     (i * HSENTRYSIZE) + 1 + j] = (UBYTE) hiscore[i].username[j];
        }   }

        DISCARD fwrite(HiScoresBuffer, (size_t) HISCORESLENGTH, 1, TheLocalHandle);
        DISCARD fclose(TheLocalHandle);
        // TheLocalHandle = NULL;
}   }

EXPORT void engine_quit(void)
{   // engine_save() requires the window to be open (on Amiga at least)

    if
    (   !upgrade
     && autosave
     && !crippled
#ifdef _WIN64
     && (!fujinet || machine != ARCADIA)
#endif
    )
    {   changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "AUTOSAVE.COS");
        engine_save(KIND_COS, FALSE);
    }
    if (!upgrade)
    {   malzak_savenvram();
    }

    logfile_close();
}

EXPORT void emulate(void)
{
#ifdef BENCHMARK_CPU
    slice_2650 += (int) machines[machine].cpf;
    cpu_2650_tapable();
    frames++;
#else
    switch (machine)
    {
    case  ARCADIA:                 uvi();
    acase INTERTON: case ELEKTOR:  newpvi();
    acase MALZAK:   case ZACCARIA: oldpvi();
    acase PIPBUG:                  pipbug_emulate();
    acase BINBUG:                  binbug_emulate();
    acase INSTRUCTOR:              si50_emulate();
    acase TWIN:                    twin_emulate();
    acase CD2650:                  cd2650_emulate();
    acase PHUNSY:                  phunsy_emulate();
    acase PONG:                    pong_simulate();
    acase SELBST:                  selbst_emulate();
    acase MIKIT:                   mikit_emulate();
    acase TYPERIGHT:               tr_simulate();
    }
#endif
}

EXPORT UBYTE readport(int port)
{   FLAG  handled;
    UBYTE t = 0; // initialized to avoid spurious SAS/C optimizer warnings

    if (emuid)
    {   handled = TRUE;
        switch (port)
        {
        case  111: // $6F
            t = 0x55;
        acase 112: // $70
#ifdef WIN32
            t = 1;
#endif
#ifdef AMIGA
    #ifdef __amigaos4__
            t = 3; // OS4.x
    #else
        #ifdef __morphos__
            t = 4; // MOS
        #else
            t = 2; // OS3.x
        #endif
    #endif
#endif
        acase 113: // $71
            t = MAJORVERSION;
        acase 114: // $72
            t = MINORVERSION;
        acase 115: // $73
            t = (UBYTE) ((cycles_2650 / 3) % 256);
        adefault:
            handled = FALSE;
        }
        if (handled)
        {   logport(port, t, FALSE);
            return t;
    }   }

    switch (machine)
    {
    case  PIPBUG:     return   pipbug_readport(port);
    acase BINBUG:     return   binbug_readport(port);
    acase INSTRUCTOR: return     si50_readport(port);
    acase TWIN:       return     twin_readport(port);
    acase CD2650:     return   cd2650_readport(port);
    acase ZACCARIA:   return zaccaria_readport(port);
    acase MALZAK:     return   malzak_readport(port);
    acase PHUNSY:     return   phunsy_readport(port);
    acase SELBST:     return   selbst_readport(port);
    acase MIKIT:      return    mikit_readport(port);
    adefault: // eg. ARCADIA, INTERTON, ELEKTOR
        logport(port, 0, FALSE);
        return 0; // arbitrary
}   }

EXPORT void writeport(int port, UBYTE data)
{   switch (machine)
    {
    case  PIPBUG:       pipbug_writeport(port, data);
    acase BINBUG:       binbug_writeport(port, data);
    acase INSTRUCTOR:     si50_writeport(port, data);
    acase TWIN:           twin_writeport(port, data);
    acase CD2650:       cd2650_writeport(port, data);
    acase MALZAK:       malzak_writeport(port, data);
    acase ZACCARIA:   zaccaria_writeport(port, data);
    acase PHUNSY:       phunsy_writeport(port, data);
    acase SELBST:       selbst_writeport(port, data);
    acase MIKIT:         mikit_writeport(port, data);
    adefault: // eg. ARCADIA, INTERTON, ELEKTOR
        logport(port, data, TRUE);
}   }

EXPORT int guest_to_host_joy(int guestjoy)
{   // Ascertains "which host joystick is assigned to this guest joystick?"

    if     (hostcontroller[guestjoy] == CONTROLLER_1STDJOY || hostcontroller[guestjoy] == CONTROLLER_1STAPAD)
    {   return 0;
    } elif (hostcontroller[guestjoy] == CONTROLLER_2NDDJOY || hostcontroller[guestjoy] == CONTROLLER_2NDAPAD)
    {   return 1;
    } else
    {   return 2; // error!
}   }

EXPORT UBYTE loadbyte(void)
{   // assert(recmode == RECMODE_PLAY);
    return IOBuffer[offset++];
}
EXPORT void savebyte(UBYTE value)
{   // assert(recmode == RECMODE_RECORD);

    OutputBuffer[0] = value;
    DISCARD fwrite(OutputBuffer, 1, 1, MacroHandle); // should really check return code
}

EXPORT void update_speed(void)
{   // 1 / frequency = 2 * (PITCH+1) * horizontal line period
    // or, frequency = (2 * horizontal line period / 1,000,000) / (PITCH+1)
    // or, frequency = (horizontal line period / 500,000) / (PITCH+1)
    if (region == REGION_NTSC)
    {   if (exactspeed)
        {   dividend = 7874.0; // 63.5     / 500,000 = 7874.0
        } else
        {   dividend = 7884.5; // 63.41588 / 500,000 = 7884.460485
    }   }
    else
    {   dividend = 7812.5; // 64       / 500,000 = 7812.5
    }

    if (!MainWindowPtr)
    {   return;
    }

    if (subwin[SUBWINDOW_SPEED].hwnd)
    {   sl_set(SUBWINDOW_SPEED, IDC_ADJUSTSPEED, speedup);
#ifdef WIN32
        sprintf(gtempstring, "%d", speedupnum[speedup]);
        st_set(SUBWINDOW_SPEED, IDC_EMUSPEED_NUM);
#endif
#ifdef AMIGA
        SetGadgetAttrs(gadgets[GID_SD_IN1], subwin[SUBWINDOW_SPEED].hwnd, NULL, INTEGER_Number, (ULONG) speedupnum[speedup], TAG_DONE); // this autorefreshes
#endif
    }

    if (showstatusbars[wsm])
    {   switch (viewspeedas)
        {
        case  VIEWAS_FPS:      strcpy((char*) StatusText[1], LLL(MSG_FPS_GAD, "FPS:"  ));
        acase VIEWAS_KHZ:      strcpy((char*) StatusText[1], LLL(MSG_KHZ_GAD, "kHz:"  ));
        acase VIEWAS_PERCENTS: strcpy((char*) StatusText[1], LLL(MSG_SPD_GAD, "Speed:"));
        }

#ifdef WIN32
        // assert(hStatusBar);
        SendMessage(hStatusBar, SB_SETTEXT, 2 | SBT_NOBORDERS, (LPARAM) StatusText[1]);
#endif
#ifdef AMIGA
        SetGadgetAttrs(gadgets[GID_MA_BU2], MainWindowPtr, NULL, GA_Text, StatusText[1], TAG_DONE); // this autorefreshes
#endif

        update_fps();
    }

    reset_fps();
}

EXPORT int getmonitoraddr(int whichgad)
{   int whichaddr;

    whichaddr = monitor[whichgad].addr;
    if
    (   (whichgad >= PVI1ST_FIRSTMONGAD && whichgad <= PVI1ST_LASTMONGAD)
     || (whichgad >= PVI2ND_FIRSTMONGAD && whichgad <= PVI2ND_LASTMONGAD)
     || (whichgad >= PVI3RD_FIRSTMONGAD && whichgad <= PVI3RD_LASTMONGAD)
    )
    {   whichaddr += pvibase;
    }

    return whichaddr;
}

EXPORT void update_capslock(void)
{   if (machine == TYPERIGHT)
    {   tr_update_capslock();
    }

    if (!MainWindowPtr || !showstatusbars[wsm])
    {   return;
    }

    if (capslock)
    {   strcpy((char*) StatusText[3], (STRPTR) LLL(MSG_CAPSLOCK, "CAPS"));
    } else
    {
#ifdef LOWERCAPS
        strcpy((char*) StatusText[3], (STRPTR) LLL(MSG_CAPSLOCK, "CAPS"));
        DISCARD strlwr((char*) StatusText[3]);
#else
        StatusText[3][0] = EOS;
#endif
    }

#ifdef AMIGA
    SetGadgetAttrs(gadgets[GID_MA_ST3], MainWindowPtr, NULL, STRINGA_TextVal, StatusText[3], TAG_DONE); // this autorefreshes
#endif
#ifdef WIN32
    // assert(hStatusBar);
    SendMessage(hStatusBar, SB_SETTEXT, 8, (LPARAM) StatusText[3]);
#endif
}

EXPORT void setmonused(void)
{   int i;

    // Only the XVI monitor uses this.

    for (i = XVI_FIRSTMONGAD; i <= XVI_LASTMONGAD; i++)
    {   monitor[i].used = FALSE;
    }

    if (machines[machine].pvis >= 1)
    {   for (i = PVI1ST_FIRSTMONGAD; i <= PVI1ST_LASTMONGAD; i++)
        {   monitor[i].used = TRUE;
        }
        if (machines[machine].pvis >= 2)
        {   for (i = PVI2ND_FIRSTMONGAD; i <= PVI2ND_LASTMONGAD; i++)
            {   monitor[i].used = TRUE;
            }
            if (machines[machine].pvis >= 3)
            {   for (i = PVI3RD_FIRSTMONGAD; i <= PVI3RD_LASTMONGAD; i++)
                {   monitor[i].used = TRUE;
    }   }   }   }

    switch (machine)
    {
    case ARCADIA:
        for (i = ARCADIA_FIRSTMONGAD; i <= ARCADIA_LASTMONGAD; i++)
        {   monitor[i].used = TRUE;
        }
    acase INTERTON:
        for (i = INTERTON_FIRSTMONGAD; i <= INTERTON_LASTMONGAD; i++)
        {   monitor[i].used = TRUE;
        }
    acase ELEKTOR:
        for (i = ELEKTOR_FIRSTMONGAD; i <= ELEKTOR_LASTMONGAD; i++)
        {   monitor[i].used = TRUE;
}   }   }

EXPORT void monchange(int which)
{   int  address;
    TEXT tempstring[40 + 1]; // shorten

    address = getmonitoraddr(which);
    sprintf((char*) tempstring, "$%X", address);
    debug_edit((STRPTR) tempstring, TRUE, FALSE);
}

EXPORT void ghostmonitor(void)
{   if (machine != TYPERIGHT)
    {   ghostmonitorbutton(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_UF1].gadget, supercpu ? FALSE : TRUE);
        ghostmonitorbutton(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_UF2].gadget, supercpu ? FALSE : TRUE);
}   }

EXPORT void close_subwindows(FLAG all)
{   int i;

    for (i = 0; i < SUBWINDOWS; i++)
    {   if (subwin[i].hwnd && (all || i != SUBWINDOW_OUTPUT))
        {   close_subwindow(i);
            subwin[i].need = TRUE;
}   }   }

EXPORT void reopen_subwindows(void)
{   int i;

    if (!MainWindowPtr)
    {   return;
    }

/* #ifdef WIN32
    if (subwin[SUBWINDOW_OUTPUT      ].need) open_output(FALSE); // since it will be always empty there is no point reopening it
#endif */

    if (subwin[SUBWINDOW_CONTROLS    ].need) view_controls();
    if (subwin[SUBWINDOW_DIPS        ].need) edit_dips();
    if (subwin[SUBWINDOW_FLOPPYDRIVE ].need) open_floppydrive(FALSE); // or TRUE if there were substantial differences between DOSes
    if (subwin[SUBWINDOW_GAMEINFO    ].need) help_gameinfo();
    if (subwin[SUBWINDOW_MEMORY      ].need) edit_memory();
    if (subwin[SUBWINDOW_MONITOR_CPU ].need) view_monitor(SUBWINDOW_MONITOR_CPU);
    if (subwin[SUBWINDOW_OPCODES     ].need) help_opcodes();
    if (subwin[SUBWINDOW_PALETTE     ].need) edit_palette();
    if (subwin[SUBWINDOW_PRINTER     ].need) tools_printer();
    if (subwin[SUBWINDOW_SPRITES     ].need) open_spriteeditor();
    if (subwin[SUBWINDOW_SPEED       ].need) open_speed();
    if (subwin[SUBWINDOW_TAPEDECK    ].need) open_tapedeck();
    if (subwin[SUBWINDOW_HOSTKYBD    ].need) help_hostkybd();
    if (subwin[SUBWINDOW_HOSTPADS    ].need) help_hostpads();
    if (subwin[SUBWINDOW_MONITOR_PSGS].need) view_monitor(SUBWINDOW_MONITOR_PSGS);
    if (subwin[SUBWINDOW_MONITOR_XVI ].need) view_monitor(SUBWINDOW_MONITOR_XVI);
    if (subwin[SUBWINDOW_MUSIC       ].need) tools_music();
    if (subwin[SUBWINDOW_PAPERTAPE   ].need) open_papertape();
    if (subwin[SUBWINDOW_INDUSTRIAL  ].need) open_industrial();

    for (i = 0; i < SUBWINDOWS; i++)
    {   subwin[i].need = FALSE;
    }

#ifdef AMIGA
    ActivateWindow(MainWindowPtr);
#endif
#ifdef WIN32
    SetActiveWindow(MainWindowPtr);
#endif
}

EXPORT void reopen_subwindow(int which)
{   if (subwin[which].hwnd)
    {   close_subwindow(which);
        subwin[which].need = TRUE;
        reopen_subwindows();
}   }

EXPORT void settitle_engine(void)
{   strcpy(titlebartext, hostmachines[machine].titlebartext);
    if (game && file_game[0])
    {   strcat(titlebartext, ": ");
        strcat(titlebartext, file_game);
    }

    if (connected == NET_SERVER)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_SERVER,    "server"));
        strcat((char*) titlebartext, ")");
    } elif (connected == NET_CLIENT)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_CLIENT,    "client"));
        strcat((char*) titlebartext, ")");
    } elif (connected == NET_LISTENING)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_LISTENING, "listening"));
        strcat((char*) titlebartext, ")");
    }

    if (recmode == RECMODE_RECORD)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_RECORDING, "recording"));
        strcat((char*) titlebartext, ")");
    } elif (recmode == RECMODE_PLAY)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_PLAYBACK , "playback"));
        strcat((char*) titlebartext, ")");
    }

    if (editscreen)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_EDITINGSCREEN, "editing screen"));
        strcat((char*) titlebartext, ")");
    }

    if (paused)
    {   strcat((char*) titlebartext, " (");
        if (crippled)
        {   strcat((char*) titlebartext, LLL(MSG_PAUSEDDURINGFRAME, "paused during frame"));
        } else
        {   strcat((char*) titlebartext, LLL(MSG_PAUSED           , "paused"             ));
        }
        strcat((char*) titlebartext, ")");
    } elif (turbo)
    {   strcat((char*) titlebartext, " (");
        strcat((char*) titlebartext, LLL(MSG_TURBO    , "turbo"   ));
        strcat((char*) titlebartext, ")");
    }

    if (modal)
    {   strcat((char*) titlebartext, " ");
        strcat((char*) titlebartext, LLL(MSG_CLOSE_SUBWINDOW, "(close subwindow)"));
}   }

EXPORT void settapespeed(void)
{   switch (machine)
    {
    case  ELEKTOR:    tapespeed =                          870350  / (double) tape_hz;
    acase PIPBUG:     tapespeed = (fastpipbug ? 2000000 : 1000000) / (double) tape_hz;
    acase BINBUG:     tapespeed = (fastbinbug ? 2000000 : 1000000) / (double) tape_hz;
    acase INSTRUCTOR: tapespeed =                          895000  / (double) tape_hz;
    acase CD2650:     tapespeed = (fastcd2650 ? 1774080 : 1182720) / (double) tape_hz;
    acase SELBST:     tapespeed =                         1000000  / (double) tape_hz; // this assumes fastselbst
    acase PHUNSY:     tapespeed =                         1000000  / (double) tape_hz;
}   }

EXPORT int scan_to_scan(int code)
{
#ifdef WIN32
    if (ISQWERTY)
    {   switch (language)
        {
        case  LANGUAGE_GER: // QWERTZ
            if   (code == SCAN_Z) code = SCAN_Y;
            elif (code == SCAN_Y) code = SCAN_Z;
        acase LANGUAGE_FRA: // AZERTY
            if   (code == SCAN_Q) code = SCAN_A;
            elif (code == SCAN_W) code = SCAN_Z;
            elif (code == SCAN_A) code = SCAN_Q;
            elif (code == SCAN_Z) code = SCAN_W;
     /* acase LANGUAGE_ITA: // QZERTY
            if   (code == SCAN_Z) code = SCAN_W;
            elif (code == SCAN_W) code = SCAN_Z; */
    }   }
#endif

    return code;
}

#ifndef __SASC
    EXPORT int stcd_l(const char* in, SLONG* lvalue)
    {   return sscanf(in, "%ld", lvalue);
    }
    EXPORT int stch_l(const char* in, SLONG* lvalue)
    {   char *endptr;

        *lvalue = strtoul(in, &endptr, 16);
        return (int) (endptr - in);
    }
    EXPORT int stcl_d(char* out, long lvalue)
    {   return sprintf(out, "%ld", lvalue);
    }
    EXPORT int stcl_h(char* out, unsigned long lvalue)
    {   return sprintf(out, "%lX", lvalue);
    }
    EXPORT int stcul_d(char* out, unsigned long val)
    {   // Convert (32-bit) unsigned integer to ASCII decimal string.
        return sprintf(out, "%lu", val);
    }
    EXPORT char* stptok(const char* s, char* tok, int toklen, char* brk)
    {   char *lim,
             *b;

        if (!*s)
        {   return NULL;
        }

        lim = tok + toklen - 1;
        while (*s && tok < lim)
        {   for (b = brk; *b; b++)
            {   if (*s == *b)
                {   *tok = 0;
                    return (char*) s;
            }   }
            *tok++ = *s++;
        }
        *tok = 0;
        return (char*) s;
    }
#endif

EXPORT UWORD specialshift(UWORD code)
{   if (!lowercase && shift() && !ctrl())
    {   switch (code)
        {
        case 'K': return '[';
        case 'L': return '\\';
        case 'M': return ']';
        case 'N': return '^';
        case 'O': return '_';
        case 'P': return '`';
    }   }

    return code;
}
