// INCLUDES---------------------------------------------------------------

#include <stdio.h>
#include <string.h>

#ifdef WIN32
    #include "ibm.h"
    #define EXEC_TYPES_H
    #include "resource.h"
    #include <commctrl.h> // for TOOLINFO
#endif
#ifdef AMIGA
    #include "amiga.h"
    #ifndef __MORPHOS__
         #include <gadgets/clock.h>
    #endif
    #include <proto/intuition.h>
#endif
#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT TEXT Clock2650Str[COMMASTRLEN],
            decpoint        = '.',
            FrameStr[COMMASTRLEN],
            interpretstr[1024 + 1],
            TimeStr[11 + 1] = "hh:mm:ss.uu",
            XStr[4 + 1]     = "", // CD2650 needs numbers >= 1000 at times
            YStr[3 + 1]     = "";
#ifdef AMIGA
EXPORT int  master_x, master_y,
            slave_x, slave_y;
#endif

/* Codes are:
A = Arcadia
I = Interton
E = Elektor
W = Astro Wars
G = Galaxia/Laser Battle/Lazarian
M = Malzak */
EXPORT struct MonitorStruct monitor[MONITORGADS] = {
{ A_CONSOLE,                  }, //   0 A----- ARCADIA_FIRSTMONGAD
{ A_GFXMODE,                  }, //     A-----
{ A_BGCOLLIDE,                }, //     A-----
{ A_P1PADDLE,                 }, //     A-----
{ A_P2PADDLE,                 }, //     A-----
{ A_PITCH,                    }, //   5 A-----
{ A_BGCOLOUR,                 }, //     A-----
{ A_SPRITECOLLIDE,            }, //     A-----
{ A_P1LEFTKEYS,               }, //     A-----
{ A_P2LEFTKEYS,               }, //     A-----
{ A_VOLUME,                   }, //  10 A-----
{ A_VSCROLL,                  }, //     A-----
{ A_SPRITES01CTRL,            }, //     A-----
{ A_P1MIDDLEKEYS,             }, //     A-----
{ A_P2MIDDLEKEYS,             }, //     A-----
{ A_CHARLINE,                 }, //     A-----
{ A_SPRITES23CTRL,            }, //     A-----
{ A_P1RIGHTKEYS,              }, //     A-----
{ A_P2RIGHTKEYS,              }, //     A-----
{ A_P1PALLADIUM,              }, //     A-----
{ A_P2PALLADIUM,              }, //  20 A-----
{ 0x18D0,                     }, //  21 A-----
{ 0x18D1,                     }, //     A-----
{ 0x18D2,                     }, //     A-----
{ 0x18D3,                     }, //     A-----
{ 0x18D4,                     }, //     A-----
{ 0x18D5,                     }, //     A-----
{ 0x18D6,                     }, //     A-----
{ 0x18D7,                     }, //     A-----
{ 0x18D8,                     }, //     A-----
{ 0x18D9,                     }, //  30 A-----
{ 0x18DA,                     }, //     A-----
{ 0x18DB,                     }, //     A-----
{ 0x18DC,                     }, //     A-----
{ 0x18DD,                     }, //     A-----
{ 0x18DE,                     }, //     A-----
{ 0x18DF,                     }, //     A-----
{ 0x18E0,                     }, //     A-----
{ 0x18E1,                     }, //     A-----
{ 0x18E2,                     }, //     A-----
{ 0x18E3,                     }, //  40 A-----
{ 0x18E4,                     }, //     A-----
{ 0x18E5,                     }, //     A-----
{ 0x18E6,                     }, //     A-----
{ 0x18E7,                     }, //     A-----
{ 0x18E8,                     }, //     A-----
{ 0x18E9,                     }, //     A-----
{ 0x18EA,                     }, //     A-----
{ 0x18EB,                     }, //     A-----
{ 0x18EC,                     }, //     A-----
{ 0x18ED,                     }, //  50 A-----
{ 0x18EE,                     }, //     A-----
{ 0x18EF,                     }, //     A-----
{ 0x18F8,                     }, //     A-----
{ 0x18F9,                     }, //     A-----
{ 0x18FA,                     }, //     A-----
{ 0x18FB,                     }, //     A-----
{ 0x1AD0,                     }, //     A-----
{ 0x1AD1,                     }, //     A-----
{ 0x1AD2,                     }, //     A-----
{ 0x1AD3,                     }, //  60 A-----
{ 0x1AD4,                     }, //     A-----
{ 0x1AD5,                     }, //     A-----
{ 0x1AD6,                     }, //     A-----
{ 0x1AD7,                     }, //     A-----
{ 0x1AD8,                     }, //     A-----
{ 0x1AD9,                     }, //     A-----
{ 0x1ADA,                     }, //     A-----
{ 0x1ADB,                     }, //     A-----
{ 0x1ADC,                     }, //     A-----
{ 0x1ADD,                     }, //  70 A-----
{ 0x1ADE,                     }, //     A-----
{ 0x1ADF,                     }, //     A-----
{ 0x1AE0,                     }, //     A-----
{ 0x1AE1,                     }, //     A-----
{ 0x1AE2,                     }, //     A-----
{ 0x1AE3,                     }, //     A-----
{ 0x1AE4,                     }, //     A-----
{ 0x1AE5,                     }, //     A-----
{ 0x1AE6,                     }, //     A-----
{ 0x1AE7,                     }, //  80 A-----
{ 0x1AE8,                     }, //     A-----
{ 0x1AE9,                     }, //     A-----
{ 0x1AEA,                     }, //     A-----
{ 0x1AEB,                     }, //     A-----
{ 0x1AEC,                     }, //     A-----
{ 0x1AED,                     }, //     A-----
{ 0x1AEE,                     }, //     A-----
{ 0x1AEF,                     }, //     A-----
{ 0x1AF0,                     }, //     A-----
{ 0x1AF1,                     }, //  90 A-----
{ 0x1AF2,                     }, //     A-----
{ 0x1AF3,                     }, //     A-----
{ 0x1AF4,                     }, //     A-----
{ 0x1AF5,                     }, //     A-----
{ 0x1AF6,                     }, //     A-----
{ 0x1AF7,                     }, //     A-----
{ 0x1AF8,                     }, //     A-----
{ 0x1AF9,                     }, //     A-----
{ 0x1AFA,                     }, //     A-----
{ 0x1AFB,                     }, // 100 A-----
{ 0x1AFC,                     }, //     A-----
{ 0x1AFD,                     }, //     A-----
{ 0x1AFE,                     }, //     A-----
{ 0x1AFF,                     }, //     A-----
{ A_SPRITE0X,                 }, // 105 A-----
{ A_SPRITE0Y,                 }, //     A-----
{ A_SPRITE1X,                 }, //     A-----
{ A_SPRITE1Y,                 }, //     A-----
{ A_SPRITE2X,                 }, //     A-----
{ A_SPRITE2Y,                 }, // 110 A-----
{ A_SPRITE3X,                 }, //     A-----
{ A_SPRITE3Y,                 }, // 112 A----- ARCADIA_LASTMONGAD
{ PVI_P1PADDLE,               }, // 113 -IEWGM PVI1ST_FIRSTMONGAD
{ PVI_P2PADDLE,               }, //     -IEWGM
{ PVI_PITCH,                  }, // 115 -IEWGM
{ PVI_SIZES,                  }, //     -IEWGM
{ PVI_SCORECTRL,              }, //     -IEWGM
{ PVI_SCORELT,                }, //     -IEWGM
{ PVI_SCORERT,                }, //     -IEWGM
{ PVI_BGCOLOUR,               }, // 120 -IEWGM
{ PVI_BGCOLLIDE,              }, //     -IEWGM
{ PVI_SPRITECOLLIDE,          }, //     -IEWGM
{ PVI_SPR01COLOURS,           }, //     -IEWGM
{ PVI_SPR23COLOURS,           }, //     -IEWGM
{ PVI_SPRITE0AX,              }, // 125 -IEWGM
{ PVI_SPRITE0AY,              }, //     -IEWGM
{ PVI_SPRITE1AX,              }, //     -IEWGM
{ PVI_SPRITE1AY,              }, //     -IEWGM
{ PVI_SPRITE2AX,              }, //     -IEWGM
{ PVI_SPRITE2AY,              }, // 130 -IEWGM
{ PVI_SPRITE3AX,              }, //     -IEWGM
{ PVI_SPRITE3AY,              }, //     -IEWGM
{ PVI_SPRITE0BX,              }, //     -IEWGM
{ PVI_SPRITE0BY,              }, //     -IEWGM
{ PVI_SPRITE1BX,              }, // 135 -IEWGM
{ PVI_SPRITE1BY,              }, //     -IEWGM
{ PVI_SPRITE2BX,              }, //     -IEWGM
{ PVI_SPRITE2BY,              }, //     -IEWGM
{ PVI_SPRITE3BX,              }, //     -IEWGM
{ PVI_SPRITE3BY,              }, // 140 -IEWGM PVI1ST_LASTMONGAD
{ E_CASIN,                    }, // 141 --E--- E_FIRSTMONGAD
{ E_CASOUT,                   }, // 142 --E---
{ IE_P1LEFTKEYS,              }, // 143 -IE--- I_FIRSTMONGAD
{ IE_P1MIDDLEKEYS,            }, //     -IE---
{ IE_P1RIGHTKEYS,             }, //     -IE---
{ IE_CONSOLE,                 }, //     -IE---
{ IE_P2LEFTKEYS,              }, //     -IE---
{ IE_P2MIDDLEKEYS,            }, //     -IE---
{ IE_P2RIGHTKEYS,             }, //     -IE---
{ IE_NOISE,                   }, // 150 -IE--- IE_LASTMONGAD
{ 0x1F0E,                     }, //     -I---- INTERTON_FIRSTMONGAD
{ 0x1F0F,                     }, //     -I----
{ 0x1F1E,                     }, //     -I----
{ 0x1F1F,                     }, //     -I----
{ 0x1F4E,                     }, // 155 -I----
{ 0x1F4F,                     }, //     -I----
{ 0x1F50,                     }, //     -I----
{ 0x1F51,                     }, //     -I----
{ 0x1F52,                     }, //     -I----
{ 0x1F53,                     }, // 160 -I----
{ 0x1F54,                     }, //     -I----
{ 0x1F55,                     }, //     -I----
{ 0x1F56,                     }, //     -I----
{ 0x1F57,                     }, //     -I----
{ 0x1F58,                     }, //     -I----
{ 0x1F59,                     }, //     -I----
{ 0x1F5A,                     }, //     -I----
{ 0x1F5B,                     }, //     -I----
{ 0x1F5C,                     }, //     -I----
{ 0x1F5D,                     }, // 170 -I----
{ 0x1F5E,                     }, //     -I----
{ 0x1F5F,                     }, //     -I----
{ 0x1F60,                     }, //     -I----
{ 0x1F61,                     }, //     -I----
{ 0x1F62,                     }, //     -I----
{ 0x1F63,                     }, //     -I----
{ 0x1F64,                     }, //     -I----
{ 0x1F65,                     }, //     -I----
{ 0x1F66,                     }, //     -I----
{ 0x1F67,                     }, // 180 -I----
{ 0x1F68,                     }, //     -I----
{ 0x1F69,                     }, //     -I----
{ 0x1F6A,                     }, //     -I----
{ 0x1F6B,                     }, //     -I----
{ 0x1F6C,                     }, //     -I----
{ 0x1F6D,                     }, //     -I----
{ 0x1FAD,                     }, // 187 -I---- INTERTON_LASTMONGAD
{ 0x100 + PVI_P1PADDLE,       }, // 188 ----GM PVI2ND_FIRSTMONGAD
{ 0x100 + PVI_P2PADDLE,       }, //     ----GM
{ 0x100 + PVI_PITCH,          }, // 190 ----GM
{ 0x100 + PVI_SIZES,          }, //     ----GM
{ 0x100 + PVI_SCORECTRL,      }, //     ----GM
{ 0x100 + PVI_SCORELT,        }, //     ----GM
{ 0x100 + PVI_SCORERT,        }, //     ----GM
{ 0x100 + PVI_BGCOLOUR,       }, //     ----GM
{ 0x100 + PVI_BGCOLLIDE,      }, //     ----GM
{ 0x100 + PVI_SPRITECOLLIDE,  }, //     ----GM
{ 0x100 + PVI_SPR01COLOURS,   }, //     ----GM
{ 0x100 + PVI_SPR23COLOURS,   }, //     ----GM
{ 0x100 + PVI_SPRITE0AX,      }, // 200 ----GM
{ 0x100 + PVI_SPRITE0AY,      }, //     ----GM
{ 0x100 + PVI_SPRITE1AX,      }, //     ----GM
{ 0x100 + PVI_SPRITE1AY,      }, //     ----GM
{ 0x100 + PVI_SPRITE2AX,      }, //     ----GM
{ 0x100 + PVI_SPRITE2AY,      }, //     ----GM
{ 0x100 + PVI_SPRITE3AX,      }, //     ----GM
{ 0x100 + PVI_SPRITE3AY,      }, //     ----GM
{ 0x100 + PVI_SPRITE0BX,      }, //     ----GM
{ 0x100 + PVI_SPRITE0BY,      }, //     ----GM
{ 0x100 + PVI_SPRITE1BX,      }, // 210 ----GM
{ 0x100 + PVI_SPRITE1BY,      }, //     ----GM
{ 0x100 + PVI_SPRITE2BX,      }, //     ----GM
{ 0x100 + PVI_SPRITE2BY,      }, //     ----GM
{ 0x100 + PVI_SPRITE3BX,      }, //     ----GM
{ 0x100 + PVI_SPRITE3BY,      }, // 215 ----GM PVI2ND_LASTMONGAD
{ 0x200 + PVI_P1PADDLE,       }, // 216 ----GM PVI3RD_FIRSTMONGAD
{ 0x200 + PVI_P2PADDLE,       }, //     ----GM
{ 0x200 + PVI_PITCH,          }, //     ----GM
{ 0x200 + PVI_SIZES,          }, //     ----GM
{ 0x200 + PVI_SCORECTRL,      }, // 220 ----GM
{ 0x200 + PVI_SCORELT,        }, //     ----GM
{ 0x200 + PVI_SCORERT,        }, //     ----GM
{ 0x200 + PVI_BGCOLOUR,       }, //     ----GM
{ 0x200 + PVI_BGCOLLIDE,      }, //     ----GM
{ 0x200 + PVI_SPRITECOLLIDE,  }, //     ----GM
{ 0x200 + PVI_SPR01COLOURS,   }, //     ----GM
{ 0x200 + PVI_SPR23COLOURS,   }, //     ----GM
{ 0x200 + PVI_SPRITE0AX,      }, //     ----GM
{ 0x200 + PVI_SPRITE0AY,      }, //     ----GM
{ 0x200 + PVI_SPRITE1AX,      }, // 230 ----GM
{ 0x200 + PVI_SPRITE1AY,      }, //     ----GM
{ 0x200 + PVI_SPRITE2AX,      }, //     ----GM
{ 0x200 + PVI_SPRITE2AY,      }, //     ----GM
{ 0x200 + PVI_SPRITE3AX,      }, //     ----GM
{ 0x200 + PVI_SPRITE3AY,      }, //     ----GM
{ 0x200 + PVI_SPRITE0BX,      }, //     ----GM
{ 0x200 + PVI_SPRITE0BY,      }, //     ----GM
{ 0x200 + PVI_SPRITE1BX,      }, //     ----GM
{ 0x200 + PVI_SPRITE1BY,      }, //     ----GM
{ 0x200 + PVI_SPRITE2BX,      }, // 240 ----GM
{ 0x200 + PVI_SPRITE2BY,      }, //     ----GM
{ 0x200 + PVI_SPRITE3BX,      }, //     ----GM
{ 0x200 + PVI_SPRITE3BY,      }, // 243 ----GM PVI3RD_LASTMONGAD
{ PSG_AMPLITUDEA1,            }, // 244 --E--- PSGS_FIRSTMONGAD
{ PSG_AMPLITUDEB1,            }, //     --E---
{ PSG_AMPLITUDEC1,            }, //     --E---
{ PSG_PITCHD1,                }, //     --E---
{ PSG_MIXER1,                 }, //     --E---
{ PSG_SHAPE1,                 }, //     --E---
{ PSG_PORTA1,                 }, // 250 --E---
{ PSG_PORTB1,                 }, //     --E---
{ PSG_AMPLITUDEA2,            }, //     --E---
{ PSG_AMPLITUDEB2,            }, //     --E---
{ PSG_AMPLITUDEC2,            }, //     --E---
{ PSG_PITCHD2,                }, //     --E---
{ PSG_MIXER2,                 }, //     --E---
{ PSG_SHAPE2,                 }, //     --E---
{ PSG_PORTA2,                 }, //     --E---
{ PSG_PORTB2,                 }, // 259 --E---
{ PSG_PITCHA1_L,              }, // 260 (FIRSTDOUBLEBYTEPSG)
{ PSG_PITCHA2_L,              },
{ PSG_PITCHB1_L,              },
{ PSG_PITCHB2_L,              },
{ PSG_PITCHC1_L,              },
{ PSG_PITCHC2_L,              },
{ PSG_PERIOD1_L,              },
{ PSG_PERIOD2_L,              }, // 267 (LASTDDOUBLEBYTEPSG) (PSGS_LASTMONGAD)
{ TOKEN_R0,                   }, // 268 (CPU_FIRSTMONGAD)
{ TOKEN_R1,                   },
{ TOKEN_R2,                   }, // 270
{ TOKEN_R3,                   },
{ TOKEN_R4,                   },
{ TOKEN_R5,                   },
{ TOKEN_R6,                   },
{ TOKEN_RAS0,                 },
{ TOKEN_RAS1,                 },
{ TOKEN_RAS2,                 },
{ TOKEN_RAS3,                 },
{ TOKEN_RAS4,                 },
{ TOKEN_RAS5,                 }, // 280
{ TOKEN_RAS6,                 },
{ TOKEN_RAS7,                 },
{ OUTOFRANGE,                 }, //     TOKEN_S
{ OUTOFRANGE,                 }, //     TOKEN_F
{ OUTOFRANGE,                 }, //     TOKEN_II
{ OUTOFRANGE,                 }, //     TOKEN_USERFLAG1
{ OUTOFRANGE,                 }, //     TOKEN_USERFLAG2
{ TOKEN_SP,                   },
{ TOKEN_CC,                   },
{ OUTOFRANGE,                 }, // 290 TOKEN_IDC
{ OUTOFRANGE,                 }, //     TOKEN_RS
{ OUTOFRANGE,                 }, //     TOKEN_WC
{ OUTOFRANGE,                 }, //     TOKEN_OVF
{ OUTOFRANGE,                 }, //     TOKEN_COM
{ OUTOFRANGE,                 }, //     TOKEN_C
{ TOKEN_IAR,                  },
{ OUTOFRANGE,                 }, //     TOKEN_OPCODE
{ TOKEN_R0,                   },
{ TOKEN_R1,                   },
{ TOKEN_R2,                   }, // 300
{ TOKEN_R3,                   },
{ TOKEN_R4,                   },
{ TOKEN_R5,                   },
{ TOKEN_R6,                   },
{ TOKEN_RAS0,                 },
{ TOKEN_RAS1,                 },
{ TOKEN_RAS2,                 },
{ TOKEN_RAS3,                 },
{ TOKEN_RAS4,                 },
{ TOKEN_RAS5,                 }, // 310
{ TOKEN_RAS6,                 },
{ TOKEN_RAS7,                 },
{ OUTOFRANGE,                 }, //     TOKEN_S
{ OUTOFRANGE,                 }, //     TOKEN_F
{ OUTOFRANGE,                 }, //     TOKEN_II
{ OUTOFRANGE,                 }, //     TOKEN_USERFLAG1
{ OUTOFRANGE,                 }, //     TOKEN_USERFLAG2
{ TOKEN_SP,                   },
{ TOKEN_CC,                   },
{ OUTOFRANGE,                 }, // 320 TOKEN_IDC
{ OUTOFRANGE,                 }, //     TOKEN_RS
{ OUTOFRANGE,                 }, //     TOKEN_WC
{ OUTOFRANGE,                 }, //     TOKEN_OVF
{ OUTOFRANGE,                 }, //     TOKEN_COM
{ OUTOFRANGE,                 }, //     TOKEN_C
{ TOKEN_IAR,                  },
{ OUTOFRANGE,                 }, // 327 TOKEN_OPCODE
{ OUTOFRANGE,                 }, // 328 TOKEN_CLOCK
{ OUTOFRANGE,                 }, //     TOKEN_FRAME
{ OUTOFRANGE,                 }, // 330 TOKEN_TIME
{ OUTOFRANGE,                 }, //     TOKEN_X
{ OUTOFRANGE,                 }, //     TOKEN_Y
{ OUTOFRANGE,                 }, //     TOKEN_WPM_TR
{ OUTOFRANGE,                 }, //     TOKEN_ACCURACY
{ OUTOFRANGE,                 }, //     TOKEN_ERRORS
{ OUTOFRANGE,                 }, // 336 TOKEN_EXPECTING
};

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       TEXT                   datatip[1024 + 1],
                                    tr_gameletter;
IMPORT const TEXT                   pswbit[STYLES][9 + 1];
IMPORT       UBYTE                  memory[32 * KILOBYTE],
                                    psl, other_psl,
                                    psu, other_psu,
                                    r[7], other_r[7];
IMPORT       UWORD                  iar, other_iar,
                                    mirror_r[32768],
                                    mirror_w[32768],
                                    ras[8], other_ras[8];
IMPORT       ULONG                  cycles_2650,
                                    frames,
                                    region;
IMPORT       MEMFLAG                memflags[ALLTOKENS];
IMPORT       char                   mn[1024 + 1];
IMPORT       int                    cpux, cpuy,
                                    exactspeed,
                                    machine,
                                    pvibase,
                                    stage,
                                    style,
                                    supercpu,
                                    tr_accuracy,
                                    tr_class,
                                    tr_errors,
                                    tr_game,
                                    tr_level,
                                    tr_remaining,
                                    tr_textcursor,
                                    tr_wpm,
                                    whichcpu;
IMPORT const STRPTR                 ccstring[STYLES][4],
                                    classes[4][4];
IMPORT       struct MachineStruct   machines[MACHINES];
IMPORT       struct SubWindowStruct subwin[SUBWINDOWS];
#ifdef WIN32
    IMPORT   HICON                  cpuicon[2];
    IMPORT   HINSTANCE              InstancePtr;
#endif
#ifdef AMIGA
    IMPORT   struct ClassLibrary*   ClockBase;
    IMPORT   struct Gadget*         gadgets[GIDS];
    IMPORT   struct Image*          images[IMAGES];
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE     TEXT   TRString[4][13 + 1];
MODULE     ULONG  monitorcycles_2650,
                  monitorframes;
MODULE     int    monitorx, monitory;
#if defined(AMIGA) && !defined(__MORPHOS__)
    MODULE ULONG  monitorsecs;
#endif

// MODULE FUNCTIONS-------------------------------------------------------

MODULE void calcrunningtime(void);
#ifdef WIN32
    MODULE void getextrauviinfo(int gid);
    MODULE void getextrapviinfo(int gid);
    MODULE void getextraintertonelektorinfo(int gid);
    MODULE void getextrapsginfo(int gid);
#endif

// EXPORTED CODE----------------------------------------------------------

EXPORT void update_monitor_cpu(FLAG force)
{   FAST    UBYTE t, t2;
    FAST    UWORD tt;
    FAST    int   i;
    PERSIST int   monitor_cpu,
                  monitor_errors;
    PERSIST TEXT  monitor_wpm[13 + 1],
                  monitor_accuracy[13 + 1],
                  monitor_expecting[13 + 1];

    if (!subwin[SUBWINDOW_MONITOR_CPU].hwnd)
    {   return;
    }

    if (frames != monitorframes || force)
    {
#if defined(AMIGA) && !defined(__MORPHOS__)
        if (ClockBase)
        {   float fsecs;
            int   secs;

            if (exactspeed)
            {   fsecs = (float) frames / ((region == REGION_NTSC) ? 60.0 : 50.0);
            } else
            {   fsecs = (float) frames / machines[machine].fps[region];
            }
            secs  = (int  ) fsecs;

            if (secs != (int) monitorsecs || force)
            {   monitorsecs = secs;
                SetGadgetAttrs(gadgets[GID_CP_CL1], subwin[SUBWINDOW_MONITOR_CPU].hwnd, NULL, CLOCKGA_Time, secs, TAG_DONE); // this autorefreshes
        }   }
#endif
        monitorframes = frames;
        longcomma(monitorframes, (STRPTR) FrameStr);
        setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_FRAME].gadget, (STRPTR) FrameStr);
        calcrunningtime();
        setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_TIME ].gadget, (STRPTR) TimeStr);
    }

    if (machine == TYPERIGHT)
    {   if (stage == STAGE_CLASS6_PLAY || stage == STAGE_CLASS8_PLAY || stage == STAGE_CLASS68_WAITRESULTS)
        {   if (tr_textcursor == 0)
            {   tr_wpm      = 0;
                tr_accuracy = 100;
            } else
            {   int secs,
                    words;

                secs = tr_remaining / 50;
                if (tr_remaining % 50)
                {   secs++;
                }
                words = tr_textcursor / (5 + 1);
                if (tr_textcursor % (5 + 1))
                {   words++;
                }
                tr_wpm = 60 * words / secs;
                tr_accuracy = 100 - (100 * tr_errors / tr_textcursor);
            }
            sprintf((char*) TRString[0], "%d", tr_wpm);
            sprintf((char*) TRString[1], "%d", tr_accuracy);
        } else
        {   TRString[0][0] =
            TRString[1][0] = '-';
            TRString[0][1] =
            TRString[1][1] = EOS;
        }
        if (force || strcmp((const char*) TRString[0], (const char*) monitor_wpm))
        {   strcpy((char*) monitor_wpm, (const char*) TRString[0]);
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_WPM_TR   ].gadget, (STRPTR) TRString[0]);
        }
        if (force || strcmp((const char*) TRString[1], (const char*) monitor_accuracy))
        {   strcpy((char*) monitor_accuracy, (const char*) TRString[1]);
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_ACCURACY ].gadget, (STRPTR) TRString[1]);
        }

        sprintf((char*) TRString[2], "%d", tr_errors);
        if (tr_errors != monitor_errors || force)
        {   monitor_errors = tr_errors;
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_ERRORS   ].gadget, (STRPTR) TRString[2]);
        }

        switch (stage)
        {
        case STAGE_GAME_PLAY:
        case STAGE_CLASS1_PLAY:
            if (tr_gameletter == EOS)
            {   TRString[3][0] = '-';
                TRString[3][1] = EOS;
            } else
            {   TRString[3][0] =
                TRString[3][2] = QUOTE;
                TRString[3][1] = tr_gameletter;
                TRString[3][3] = EOS;
            }
        acase STAGE_CLASS6_PLAY:
            TRString[3][0] =
            TRString[3][2] = QUOTE;
            TRString[3][1] = classes[tr_class - 6][tr_level - 1][tr_textcursor];
            if (TRString[3][1] == LF)
            {   TRString[3][1] = (TEXT) '¶';
            }
            TRString[3][3] = EOS;
        acase STAGE_CLASS8_PLAY:
        {   int ideallength;

            TRString[3][0] = QUOTE;
            ideallength = 0;
            do
            {   ideallength++;
            } while
            (   ideallength < 8
             && classes[tr_class - 6][tr_level - 1][tr_textcursor + ideallength - 1] != ' '
             && classes[tr_class - 6][tr_level - 1][tr_textcursor + ideallength - 1] != LF
             && classes[tr_class - 6][tr_level - 1][tr_textcursor + ideallength - 1] != EOS
            );
            zstrncpy((STRPTR) &TRString[3][1], &classes[tr_class - 6][tr_level - 1][tr_textcursor], ideallength);
            if (TRString[3][ideallength] == LF)
            {   TRString[3][ideallength] = (TEXT) '¶';
            }
            strcat((char*) TRString[3], "\'");
        }
        adefault:
            TRString[3][0] = '-';
            TRString[3][1] = EOS;
        }
        if (force || strcmp((const char*) TRString[3], (const char*) monitor_expecting))
        {   strcpy((char*) monitor_expecting, (const char*) TRString[3]);
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_EXPECTING].gadget, (STRPTR) TRString[3]);
        }

        return;
    }

    t2 = ((whichcpu == 0) ? psl : other_psl) & PSL_RS;
    for (i = 0; i < 7; i++)
    {   t  = (whichcpu == 0) ? r[i] : other_r[i];
        if (t != monitor[MONGAD_R0 + i].contents || (i >= 1 && (t2 != monitor[MONGAD_RS].contents)) || force)
        {   monitor[MONGAD_R0 + i].contents = t;
            hex1((STRPTR) monitor[MONGAD_R0 + i].string, t);
            monitor[MONGAD_R0 + i].string[2] = EOS;
            setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_R0   + i].string, MONGAD_R0 + i);
    }   }
    for (i = 0; i < 8; i++)
    {   tt = (whichcpu == 0) ? ras[i] : other_ras[i];
        if (tt != monitor[MONGAD_RAS0 + i].contents || force)
        {   monitor[MONGAD_RAS0 + i].contents = tt;
            hex2((STRPTR) monitor[MONGAD_RAS0 + i].string, tt);
            monitor[MONGAD_RAS0 + i].string[4] = EOS;
            setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_RAS0 + i].string, MONGAD_RAS0 + i);
    }   }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_S;
    if (t != monitor[MONGAD_S].contents || force)
    {   monitor[MONGAD_S].contents = t;
        monitor[MONGAD_S].string[0] = t ? pswbit[style][0] : pswbit[style][0] + 32;
        monitor[MONGAD_S].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_S       ].string, MONGAD_S);
    }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_F;
    if (t != monitor[MONGAD_F].contents || force)
    {   monitor[MONGAD_F].contents = t;
        monitor[MONGAD_F].string[0] = t ? pswbit[style][1] : pswbit[style][1] + 32;
        monitor[MONGAD_F].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_F       ].string, MONGAD_F);
    }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_II;
    if (t != monitor[MONGAD_II].contents || force)
    {   monitor[MONGAD_II].contents = t;
        monitor[MONGAD_II].string[0] = t ? pswbit[style][2] : pswbit[style][2] + 32;
        monitor[MONGAD_II].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_II      ].string, MONGAD_II);
    }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_UF1;
    if (t != monitor[MONGAD_UF1].contents || force)
    {   monitor[MONGAD_UF1].contents = t;
        monitor[MONGAD_UF1].string[0] = t ? '1' : '.';
        monitor[MONGAD_UF1].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_UF1     ].string, MONGAD_UF1);
    }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_UF2;
    if (t != monitor[MONGAD_UF2].contents || force)
    {   monitor[MONGAD_UF2].contents = t;
        monitor[MONGAD_UF2].string[0] = t ? '2' : '.';
        monitor[MONGAD_UF2].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_UF2     ].string, MONGAD_UF2);
    }
    t = ((whichcpu == 0) ? psu : other_psu) & PSU_SP;
    if (t != monitor[MONGAD_SP].contents || force)
    {   monitor[MONGAD_SP].contents = t;
        monitor[MONGAD_SP].string[0] = '0' + t;
        monitor[MONGAD_SP].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SP      ].string, MONGAD_SP);
        setrasgads(0);
    }

    t = ((whichcpu == 0) ? psl : other_psl) & PSL_CC;
    if (t != monitor[MONGAD_CC ].contents || force)
    {   monitor[MONGAD_CC ].contents = t;
        strcpy((char*) monitor[MONGAD_CC].string, (const char*) (ccstring[style][t >> 6])); // %11000000 -> %00000011
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_CC      ].string, MONGAD_CC);
    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_IDC;
    if (t != monitor[MONGAD_IDC].contents || force)
    {   monitor[MONGAD_IDC].contents = t;
        monitor[MONGAD_IDC].string[0] = t ? pswbit[style][3] : pswbit[style][3] + 32;
        monitor[MONGAD_IDC].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_IDC     ].string, MONGAD_IDC);
    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_RS;
    if (t != monitor[MONGAD_RS ].contents || force)
    {   monitor[MONGAD_RS ].contents = t;
        monitor[MONGAD_RS ].string[0] = t ? pswbit[style][4] : pswbit[style][4] + 32;
        monitor[MONGAD_RS ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_RS      ].string, MONGAD_RS);

    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_WC;
    if (t != monitor[MONGAD_WC ].contents || force)
    {   monitor[MONGAD_WC ].contents = t;
        monitor[MONGAD_WC ].string[0] = t ? pswbit[style][5] : pswbit[style][5] + 32;
        monitor[MONGAD_WC ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_WC      ].string, MONGAD_WC);
    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_OVF;
    if (t != monitor[MONGAD_OVF].contents || force)
    {   monitor[MONGAD_OVF].contents = t;
        monitor[MONGAD_OVF].string[0] = t ? pswbit[style][6] : pswbit[style][6] + 32;
        monitor[MONGAD_OVF].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_OVF     ].string, MONGAD_OVF);
    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_COM;
    if (t != monitor[MONGAD_COM].contents || force)
    {   monitor[MONGAD_COM].contents = t;
        monitor[MONGAD_COM].string[0] = t ? pswbit[style][7] : pswbit[style][7] + 32;
        monitor[MONGAD_COM].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_COM     ].string, MONGAD_COM);
    }
    t = ((whichcpu == 0) ? psl : other_psl) & PSL_C;
    if (t != monitor[MONGAD_C  ].contents || force)
    {   monitor[MONGAD_C  ].contents = t;
        monitor[MONGAD_C  ].string[0] = t ? pswbit[style][8] : pswbit[style][8] + 32;
        monitor[MONGAD_C  ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_C       ].string, MONGAD_C);
    }

    tt = (whichcpu == 0) ? iar : other_iar;
    if (tt != monitor[MONGAD_IAR].contents || force)
    {   monitor[MONGAD_IAR].contents = tt;
        hex2((STRPTR) monitor[MONGAD_IAR].string, tt);
        monitor[MONGAD_IAR].string[4] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_IAR     ].string, MONGAD_IAR);

        // maybe we should always refresh the "instruction" gadget (in case of eg. self-modifying code)
        if (whichcpu == 0) // because it won't work correctly otherwise
        {   tracecpu_2650(FALSE, TRUE);
        }
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, mn, MONGAD_OPCODE);
#ifdef AMIGA
    #ifdef MONOPCODECOLOURS
        SetGadgetAttrs
        (   monitor[MONGAD_OPCODE].gadget, subwin[SUBWINDOW_MONITOR_CPU].hwnd, NULL,
            BUTTON_BackgroundPen, (ULONG) emupens[guest_to_emupen[table_opcolours_2650[supercpu][memory[tt]]]],
        TAG_DONE); // button gadgets autorefresh themselves
    #endif
#endif
    }

    if (monitorcycles_2650 != cycles_2650 || force)
    {   monitorcycles_2650 = cycles_2650;
        longcomma(scale_time(monitorcycles_2650), (STRPTR) Clock2650Str);
        setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_CLOCK].gadget, (STRPTR) Clock2650Str);
    }

    if (machine != TWIN)
    {   if (monitorx != cpux || force)
        {   monitorx = cpux;
            DISCARD stcl_d((char*) XStr, (long) monitorx); // must be a signed operation!
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_X].gadget, (STRPTR) XStr);
        }
        if (monitory != cpuy || force)
        {   monitory = cpuy;
            DISCARD stcl_d((char*) YStr, (long) monitory); // must be a signed operation!
            setmonitorstring(SUBWINDOW_MONITOR_CPU, monitor[MONGAD_Y].gadget, (STRPTR) YStr);
        }

        return;
    } // implied else

    if (whichcpu != monitor_cpu || force)
    {
#ifdef WIN32
        if (whichcpu == 0)
        {   SendMessage(GetDlgItem(subwin[SUBWINDOW_MONITOR_CPU].hwnd, IDC_MASTERGLYPH), STM_SETIMAGE, IMAGE_ICON, (LPARAM) cpuicon[1]);
            SendMessage(GetDlgItem(subwin[SUBWINDOW_MONITOR_CPU].hwnd, IDC_SLAVEGLYPH ), STM_SETIMAGE, IMAGE_ICON, (LPARAM) cpuicon[0]);
        } else
        {   SendMessage(GetDlgItem(subwin[SUBWINDOW_MONITOR_CPU].hwnd, IDC_MASTERGLYPH), STM_SETIMAGE, IMAGE_ICON, (LPARAM) cpuicon[0]);
            SendMessage(GetDlgItem(subwin[SUBWINDOW_MONITOR_CPU].hwnd, IDC_SLAVEGLYPH ), STM_SETIMAGE, IMAGE_ICON, (LPARAM) cpuicon[1]);
        }
#endif
#ifdef AMIGA
        if (whichcpu == 0)
        {   images[IMAGE_GLYPH_TWIN_GLOW]->LeftEdge = master_x;
            images[IMAGE_GLYPH_TWIN_GLOW]->TopEdge  = master_y;
            images[IMAGE_GLYPH_TWIN_DIM ]->LeftEdge = slave_x;
            images[IMAGE_GLYPH_TWIN_DIM ]->TopEdge  = slave_y;
        } else
        {   images[IMAGE_GLYPH_TWIN_DIM ]->LeftEdge = master_x;
            images[IMAGE_GLYPH_TWIN_DIM ]->TopEdge  = master_y;
            images[IMAGE_GLYPH_TWIN_GLOW]->LeftEdge = slave_x;
            images[IMAGE_GLYPH_TWIN_GLOW]->TopEdge  = slave_y;
        }
        DrawImage(subwin[SUBWINDOW_MONITOR_CPU].hwnd->RPort, images[IMAGE_GLYPH_TWIN_DIM ], 0, 0);
        DrawImage(subwin[SUBWINDOW_MONITOR_CPU].hwnd->RPort, images[IMAGE_GLYPH_TWIN_GLOW], 0, 0);
#endif
        monitor_cpu = whichcpu;
    }

    t2 = ((whichcpu == 1) ? psl : other_psl) & PSL_RS;
    for (i = 0; i < 7; i++)
    {   t = (whichcpu == 1) ? r[i] : other_r[i];
        if (t != monitor[MONGAD_SLAVE_R0 + i].contents || (i >= 1 && (t2 != monitor[MONGAD_SLAVE_RS].contents)) || force)
        {   monitor[MONGAD_SLAVE_R0 + i].contents = t;
            hex1((STRPTR) monitor[MONGAD_SLAVE_R0 + i].string, t);
            monitor[MONGAD_SLAVE_R0 + i].string[2] = EOS;
            setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_R0   + i].string, MONGAD_SLAVE_R0 + i);
    }   }
    for (i = 0; i < 8; i++)
    {   tt = (whichcpu == 1) ? ras[i] : other_ras[i];
        if (tt != monitor[MONGAD_SLAVE_RAS0 + i].contents || force)
        {   monitor[MONGAD_SLAVE_RAS0 + i].contents = tt;
            hex2((STRPTR) monitor[MONGAD_SLAVE_RAS0 + i].string, tt);
            monitor[MONGAD_SLAVE_RAS0 + i].string[4] = EOS;
            setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_RAS0 + i].string, MONGAD_SLAVE_RAS0 + i);
    }   }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_S;
    if (t != monitor[MONGAD_SLAVE_S].contents || force)
    {   monitor[MONGAD_SLAVE_S].contents = t;
        monitor[MONGAD_SLAVE_S].string[0] = t ? pswbit[style][0] : pswbit[style][0] + 32;
        monitor[MONGAD_SLAVE_S].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_S       ].string, MONGAD_SLAVE_S);
    }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_F;
    if (t != monitor[MONGAD_SLAVE_F].contents || force)
    {   monitor[MONGAD_SLAVE_F].contents = t;
        monitor[MONGAD_SLAVE_F].string[0] = t ? pswbit[style][1] : pswbit[style][1] + 32;
        monitor[MONGAD_SLAVE_F].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_F       ].string, MONGAD_SLAVE_F);
    }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_II;
    if (t != monitor[MONGAD_SLAVE_II].contents || force)
    {   monitor[MONGAD_SLAVE_II].contents = t;
        monitor[MONGAD_SLAVE_II].string[0] = t ? pswbit[style][2] : pswbit[style][2] + 32;
        monitor[MONGAD_SLAVE_II].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_II      ].string, MONGAD_SLAVE_II);
    }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_UF1;
    if (t != monitor[MONGAD_SLAVE_UF1].contents || force)
    {   monitor[MONGAD_SLAVE_UF1].contents = t;
        monitor[MONGAD_SLAVE_UF1].string[0] = t ? '1' : '.';
        monitor[MONGAD_SLAVE_UF1].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_UF1     ].string, MONGAD_SLAVE_UF1);
    }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_UF2;
    if (t != monitor[MONGAD_SLAVE_UF2].contents || force)
    {   monitor[MONGAD_SLAVE_UF2].contents = t;
        monitor[MONGAD_SLAVE_UF2].string[0] = t ? '2' : '.';
        monitor[MONGAD_SLAVE_UF2].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_UF2     ].string, MONGAD_SLAVE_UF2);
    }
    t = ((whichcpu == 1) ? psu : other_psu) & PSU_SP;
    if (t != monitor[MONGAD_SLAVE_SP].contents || force)
    {   monitor[MONGAD_SLAVE_SP].contents = t;
        monitor[MONGAD_SLAVE_SP].string[0] = '0' + t;
        monitor[MONGAD_SLAVE_SP].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_SP      ].string, MONGAD_SLAVE_SP);
        setrasgads(1);
    }

    t = ((whichcpu == 1) ? psl : other_psl) & PSL_CC;
    if (t != monitor[MONGAD_SLAVE_CC ].contents || force)
    {   monitor[MONGAD_SLAVE_CC ].contents = t;
        strcpy((char*) monitor[MONGAD_SLAVE_CC].string, (STRPTR) (ccstring[style][t >> 6])); // %11000000 -> %00000011
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_CC      ].string, MONGAD_SLAVE_CC);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_IDC;
    if (t != monitor[MONGAD_SLAVE_IDC].contents || force)
    {   monitor[MONGAD_SLAVE_IDC].contents = t;
        monitor[MONGAD_SLAVE_IDC].string[0] = t ? pswbit[style][3] : pswbit[style][3] + 32;
        monitor[MONGAD_SLAVE_IDC].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_IDC     ].string, MONGAD_SLAVE_IDC);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_RS;
    if (t != monitor[MONGAD_SLAVE_RS ].contents || force)
    {   monitor[MONGAD_SLAVE_RS ].contents = t;
        monitor[MONGAD_SLAVE_RS ].string[0] = t ? pswbit[style][4] : pswbit[style][4] + 32;
        monitor[MONGAD_SLAVE_RS ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_RS      ].string, MONGAD_SLAVE_RS);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_WC;
    if (t != monitor[MONGAD_SLAVE_WC ].contents || force)
    {   monitor[MONGAD_SLAVE_WC ].contents = t;
        monitor[MONGAD_SLAVE_WC ].string[0] = t ? pswbit[style][5] : pswbit[style][5] + 32;
        monitor[MONGAD_SLAVE_WC ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_WC      ].string, MONGAD_SLAVE_WC);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_OVF;
    if (t != monitor[MONGAD_SLAVE_OVF].contents || force)
    {   monitor[MONGAD_SLAVE_OVF].contents = t;
        monitor[MONGAD_SLAVE_OVF].string[0] = t ? pswbit[style][6] : pswbit[style][6] + 32;
        monitor[MONGAD_SLAVE_OVF].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_OVF     ].string, MONGAD_SLAVE_OVF);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_COM;
    if (t != monitor[MONGAD_SLAVE_COM].contents || force)
    {   monitor[MONGAD_SLAVE_COM].contents = t;
        monitor[MONGAD_SLAVE_COM].string[0] = t ? pswbit[style][7] : pswbit[style][7] + 32;
        monitor[MONGAD_SLAVE_COM].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_COM     ].string, MONGAD_SLAVE_COM);
    }
    t = ((whichcpu == 1) ? psl : other_psl) & PSL_C;
    if (t != monitor[MONGAD_SLAVE_C  ].contents || force)
    {   monitor[MONGAD_SLAVE_C  ].contents = t;
        monitor[MONGAD_SLAVE_C  ].string[0] = t ? pswbit[style][8] : pswbit[style][8] + 32;
        monitor[MONGAD_SLAVE_C  ].string[1] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_C       ].string, MONGAD_SLAVE_C);
    }

    tt = (whichcpu == 1) ? iar : other_iar;
    if (tt != monitor[MONGAD_SLAVE_IAR].contents || force)
    {   monitor[MONGAD_SLAVE_IAR].contents = tt;
        hex2((STRPTR) monitor[MONGAD_SLAVE_IAR].string, tt);
        monitor[MONGAD_SLAVE_IAR].string[4] = EOS;
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, (STRPTR) monitor[MONGAD_SLAVE_IAR     ].string, MONGAD_SLAVE_IAR);

        // maybe we should always refresh the "instruction" gadget (in case of eg. self-modifying code)
        if (whichcpu == 1) // because it won't work correctly otherwise
        {   tracecpu_2650(FALSE, TRUE);
        }
        setmonitorbutton(SUBWINDOW_MONITOR_CPU, mn, MONGAD_SLAVE_OPCODE);
#ifdef AMIGA
    #ifdef MONOPCODECOLOURS
        SetGadgetAttrs
        (   monitor[MONGAD_SLAVE_OPCODE].gadget, subwin[SUBWINDOW_MONITOR_CPU].hwnd, NULL,
            BUTTON_BackgroundPen, (ULONG) emupens[guest_to_emupen[table_opcolours_2650[supercpu][memory[tt]]]],
        TAG_DONE); // button gadgets autorefresh themselves
    #endif
#endif
}   }

EXPORT void update_monitor_psgs(FLAG force)
{   FAST int   i;
    FAST UWORD newval;

    if (!subwin[SUBWINDOW_MONITOR_PSGS].hwnd)
    {   return;
    }

    // assert(memmap == MEMMAP_F);

    for (i = PSGS_FIRSTMONGAD; i <= PSGS_LASTMONGAD; i++)
    {   if (i >= FIRSTDOUBLEBYTEPSG && i <= LASTDOUBLEBYTEPSG)
        {   newval =  memory[ monitor[i].addr     ]
                   + (memory[(monitor[i].addr + 1)] * 256); // little-endian
            if (newval != monitor[i].contents || force)
            {   monitor[i].contents = newval;
                hex2((STRPTR) monitor[i].string, monitor[i].contents);
                monitor[i].string[4] = EOS;
                setmonitorbutton(SUBWINDOW_MONITOR_PSGS, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextrapsginfo(i);
#endif
        }   }
        else
        {   if (memory[monitor[i].addr] != monitor[i].contents || force)
            {   monitor[i].contents = memory[monitor[i].addr];
                hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                monitor[i].string[2] = EOS;
                setmonitorbutton(SUBWINDOW_MONITOR_PSGS, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextrapsginfo(i);
#endif
}   }   }   }

EXPORT void update_monitor_xvi(FLAG force)
{   FAST int      i;
#ifdef WIN32
    FAST FLAG     flagging,
                  ok;
    FAST TOOLINFO ti;
#endif

    if (!subwin[SUBWINDOW_MONITOR_XVI].hwnd)
    {   return;
    }

    // assert(machine == ARCADIA || machines[machine].pvis || machine == PONG);
    // ie. not PIPBUG, BINBUG, INSTRUCTOR, CD2650, PHUNSY, SELBST, MIKIT

    if (machines[machine].pvis >= 1)
    {   for (i = PVI1ST_FIRSTMONGAD; i <= PVI1ST_LASTMONGAD; i++)
        {   if (memory[pvibase + monitor[i].addr] != monitor[i].contents || force)
            {   monitor[i].contents = memory[pvibase + monitor[i].addr];
                hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextrapviinfo(i);
#endif
        }   }
        if (machines[machine].pvis >= 2)
        {   for (i = PVI2ND_FIRSTMONGAD; i <= PVI2ND_LASTMONGAD; i++) // 2nd PVI
            {   if (memory[pvibase + monitor[i].addr] != monitor[i].contents || force)
                {   monitor[i].contents = memory[pvibase + monitor[i].addr];
                    hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                    setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                    getextrapviinfo(i);
#endif
            }   }
            if (machines[machine].pvis >= 3)
            {   for (i = PVI3RD_FIRSTMONGAD; i <= PVI3RD_LASTMONGAD; i++) // 3rd PVI
                {   if (memory[pvibase + monitor[i].addr] != monitor[i].contents || force)
                    {   monitor[i].contents = memory[pvibase + monitor[i].addr];
                        hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                        setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                        getextrapviinfo(i);
#endif
    }   }   }   }   }

    switch (machine)
    {
    case ARCADIA:
        for (i = ARCADIA_FIRSTMONGAD; i <= ARCADIA_LASTMONGAD; i++)
        {   if
            (   memory[monitor[i].addr] != monitor[i].contents
             || force
            )
            {   monitor[i].contents = memory[monitor[i].addr];
                hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextrauviinfo(i);
#endif
        }   }
    acase INTERTON:
        for (i = INTERTON_FIRSTMONGAD; i <= INTERTON_LASTMONGAD; i++)
        {   if (memory[monitor[i].addr] != monitor[i].contents || force)
            {   monitor[i].contents = memory[monitor[i].addr];
                hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextraintertonelektorinfo(i);
#endif
        }   }
    acase ELEKTOR:
        for (i = ELEKTOR_FIRSTMONGAD; i <= ELEKTOR_LASTMONGAD; i++)
        {   if (memory[monitor[i].addr] != monitor[i].contents || force)
            {   monitor[i].contents = memory[monitor[i].addr];
                hex1((STRPTR) monitor[i].string, (UBYTE) monitor[i].contents);
                setmonitorbutton(SUBWINDOW_MONITOR_XVI, (STRPTR) monitor[i].string, i);
#ifdef WIN32
                getextraintertonelektorinfo(i);
#endif
    }   }   }

    do_axes();
}

// MODULE CODE------------------------------------------------------------

#ifdef WIN32
MODULE void getextrauviinfo(int gid)
{   FAST TOOLINFO ti;

    // assert(machine == ARCADIA);

    if (interpret_uvi(monitor[gid].addr))
    {   make_monitortip(monitor[gid].addr, datatip);
        strcat(datatip, "\n");
        strcat(datatip, interpretstr);

        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_MONITOR_XVI].hwnd;
        ti.uId      = gid - ARCADIA_FIRSTMONGAD;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_MONITOR_XVI].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }

MODULE void getextrapviinfo(int gid)
{   FAST TOOLINFO ti;

    // assert(machines[machine].pvis);

    if (interpret_pvis(pvibase + monitor[gid].addr))
    {   make_monitortip(pvibase + monitor[gid].addr, datatip);
        strcat(datatip, "\n");
        strcat(datatip, interpretstr);

        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_MONITOR_XVI].hwnd;
        switch (machine)
        {
        case  INTERTON: ti.uId = INTERTON_MONGADS - PVI1ST_FIRSTMONGAD + gid;
        acase ELEKTOR:  ti.uId = ELEKTOR_MONGADS - PVI1ST_FIRSTMONGAD + gid;
        acase MALZAK:
        case  ZACCARIA: if (gid >= PVI2ND_FIRSTMONGAD)
                        {   ti.uId = PVI1ST_MONGADS - PVI2ND_FIRSTMONGAD + gid;
                        } else
                        {   ti.uId = gid - PVI1ST_FIRSTMONGAD;
        }               }
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_MONITOR_XVI].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }

MODULE void getextraintertonelektorinfo(int gid)
{   FAST TOOLINFO ti;

    // assert(machine == INTERTON || machine == ELEKTOR);

    if (interpret_intertonelektor(monitor[gid].addr))
    {   make_monitortip(monitor[gid].addr, datatip);
        strcat(datatip, "\n");
        strcat(datatip, interpretstr);

        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_MONITOR_XVI].hwnd;
        if (machine == INTERTON)
        {   ti.uId  = gid - INTERTON_FIRSTMONGAD;
        } else
        {   // assert(machine == ELEKTOR);
            ti.uId  = gid - ELEKTOR_FIRSTMONGAD;
        }
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_MONITOR_XVI].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }

MODULE void getextrapsginfo(int gid)
{   FAST TOOLINFO ti;

    // assert(memmap == MEMMAP_F);

    if (interpret_psgs(monitor[gid].addr))
    {   make_monitortip(monitor[gid].addr, datatip);
        strcat(datatip, "\n");
        strcat(datatip, interpretstr);

        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_MONITOR_PSGS].hwnd;
        ti.uId      = gid - PSGS_FIRSTMONGAD;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_MONITOR_PSGS].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }
#endif

MODULE void calcrunningtime(void)
{   FAST int    hours,
                minutes,
                seconds,
                micros;
    FAST double fsecs,
                fmicros;

    if (exactspeed)
    {   fsecs = (double) frames / ((region == REGION_NTSC) ? 60.0 : 50.0); // how many seconds
    } else
    {   fsecs = (double) frames / machines[machine].fps[region]; // how many seconds
    }
    seconds   = (int)    fsecs;
    fmicros   =          fsecs - (double) seconds;
    micros    = (int)    (fmicros * 1000000.0);
    hours     = (seconds / 3600) % 100; // resets to 00 hours after 100 hours
    minutes   = (seconds % 3600) / 60;
    seconds   %= 60;

    TimeStr[0]  = (TEXT) ('0' + (hours   / 10)            );
    TimeStr[1]  = (TEXT) ('0' + (hours   % 10)            );
    TimeStr[3]  = (TEXT) ('0' + (minutes / 10)            );
    TimeStr[4]  = (TEXT) ('0' + (minutes % 10)            );
    TimeStr[6]  = (TEXT) ('0' + (seconds / 10)            );
    TimeStr[7]  = (TEXT) ('0' + (seconds % 10)            );
    TimeStr[8]  = decpoint;
    TimeStr[9]  = (TEXT) ('0' + (micros  / 100000)        );
    TimeStr[10] = (TEXT) ('0' + (micros  % 100000) / 10000);
}

EXPORT FLAG getmoncolour(int whichmongad, ULONG* whichemupen, int* whichemubrush)
{   int addr;

    addr = getmonitoraddr(whichmongad);

    switch (whichmongad)
    {
    case  MONGAD_R0:
    case  MONGAD_SLAVE_R0:
        if (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        }
    acase MONGAD_R1:
    case  MONGAD_R2:
    case  MONGAD_R3:
        if (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } elif
        (   (whichcpu == 0 && (      psl & PSL_RS))
         || (whichcpu == 1 && (other_psl & PSL_RS))
        )
        {   *whichemupen   = EMUPEN_GREY;
            *whichemubrush = EMUBRUSH_GREY;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        }
    acase MONGAD_R4:
    case  MONGAD_R5:
    case  MONGAD_R6:
        if (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } elif
        (   (whichcpu == 0 && !(      psl & PSL_RS))
         || (whichcpu == 1 && !(other_psl & PSL_RS))
        )
        {   *whichemupen   = EMUPEN_GREY;
            *whichemubrush = EMUBRUSH_GREY;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        }
    acase MONGAD_SLAVE_R1:
    case  MONGAD_SLAVE_R2:
    case  MONGAD_SLAVE_R3:
        if (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } elif
        (   (whichcpu == 0 && (other_psl & PSL_RS))
         || (whichcpu == 1 && (      psl & PSL_RS))
        )
        {   *whichemupen   = EMUPEN_GREY;
            *whichemubrush = EMUBRUSH_GREY;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        }
    acase MONGAD_SLAVE_R4:
    case  MONGAD_SLAVE_R5:
    case  MONGAD_SLAVE_R6:
        if (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } elif
        (   (whichcpu == 0 && !(other_psl & PSL_RS))
         || (whichcpu == 1 && !(      psl & PSL_RS))
        )
        {   *whichemupen   = EMUPEN_GREY;
            *whichemubrush = EMUBRUSH_GREY;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        }
    acase MONGAD_RAS0:
    case  MONGAD_RAS1:
    case  MONGAD_RAS2:
    case  MONGAD_RAS3:
    case  MONGAD_RAS4:
    case  MONGAD_RAS5:
    case  MONGAD_RAS6:
    case  MONGAD_RAS7:
        if
        (   (whichcpu == 0 && whichmongad - MONGAD_RAS0 == (      psu & PSU_SP))
         || (whichcpu == 1 && whichmongad - MONGAD_RAS0 == (other_psu & PSU_SP))
        )
        {   *whichemupen   = EMUPEN_WHITE;
            *whichemubrush = EMUBRUSH_WHITE;
        } else
        {   *whichemupen   = EMUPEN_GREY;   // grey so that the white one
            *whichemubrush = EMUBRUSH_GREY; // stands out in comparison
        }
    acase MONGAD_SLAVE_RAS0:
    case  MONGAD_SLAVE_RAS1:
    case  MONGAD_SLAVE_RAS2:
    case  MONGAD_SLAVE_RAS3:
    case  MONGAD_SLAVE_RAS4:
    case  MONGAD_SLAVE_RAS5:
    case  MONGAD_SLAVE_RAS6:
    case  MONGAD_SLAVE_RAS7:
        if
        (   (whichcpu == 0 && whichmongad - MONGAD_SLAVE_RAS0 == (other_psu & PSU_SP))
         || (whichcpu == 1 && whichmongad - MONGAD_SLAVE_RAS0 == (      psu & PSU_SP))
        )
        {   *whichemupen   = EMUPEN_WHITE;
            *whichemubrush = EMUBRUSH_WHITE;
        } else
        {   *whichemupen   = EMUPEN_GREY;   // grey so that the white one
            *whichemubrush = EMUBRUSH_GREY; // stands out in comparison
        }
    acase MONGAD_S:
    case MONGAD_SLAVE_S:
        *whichemupen       = EMUPEN_BLUE;
        *whichemubrush     = EMUBRUSH_BLUE;
    acase MONGAD_IAR:
    case MONGAD_SLAVE_IAR:
        *whichemupen       = EMUPEN_YELLOW;
        *whichemubrush     = EMUBRUSH_YELLOW;
    acase MONGAD_UF1:
    case  MONGAD_UF2:
    case  MONGAD_SLAVE_UF1:
    case  MONGAD_SLAVE_UF2:
        if (supercpu)
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
        } else
        {   *whichemupen   = EMUPEN_RED;
            *whichemubrush = EMUBRUSH_RED;
        }
    acase MONGAD_F:
    case  MONGAD_II:
    case  MONGAD_SP:
    case  MONGAD_CC:
    case  MONGAD_IDC:
    case  MONGAD_RS:
    case  MONGAD_WC:
    case  MONGAD_OVF:
    case  MONGAD_COM:
    case  MONGAD_C:
    case  MONGAD_SLAVE_F:
    case  MONGAD_SLAVE_II:
    case  MONGAD_SLAVE_SP:
    case  MONGAD_SLAVE_CC:
    case  MONGAD_SLAVE_IDC:
    case  MONGAD_SLAVE_RS:
    case  MONGAD_SLAVE_WC:
    case  MONGAD_SLAVE_OVF:
    case  MONGAD_SLAVE_COM:
    case  MONGAD_SLAVE_C:
        *whichemupen       = EMUPEN_GREEN;
        *whichemubrush     = EMUBRUSH_GREEN;
    adefault:
        if (addr == OUTOFRANGE)
        {   return FALSE;
        } // implied else
        if (memflags[addr] & BREAKPOINT)
        {   *whichemupen   = EMUPEN_CYAN;
            *whichemubrush = EMUBRUSH_CYAN;
        } elif (memflags[addr] & WATCHPOINT)
        {   *whichemupen   = EMUPEN_ORANGE;
            *whichemubrush = EMUBRUSH_ORANGE;
        } elif
        (   mirror_r[addr] != addr
         || mirror_w[addr] != addr
        )
        {   *whichemupen   = EMUPEN_PURPLE;
            *whichemubrush = EMUBRUSH_PURPLE;
        } elif (memflags[addr] & NOWRITE)
        {   if (memflags[addr] & NOREAD)
            {   *whichemupen   = EMUPEN_RED;
                *whichemubrush = EMUBRUSH_RED;
            } else
            {   *whichemupen   = EMUPEN_BLUE;
                *whichemubrush = EMUBRUSH_BLUE;
        }   }
        elif (memflags[addr] & NOREAD)
        {   *whichemupen   = EMUPEN_YELLOW;
            *whichemubrush = EMUBRUSH_YELLOW;
        } else
        {   *whichemupen   = EMUPEN_GREEN;
            *whichemubrush = EMUBRUSH_GREEN;
    }   }

    return TRUE;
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
