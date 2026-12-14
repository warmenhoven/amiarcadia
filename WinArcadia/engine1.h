/* DEFINES----------------------------------------------------------------

(None)

EXPORTED STRUCTURES---------------------------------------------------- */

EXPORT const UWORD default_console[4] =
{   SCAN_F1,
    SCAN_F2,
    SCAN_F3,
    SCAN_F4
};

#ifdef AMIGA
EXPORT const UWORD default_keypads[2][NUMKEYS] =
{ { SCAN_SPACEBAR,
    SCAN_A1, SCAN_A2,   SCAN_A3,
    SCAN_Q,  SCAN_W,    SCAN_E,
    SCAN_A,  SCAN_S,    SCAN_D,
    SCAN_Z,  SCAN_X,    SCAN_C,
    SCAN_A4, SCAN_R,    SCAN_F,    SCAN_V,
    SCAN_UP, SCAN_DOWN, SCAN_LEFT, SCAN_RIGHT,
    SCAN_A5, SCAN_A6,   SCAN_A7,
    UNASSIGNED, UNASSIGNED, UNASSIGNED, UNASSIGNED
  },
  /* ( ) / *
     7 8 9 -
     4 5 6 +
     1 2 3 E
     -0- . n */
  { SCAN_N0,
    SCAN_OP, SCAN_CP,  SCAN_SL,
    SCAN_N7, SCAN_N8,  SCAN_N9,
    SCAN_N4, SCAN_N5,  SCAN_N6,
    SCAN_N1, SCAN_N2,  SCAN_N3,
    SCAN_AS, SCAN_MI,  SCAN_PL,   SCAN_NE,
    SCAN_I , SCAN_K,   SCAN_J,    SCAN_L,
    SCAN_ND, SCAN_DEL, SCAN_HELP,
    SCAN_U,  SCAN_O,   SCAN_M,    SCAN_FULLSTOP
} };
#endif
#ifdef WIN32
EXPORT const UWORD default_keypads[2][NUMKEYS] =
{ { SCAN_SPACEBAR,                                 //  0     (1st firebutton)
    SCAN_A1, SCAN_A2,   SCAN_A3,                   //  1.. 3 (1st row)
    SCAN_Q,  SCAN_W,    SCAN_E,                    //  4.. 6 (2nd row)
    SCAN_A,  SCAN_S,    SCAN_D,                    //  7.. 9 (3rd row)
    SCAN_Z,  SCAN_X,    SCAN_C,                    // 10..12 (4th row)
    SCAN_A4, SCAN_R,    SCAN_F,    SCAN_V,         // 13..16 (Palladium keys)
    SCAN_UP, SCAN_DOWN, SCAN_LEFT, SCAN_RIGHT,     // 17..20 (orthagonal paddles)
    SCAN_A5, SCAN_A6,   SCAN_A7,                   // 21..23 (2nd..4th firebuttons)
    UNASSIGNED, UNASSIGNED, UNASSIGNED, UNASSIGNED // 24..27 (diagonal paddles)
  },
  /* N / * -
     7 8 9 +
     4 5 6 +
     1 2 3 E
     -0- . n */
  { SCAN_N0,                                       //  0     (1st firebutton)
    SCAN_NL, SCAN_SL, SCAN_AS,                     //  1.. 3 (1st row)
    SCAN_N7, SCAN_N8, SCAN_N9,                     //  4.. 6 (2nd row)
    SCAN_N4, SCAN_N5, SCAN_N6,                     //  7.. 9 (3rd row)
    SCAN_N1, SCAN_N2, SCAN_N3,                     // 10..12 (4th row)
    SCAN_MI, SCAN_PL, SCAN_NE,   SCAN_ND,          // 13..16 (Palladium keys)
    SCAN_I , SCAN_K,  SCAN_J,    SCAN_L,           // 17..20 (orthagonal paddles)
    SCAN_DEL,SCAN_END,SCAN_PGDN,                   // 21..23 (2nd..4th firebuttons)
    SCAN_U,  SCAN_O,  SCAN_M,    SCAN_FULLSTOP     // 24..27 (diagonal paddles)
} };
#endif

EXPORT struct HiScoreStruct hiscore[HISCORES] = {
{ { 0x1800,      0,      0,      0 }, 5, 0x01, 0, "", 0, 0, "3D Attack"         }, //  0 HS_3DATTACK
{ { 0x1802, 0x180C,      0,      0 }, 2, 0x01, 0, "", 0, 0, "3D Soccer"         }, //  1 HS_3DSOCCER (p1, p2)
{ { 0x1825,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, "Akane's Home Run"  }, //  2 HS_HOMERUN
{ { 0x1816, 0x181D,      0,      0 }, 3, 0x01, 0, "", 0, 0, "Alien Invaders"    }, //  3 HS_ALIENINV (normal, high)
{ { 0x1805, 0x180A,      0,      0 }, 2, 0x01, 0, "", 0, 0, "American Football" }, //  4 HS_GRIDIRON (p1, p2)
{ { 0x1800, 0x180A,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Astro Invader"     }, //  5 HS_ASTROINV (normal, high)
{ { 0x1810, 0x181E,      0,      0 }, 2, 0x01, 0, "", 0, 0, "Baseball"          }, //  6 HS_BASEBALL (home, visitors)
{ { 0x1831, 0x1839,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Basketball"        }, //  7 HS_BASKETBA (p1, p2)
// Basketball might be less than 4 digits but is at least 1 digit
{ { 0x1814, 0x1819,      0,      0 }, 3, 0x01, 0, "", 0, 0, "Boxing"            }, //  8 HS_BOXING   (p1, p2)
{ { 0x1811, 0x1816, 0x1800, 0x180B }, 4, 0x01, 0, "", 0, 0, "Breakaway"         }, //  9 HS_BREAKAWA (games 1..4 normal, games 1..4 high, games 5..16 p1, games 5..16 p2)
{ { 0x1800, 0x180E, 0x1860, 0x186E }, 2, 0x01, 0, "", 0, 0, "Capture"           }, // 10 HS_CAPTURE  (p1, p2, p1 previous, p2 previous)
{ { 0x1800, 0x1809,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Cat Trax"          }, // 11 HS_CATTRAX  (normal, high)
{ { 0x1805, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Circus"            }, // 12 HS_CIRCUS   (p1, p2)
// Capture has 6 more previous scores that we don't handle
{ { 0x1826, 0x1856, 0x1896,      0 }, 5, 0x01, 0, "", 0, 0, "Crazy Climber"     }, // 13 HS_CRAZYCLI (normal, normal, high)
{ { 0x1810, 0x1819,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Crazy Gobbler"     }, // 14 HS_CRAZYGOB (normal, high)
{ { 0x1801,      0,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Doraemon"          }, // 15 HS_DORAEMON
{ { 0x1801, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Dr. Slump"         }, // 16 HS_DRSLUMP  (normal, high)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Escape"            }, // 17 HS_ESCAPE   (normal, high)
{ { 0x18CB,      0,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Frogger"           }, // 18 HS_FROGGER
{ { 0x1810, 0x181A,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Funky Fish"        }, // 19 HS_FUNKYFIS (high, normal)
{ { 0x1800, 0x180A,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Gundam"            }, // 20 HS_GUNDAM   (normal, high)
{ { 0x1810, 0x181B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Hobo"              }, // 21 HS_HOBO     (normal, high)
{ { 0x1802,      0,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Journey"           }, // 22 HS_JOURNEY
{ { 0x1801, 0x180B,      0,      0 }, 4, 0x01, 0, "", 0, 0, "JTron"             }, // 23 HS_JTRON    (high, normal)
{ { 0x1810, 0x181B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Jump Bug"          }, // 24 HS_JUMPBUG  (normal, high)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Jungler"           }, // 25 HS_JUNGLER  (normal, high)
{ { 0x1800, 0x1807,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Kotonoha Tower"    }, // 26 HS_KOTONOHA (high, normal)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Macross"           }, // 27 HS_MACROSS  (normal, high)
{ { 0x1801, 0x180A,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Missile War"       }, // 28 HS_MISSILW  (normal, high)
// Missile War might be less (or more) than 6 digits but is at least 4 digits
{ { 0x1AC1, 0x1ACC,      0,      0 }, 2, 0x01, 0, "", 0, 0, "Monaco Grand Prix" }, // 29 HS_MONACO   (p1, p2)
{ { 0x1800, 0x1809,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Nibblemen"         }, // 30 HS_NIBBLEME (normal, high)
{ { 0x1819, 0x188B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Parashooter"       }, // 31 HS_PARASHOO (normal, high)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Pleiades"          }, // 32 HS_PLEIADES (normal, high)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "R2D Tank"          }, // 33 HS_R2DTANK  (normal, high)
{ { 0x1802, 0x1809,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Red Clash"         }, // 34 HS_REDCLASH (normal, high)
{ { 0x1800, 0x180B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Robot Killer"      }, // 35 HS_ROBOTKIL (normal, high)
{ { 0x1801, 0x1807,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Route 16"          }, // 36 HS_ROUTE16  (normal, high)
{ { 0x1812, 0x181C,      0,      0 }, 2, 0x01, 0, "", 0, 0, "Soccer"            }, // 37 HS_2DSOCCER (p1, p2)
{ { 0x1800, 0x180A,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Space Attack"      }, // 38 HS_SATTACK  (normal, high)
{ { 0x1806,      0,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Space Buster"      }, // 39 HS_SBUSTER
{ { 0x180A, 0x1879,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Space Mission"     }, // 40 HS_SMISSION (normal, normal)
{ { 0x1800, 0x180C,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Space Raiders"     }, // 41 HS_SRAIDERS (normal, high)
{ { 0x1800, 0x180C,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Space Squadron"    }, // 42 HS_SSQUADRO (normal, high)
{ { 0x1AB0, 0x1ABC,      0,      0 }, 4, 0x01, 0, "", 0, 0, "Space Vultures"    }, // 43 HS_SVULTURE (normal, high)
{ { 0x1810, 0x181B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Spiders"           }, // 44 HS_SPIDERS  (normal, high)
{ { 0x1807,      0,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Super Bug 1"       }, // 45 HS_SUPERBU1 (normal, high)
// Super Bug might be more than 6 digits
{ { 0x1807,      0,      0,      0 }, 6, 0x01, 0, "", 0, 0, "Super Bug 2"       }, // 46 HS_SUPERBU2 (normal, high)
{ { 0x1800, 0x180A,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Tanks a Lot"       }, // 47 HS_TANKSALO (normal, high)
{ { 0x1A07, 0x1A08,      0,      0 }, 4, 0x10, 0, "", 0, 0, "Tetris (Austrian)" }, // 48 HS_TETRISAT (p1, p2)
{ { 0x1A2B,      0,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Tetris (Japanese)" }, // 49 HS_TETRISJP
{ { 0x1810, 0x181B,      0,      0 }, 5, 0x01, 0, "", 0, 0, "The End"           }, // 50 HS_THEEND   (normal, high)
{ { 0x1800, 0x180A,      0,      0 }, 5, 0x01, 0, "", 0, 0, "Turtles/Turpin"    }, // 51 HS_TURTLES  (normal, high)
// coin-ops
{ { 0x1B81, 0x1A61, 0x1921,      0 }, 5,  -32, 0, "", 0, 0, NULL                }, // 52 Astro Wank (p1, high, p2)
{ { 0x1B81, 0x1A41, 0x1901,      0 }, 5,  -32, 0, "", 0, 0, NULL                }, // 53 Galaxia (p1, high, p2)
{ { 0x1841, 0x1852, 0x1858,      0 }, 5, 0x01, 0, "", 0, 0, NULL                }, // 54 Laser Battle (p1, high, p2)
{ { 0x1841, 0x1852, 0x1858,      0 }, 5, 0x01, 0, "", 0, 0, NULL                }, // 55 Lesbian (p1, high, p2)
{ { 0x1843, 0x1850, 0x185D,      0 }, 6, 0x01, 0, "", 0, 0, NULL                }, // 56 Malzak 1 (p1, high, p2)
{ { 0x1843, 0x1850, 0x185D,      0 }, 6, 0x01, 0, "", 0, 0, NULL                }, // 57 Malzak 2 (p1, high, p2)
// Pong
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 58 Practice (AY-3-8550)
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 59 Rifle #1
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 60 Rifle #2
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 61 Practice (AY-3-8600)
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 62 Basketball Practice
{ {      0,      0,      0,      0 }, 2, 0x01, 0, "", 0, 0, NULL                }, // 63 1-Player Target
};
/* HS_#?_POS must accord with the above table!
Unsupported:
{ 0x1854, 0x18C4, 0x1848, 0x18B8, 3, 0x01 }, // 3D Bowling (p1, p2, p1 previous, p2 previous)
3D Bowling has 2 more previous scores that we don't handle
unfortunately, 3D Bowling also uses $185x for other purposes
{ 0x18B3, 0x18BB,      0,      0, 2, 0x01 }, // Auto Race (p1, p2)
 Auto Race (each 2-player game is "first to 20")
 Battle
*Blackjack/Poker
 Brain Quiz (probably tiles are used for other purposes)
 Combat (each game is "first to 20")
 Dictionary
 Golf (but good scores are low)
*Grand Slam Tennis (but remember 0s are Os)
*Horse Racing
 Ocean Battle
 Star Chess
* = might be supportable */

EXPORT TEXT asciiname_short[259][3 + 1] =
{   "NUL", // $00 NULl
    "SOH", // $01 Start Of Heading
    "STX", // $02 Start of TeXt
    "ETX", // $03 End of TeXt
    "EOT", // $04 End Of Transmission
    "ENQ", // $05 ENQuiry
    "ACK", // $06 ACKnowledge
    "BEL", // $07 BELl
    "BS",  // $08 BackSpace
    "HT",  // $09 Horizontal Tab
    "LF",  // $0A Line Feed
    "VT",  // $0B Vertical Tab
    "ZFF", // $0C Form Feed (normally FF but that can cause confusion with $FF)
    "CR",  // $0D Carriage Return
    "SO",  // $0E Shift Out
    "SI",  // $0F Shift In
    "DLE", // $10 Data Link Escape
    "DC1", // $11 Device Control 1 (tape reader enabled)
    "DC2", // $12 Device Control 2 (tape punch enabled)
    "DC3", // $13 Device Control 3 (tape reader disabled)
    "DC4", // $14 Device Control 4 (tape punch disabled)
    "NAK", // $15 Negative AcKnowledge
    "SYN", // $16 SYNchonous idle
    "ETB", // $17 End of Transmission Block
    "CAN", // $18 CANcel
    "EM",  // $19 End of Medium
    "SUB", // $1A SUBstitute
    "ESC", // $1B ESCape
    "FS",  // $1C File Separator
    "GS",  // $1D Group Separator
    "RS",  // $1E Record Separator
    "US"   // $1F Unit Separator
// $20+ are initialized in engine_setup()
};

// MODULE STRUCTURES------------------------------------------------------

EXPORT struct IdealStruct idealfreq_ntsc[256] = {
{HZ_REST, "rest",NOTE_REST,MIDI_REST}, // $00
{ HZ_B7 , "B7" , NOTE_B7 , MIDI_B7  }, // $01
{ HZ_E7 , "E7" , NOTE_E7 , MIDI_E7  }, // $02
{ HZ_B6 , "B6" , NOTE_B6 , MIDI_B6  }, // $03
{ HZ_G6 , "G6" , NOTE_G6 , MIDI_G6  }, // $04
{ HZ_E6 , "E6" , NOTE_E6 , MIDI_E6  }, // $05
{ HZ_CS6, "C#6", NOTE_CS6, MIDI_CS6 }, // $06
{ HZ_B5 , "B5" , NOTE_B5 , MIDI_B5  }, // $07
{ HZ_A5 , "A5" , NOTE_A5 , MIDI_A5  }, // $08
{ HZ_G5 , "G5" , NOTE_G5 , MIDI_G5  }, // $09
{ HZ_F5 , "F5" , NOTE_F5 , MIDI_F5  }, // $0A
{ HZ_E5 , "E5" , NOTE_E5 , MIDI_E5  }, // $0B
{ HZ_DS5, "D#5", NOTE_DS5, MIDI_DS5 }, // $0C
{ HZ_CS5, "C#5", NOTE_CS5, MIDI_CS5 }, // $0D
{ HZ_C5 , "C5" , NOTE_C5 , MIDI_C5  }, // $0E
{ HZ_B4 , "B4" , NOTE_B4 , MIDI_B4  }, // $0F
{ HZ_AS4, "A#4", NOTE_AS4, MIDI_AS4 }, // $10
{ HZ_A4 , "A4" , NOTE_A4 , MIDI_A4  }, // $11
{ HZ_GS4, "G#4", NOTE_GS4, MIDI_GS4 }, // $12
{ HZ_G4 , "G4" , NOTE_G4 , MIDI_G4  }, // $13
{ HZ_FS4, "F#4", NOTE_FS4, MIDI_FS4 }, // $14
{ HZ_F4 , "F4" , NOTE_F4 , MIDI_F4  }, // $15
{ HZ_F4 , "f4" , NOTE_F4 , MIDI_F4  }, // $16
{ HZ_E4 , "E4" , NOTE_E4 , MIDI_E4  }, // $17
{ HZ_DS4, "D#4", NOTE_DS4, MIDI_DS4 }, // $18 e4 for Interton/Elektor
{ HZ_D4 , "d4" , NOTE_D4 , MIDI_D4  }, // $19 Super Bug expects this. d#4 for Interton/Elektor
{ HZ_D4 , "D4" , NOTE_D4 , MIDI_D4  }, // $1A
{ HZ_CS4, "C#4", NOTE_CS4, MIDI_CS4 }, // $1B d4 for Interton/Elektor
{ HZ_CS4, "c#4", NOTE_CS4, MIDI_CS4 }, // $1C Alien Invaders expects this
{ HZ_C4 , "C4" , NOTE_C4 , MIDI_C4  }, // $1D middle C
{ HZ_B3 , "b3" , NOTE_B3 , MIDI_B3  }, // $1E
{ HZ_B3 , "B3" , NOTE_B3 , MIDI_B3  }, // $1F
{ HZ_AS3, "a#3", NOTE_AS3, MIDI_AS3 }, // $20
{ HZ_AS3, "A#3", NOTE_AS3, MIDI_AS3 }, // $21
{ HZ_A3 , "a3" , NOTE_A3 , MIDI_A3  }, // $22
{ HZ_A3 , "A3" , NOTE_A3 , MIDI_A3  }, // $23
{ HZ_GS3, "g#3", NOTE_GS3, MIDI_GS3 }, // $24
{ HZ_GS3, "G#3", NOTE_GS3, MIDI_GS3 }, // $25
{ HZ_GS3, "g#3", NOTE_GS3, MIDI_GS3 }, // $26 Super Bug expects this?
{ HZ_G3 , "G3" , NOTE_G3 , MIDI_G3  }, // $27
{ HZ_G3 , "g3" , NOTE_G3 , MIDI_G3  }, // $28 American Football expects this. f#3 for Interton/Elektor
{ HZ_FS3, "f#3", NOTE_FS3, MIDI_FS3 }, // $29
{ HZ_FS3, "F#3", NOTE_FS3, MIDI_FS3 }, // $2A
{ HZ_F3 , "f3" , NOTE_F3 , MIDI_F3  }, // $2B
{ HZ_F3 , "F3" , NOTE_F3 , MIDI_F3  }, // $2C
{ HZ_F3 , "f3" , NOTE_F3 , MIDI_F3  }, // $2D
{ HZ_E3 , "e3" , NOTE_E3 , MIDI_E3  }, // $2E
{ HZ_E3 , "E3" , NOTE_E3 , MIDI_E3  }, // $2F
{ HZ_DS3, "d#3", NOTE_DS3, MIDI_DS3 }, // $30 arguable
{ HZ_DS3, "D#3", NOTE_DS3, MIDI_DS3 }, // $31
{ HZ_DS3, "d#3", NOTE_DS3, MIDI_DS3 }, // $32
{ HZ_D3 , "d3" , NOTE_D3 , MIDI_D3  }, // $33
{ HZ_D3 , "d3" , NOTE_D3 , MIDI_D3  }, // $34
{ HZ_D3 , "D3" , NOTE_D3 , MIDI_D3  }, // $35
{ HZ_D3 , "d3" , NOTE_D3 , MIDI_D3  }, // $36 arguable
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $37
{ HZ_CS3, "C#3", NOTE_CS3, MIDI_CS3 }, // $38
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $39 arguable
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $3A Super Bug expects this
{ HZ_C3 , "C3" , NOTE_C3 , MIDI_C3  }, // $3B
{ HZ_C3 , "c3" , NOTE_C3 , MIDI_C3  }, // $3C
{ HZ_C3 , "c3" , NOTE_C3 , MIDI_C3  }, // $3D
{ HZ_B2 , "b2" , NOTE_B2 , MIDI_B2  }, // $3E
{ HZ_B2 , "B2" , NOTE_B2 , MIDI_B2  }, // $3F
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $40 arguable
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $41
{ HZ_AS2, "A#2", NOTE_AS2, MIDI_AS2 }, // $42
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $43
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $44 arguable
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $45
{ HZ_A2 , "A2" , NOTE_A2 , MIDI_A2  }, // $46
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $47
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $48
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $49
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $4A
{ HZ_GS2, "G#2", NOTE_GS2, MIDI_GS2 }, // $4B
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $4C
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $4D
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $4E
{ HZ_G2 , "G2" , NOTE_G2 , MIDI_G2  }, // $4F
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $50
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $51
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $52 American Football expects this
{ HZ_FS2, "f#2", NOTE_FS2, MIDI_FS2 }, // $53
{ HZ_FS2, "F#2", NOTE_FS2, MIDI_FS2 }, // $54
{ HZ_FS2, "f#2", NOTE_FS2, MIDI_FS2 }, // $55
{ HZ_FS2, "f#2", NOTE_FS2, MIDI_FS2 }, // $56 arguable
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $57
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $58
{ HZ_F2 , "F2" , NOTE_F2 , MIDI_F2  }, // $59
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $5A
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $5B
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5C arguable
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5D
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5E
{ HZ_E2 , "E2" , NOTE_E2 , MIDI_E2  }, // $5F
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $60
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $61
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $62
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $63
{ HZ_DS2, "D#2", NOTE_DS2, MIDI_DS2 }, // $64
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $65
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $66
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $67
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $68
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $69
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6A
{ HZ_D2 , "D2" , NOTE_D2 , MIDI_D2  }, // $6B
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6C
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6D
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $6E
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $6F
{ HZ_CS2, "C#2", NOTE_CS2, MIDI_CS2 }, // $70
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $71
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $72
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $73
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $74
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $75
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $76
{ HZ_C2 , "C2" , NOTE_C2 , MIDI_C2  }, // $77
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $78
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $79
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $7A
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7B
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7C
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7D
{ HZ_B1 , "B1" , NOTE_B1 , MIDI_B1  }, // $7E
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7F
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $80
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $81 arguable
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $82
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $83
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $84
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $85
{ HZ_AS1, "A#1", NOTE_AS1, MIDI_AS1 }, // $86
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $87
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $88
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $89
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8A arguable
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8B
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8C
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8D
{ HZ_A1 , "A1" , NOTE_A1 , MIDI_A1  }, // $8E
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8F
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $90
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $91
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $92
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $93
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $94
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $95
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $96
{ HZ_GS1, "G#1", NOTE_GS1, MIDI_GS1 }, // $97
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $98
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $99
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $9A
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9B arguable
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9C
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9D
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9E
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9F
{ HZ_G1 , "G1" , NOTE_G1 , MIDI_G1  }, // $A0
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A1
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A2
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A3
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A4 arguable
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A5
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A6
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A7
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A8
{ HZ_FS1, "F#1", NOTE_FS1, MIDI_FS1 }, // $A9
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AA
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AB
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AC
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AD
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $AE arguable
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $AF
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B0
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B1
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B2
{ HZ_F1 , "F1" , NOTE_F1 , MIDI_F1  }, // $B3
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B4
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B5
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B6
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B7
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B8
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $B9
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BA
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BB
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BC
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BD
{ HZ_E1 , "E1" , NOTE_E1 , MIDI_E1  }, // $BE
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BF
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C0
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C1
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C2
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C3
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C4
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C5
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C6
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C7
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C8
{ HZ_DS1, "D#1", NOTE_DS1, MIDI_DS1 }, // $C9
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CA
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CB
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CC
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CD
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CE
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CF
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D0
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D1
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D2
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D3
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D4
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D5
{ HZ_D1 , "D1" , NOTE_D1 , MIDI_D1  }, // $D6
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D7
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D8
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D9
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $DA
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $DB
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $DC arguable
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DD
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DE
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DF
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E0
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E1
{ HZ_CS1, "C#1", NOTE_CS1, MIDI_CS1 }, // $E2
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E3
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E4
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E5
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E6
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E7
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E8
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E9 arguable
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EA
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EB
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EC
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $ED
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EE
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EF
{ HZ_C1 , "C1" , NOTE_C1 , MIDI_C1  }, // $F0
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F1
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F2
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F3
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F4
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F5
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F6
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F7 arguable
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F8
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F9
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FA
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FB
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FC
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FD
{ HZ_B0 , "B0" , NOTE_B0 , MIDI_B0  }, // $FE
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FF
}, idealfreq_pal[256] = {
{HZ_REST, "rest",NOTE_REST,MIDI_REST}, // $00
{ HZ_B7 , "B7" , NOTE_B7 , MIDI_B7  }, // $01
{ HZ_E7 , "E7" , NOTE_E7 , MIDI_E7  }, // $02
{ HZ_B6 , "B6" , NOTE_B6 , MIDI_B6  }, // $03
{ HZ_G6 , "G6" , NOTE_G6 , MIDI_G6  }, // $04
{ HZ_E6 , "E6" , NOTE_E6 , MIDI_E6  }, // $05
{ HZ_CS6, "C#6", NOTE_CS6, MIDI_CS6 }, // $06
{ HZ_B5 , "B5" , NOTE_B5 , MIDI_B5  }, // $07
{ HZ_A5 , "A5" , NOTE_A5 , MIDI_A5  }, // $08
{ HZ_G5 , "G5" , NOTE_G5 , MIDI_G5  }, // $09
{ HZ_F5 , "F5" , NOTE_F5 , MIDI_F5  }, // $0A
{ HZ_E5 , "E5" , NOTE_E5 , MIDI_E5  }, // $0B
{ HZ_DS5, "D#5", NOTE_DS5, MIDI_DS5 }, // $0C
{ HZ_CS5, "C#5", NOTE_CS5, MIDI_CS5 }, // $0D
{ HZ_C5 , "C5" , NOTE_C5 , MIDI_C5  }, // $0E
{ HZ_B4 , "B4" , NOTE_B4 , MIDI_B4  }, // $0F
{ HZ_AS4, "A#4", NOTE_AS4, MIDI_AS4 }, // $10
{ HZ_A4 , "A4" , NOTE_A4 , MIDI_A4  }, // $11
{ HZ_GS4, "G#4", NOTE_GS4, MIDI_GS4 }, // $12
{ HZ_G4 , "G4" , NOTE_G4 , MIDI_G4  }, // $13
{ HZ_FS4, "F#4", NOTE_FS4, MIDI_FS4 }, // $14
{ HZ_F4 , "F4" , NOTE_F4 , MIDI_F4  }, // $15
{ HZ_E4 , "e4" , NOTE_E4 , MIDI_E4  }, // $16 borderline
{ HZ_E4 , "E4" , NOTE_E4 , MIDI_E4  }, // $17
{ HZ_DS4, "D#4", NOTE_DS4, MIDI_DS4 }, // $18 e4 for Interton/Elektor
{ HZ_D4 , "d4" , NOTE_D4 , MIDI_D4  }, // $19 Super Bug expects this. d#4 for Interton/Elektor
{ HZ_D4 , "D4" , NOTE_D4 , MIDI_D4  }, // $1A
{ HZ_CS4, "C#4", NOTE_CS4, MIDI_CS4 }, // $1B d4 for Interton/Elektor
{ HZ_CS4, "c#4", NOTE_CS4, MIDI_CS4 }, // $1C Alien Invaders expects this
{ HZ_C4 , "C4" , NOTE_C4 , MIDI_C4  }, // $1D middle C
{ HZ_B3 , "b3" , NOTE_B3 , MIDI_B3  }, // $1E borderline
{ HZ_B3 , "B3" , NOTE_B3 , MIDI_B3  }, // $1F
{ HZ_AS3, "a#3", NOTE_AS3, MIDI_AS3 }, // $20 borderline
{ HZ_AS3, "A#3", NOTE_AS3, MIDI_AS3 }, // $21
{ HZ_A3 , "a3" , NOTE_A3 , MIDI_A3  }, // $22 borderline
{ HZ_A3 , "A3" , NOTE_A3 , MIDI_A3  }, // $23
{ HZ_GS3, "g#3", NOTE_GS3, MIDI_GS3 }, // $24 borderline
{ HZ_GS3, "G#3", NOTE_GS3, MIDI_GS3 }, // $25
{ HZ_GS3, "g#3", NOTE_GS3, MIDI_GS3 }, // $26 borderline
{ HZ_G3 , "G3" , NOTE_G3 , MIDI_G3  }, // $27
{ HZ_G3 , "g3" , NOTE_G3 , MIDI_G3  }, // $28 American Football expects this. f#3 for Interton/Elektor
{ HZ_FS3, "F#3", NOTE_FS3, MIDI_FS3 }, // $29
{ HZ_FS3, "f#3", NOTE_FS3, MIDI_FS3 }, // $2A
{ HZ_F3 , "f3" , NOTE_F3 , MIDI_F3  }, // $2B
{ HZ_F3 , "F3" , NOTE_F3 , MIDI_F3  }, // $2C
{ HZ_F3 , "f3" , NOTE_F3 , MIDI_F3  }, // $2D borderline
{ HZ_E3 , "E3" , NOTE_E3 , MIDI_E3  }, // $2E
{ HZ_E3 , "e3" , NOTE_E3 , MIDI_E3  }, // $2F
{ HZ_DS3, "d#3", NOTE_DS3, MIDI_DS3 }, // $30
{ HZ_DS3, "D#3", NOTE_DS3, MIDI_DS3 }, // $31
{ HZ_DS3, "d#3", NOTE_DS3, MIDI_DS3 }, // $32
{ HZ_D3 , "d3" , NOTE_D3 , MIDI_D3  }, // $33
{ HZ_D3 , "D3" , NOTE_D3 , MIDI_D3  }, // $34
{ HZ_D3 , "d3" , NOTE_D3 , MIDI_D3  }, // $35
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $36
{ HZ_CS3, "C#3", NOTE_CS3, MIDI_CS3 }, // $37
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $38
{ HZ_CS3, "c#3", NOTE_CS3, MIDI_CS3 }, // $39 borderline
{ HZ_C3 , "c3" , NOTE_C3 , MIDI_C3  }, // $3A
{ HZ_C3 , "C3" , NOTE_C3 , MIDI_C3  }, // $3B
{ HZ_C3 , "c3" , NOTE_C3 , MIDI_C3  }, // $3C
{ HZ_C3 , "c3" , NOTE_C3 , MIDI_C3  }, // $3D borderline
{ HZ_B2 , "b2" , NOTE_B2 , MIDI_B2  }, // $3E
{ HZ_B2 , "B2" , NOTE_B2 , MIDI_B2  }, // $3F
{ HZ_B2 , "b2" , NOTE_B2 , MIDI_B2  }, // $40
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $41
{ HZ_AS2, "A#2", NOTE_AS2, MIDI_AS2 }, // $42
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $43
{ HZ_AS2, "a#2", NOTE_AS2, MIDI_AS2 }, // $44 American Football expects this
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $45
{ HZ_A2 , "A2" , NOTE_A2 , MIDI_A2  }, // $46
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $47
{ HZ_A2 , "a2" , NOTE_A2 , MIDI_A2  }, // $48 American Football expects this
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $49
{ HZ_GS2, "G#2", NOTE_GS2, MIDI_GS2 }, // $4A
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $4B
{ HZ_GS2, "g#2", NOTE_GS2, MIDI_GS2 }, // $4C
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $4D
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $4E
{ HZ_G2 , "G2" , NOTE_G2 , MIDI_G2  }, // $4F
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $50
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $51
{ HZ_G2 , "g2" , NOTE_G2 , MIDI_G2  }, // $52 American Football expects this
{ HZ_FS2, "F#2", NOTE_FS2, MIDI_FS2 }, // $53
{ HZ_FS2, "f#2", NOTE_FS2, MIDI_FS2 }, // $54
{ HZ_FS2, "f#2", NOTE_FS2, MIDI_FS2 }, // $55
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $56
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $57
{ HZ_F2 , "F2" , NOTE_F2 , MIDI_F2  }, // $58
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $59
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $5A
{ HZ_F2 , "f2" , NOTE_F2 , MIDI_F2  }, // $5B borderline
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5C
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5D
{ HZ_E2 , "E2" , NOTE_E2 , MIDI_E2  }, // $5E
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $5F
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $60
{ HZ_E2 , "e2" , NOTE_E2 , MIDI_E2  }, // $61 borderline
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $62
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $63
{ HZ_DS2, "D#2", NOTE_DS2, MIDI_DS2 }, // $64
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $65
{ HZ_DS2, "d#2", NOTE_DS2, MIDI_DS2 }, // $66
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $67
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $68
{ HZ_D2 , "D2" , NOTE_D2 , MIDI_D2  }, // $69
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6A
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6B
{ HZ_D2 , "d2" , NOTE_D2 , MIDI_D2  }, // $6C
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $6D
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $6E
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $6F
{ HZ_CS2, "C#2", NOTE_CS2, MIDI_CS2 }, // $70
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $71
{ HZ_CS2, "c#2", NOTE_CS2, MIDI_CS2 }, // $72
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $73 borderline
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $74
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $75
{ HZ_C2 , "C2" , NOTE_C2 , MIDI_C2  }, // $76
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $77
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $78
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $79
{ HZ_C2 , "c2" , NOTE_C2 , MIDI_C2  }, // $7A borderline
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7B
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7C
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7D
{ HZ_B1 , "B1" , NOTE_B1 , MIDI_B1  }, // $7E
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $7F
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $80
{ HZ_B1 , "b1" , NOTE_B1 , MIDI_B1  }, // $81
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $82
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $83
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $84
{ HZ_AS1, "A#1", NOTE_AS1, MIDI_AS1 }, // $85
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $86
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $87
{ HZ_AS1, "a#1", NOTE_AS1, MIDI_AS1 }, // $88
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $89 borderline
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8A
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8B
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8C
{ HZ_A1 , "A1" , NOTE_A1 , MIDI_A1  }, // $8D
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8E
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $8F
{ HZ_A1 , "a1" , NOTE_A1 , MIDI_A1  }, // $90
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $91 borderline
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $92
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $93
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $94
{ HZ_GS1, "G#1", NOTE_GS1, MIDI_GS1 }, // $95
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $96
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $97
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $98
{ HZ_GS1, "g#1", NOTE_GS1, MIDI_GS1 }, // $99
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9A
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9B
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9C
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9D
{ HZ_G1 , "G1" , NOTE_G1 , MIDI_G1  }, // $9E
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $9F
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A0
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A1
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A2
{ HZ_G1 , "g1" , NOTE_G1 , MIDI_G1  }, // $A3 borderline
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A4
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A5
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A6
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A7
{ HZ_FS1, "F#1", NOTE_FS1, MIDI_FS1 }, // $A8
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $A9
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AA
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AB
{ HZ_FS1, "f#1", NOTE_FS1, MIDI_FS1 }, // $AC
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $AD borderline
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $AE
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $AF
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B0
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B1
{ HZ_F1 , "F1" , NOTE_F1 , MIDI_F1  }, // $B2
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B3
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B4
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B5
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B6
{ HZ_F1 , "f1" , NOTE_F1 , MIDI_F1  }, // $B7
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $B8
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $B9
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BA
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BB
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BC
{ HZ_E1 , "E1" , NOTE_E1 , MIDI_E1  }, // $BD
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BE
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $BF
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C0
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C1
{ HZ_E1 , "e1" , NOTE_E1 , MIDI_E1  }, // $C2
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C3
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C4
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C5
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C6
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C7
{ HZ_DS1, "D#1", NOTE_DS1, MIDI_DS1 }, // $C8
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $C9
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CA
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CB
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CC
{ HZ_DS1, "d#1", NOTE_DS1, MIDI_DS1 }, // $CD
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $CE borderline
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $CF
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D0
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D1
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D2
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D3
{ HZ_D1 , "D1" , NOTE_D1 , MIDI_D1  }, // $D4
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D5
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D6
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D7
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D8
{ HZ_D1 , "d1" , NOTE_D1 , MIDI_D1  }, // $D9
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DA borderline
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DB
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DB
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DC
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DE
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $DF
{ HZ_CS1, "C#1", NOTE_CS1, MIDI_CS1 }, // $E0
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E1
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E2
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E3
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E4
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E5
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E6
{ HZ_CS1, "c#1", NOTE_CS1, MIDI_CS1 }, // $E7 borderline
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $E8
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $E9
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EA
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EB
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EC
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $ED
{ HZ_C1 , "C1" , NOTE_C1 , MIDI_C1  }, // $EE
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $EF
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F0
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F1
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F2
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F3
{ HZ_C1 , "c1" , NOTE_C1 , MIDI_C1  }, // $F4
{ HZ_B0 , "b0" , NOTE_B0 , NOTE_B0  }, // $F5 borderline
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F6
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F7
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F8
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $F9
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FA
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FB
{ HZ_B0 , "B0" , NOTE_B0 , MIDI_B0  }, // $FC
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FD
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FE
{ HZ_B0 , "b0" , NOTE_B0 , MIDI_B0  }, // $FF
};

MODULE const ULONG crc64_table_h[256] =
{
0x00000000,0x42F0E1EB,0x85E1C3D7,0xC711223C,
0x49336645,0x0BC387AE,0xCCD2A592,0x8E224479,
0x9266CC8A,0xD0962D61,0x17870F5D,0x5577EEB6,
0xDB55AACF,0x99A54B24,0x5EB46918,0x1C4488F3,
0x663D78FF,0x24CD9914,0xE3DCBB28,0xA12C5AC3,
0x2F0E1EBA,0x6DFEFF51,0xAAEFDD6D,0xE81F3C86,
0xF45BB475,0xB6AB559E,0x71BA77A2,0x334A9649,
0xBD68D230,0xFF9833DB,0x388911E7,0x7A79F00C,
0xCC7AF1FF,0x8E8A1014,0x499B3228,0x0B6BD3C3,
0x854997BA,0xC7B97651,0x00A8546D,0x4258B586,
0x5E1C3D75,0x1CECDC9E,0xDBFDFEA2,0x990D1F49,
0x172F5B30,0x55DFBADB,0x92CE98E7,0xD03E790C,
0xAA478900,0xE8B768EB,0x2FA64AD7,0x6D56AB3C,
0xE374EF45,0xA1840EAE,0x66952C92,0x2465CD79,
0x3821458A,0x7AD1A461,0xBDC0865D,0xFF3067B6,
0x711223CF,0x33E2C224,0xF4F3E018,0xB60301F3,
0xDA050215,0x98F5E3FE,0x5FE4C1C2,0x1D142029,
0x93366450,0xD1C685BB,0x16D7A787,0x5427466C,
0x4863CE9F,0x0A932F74,0xCD820D48,0x8F72ECA3,
0x0150A8DA,0x43A04931,0x84B16B0D,0xC6418AE6,
0xBC387AEA,0xFEC89B01,0x39D9B93D,0x7B2958D6,
0xF50B1CAF,0xB7FBFD44,0x70EADF78,0x321A3E93,
0x2E5EB660,0x6CAE578B,0xABBF75B7,0xE94F945C,
0x676DD025,0x259D31CE,0xE28C13F2,0xA07CF219,
0x167FF3EA,0x548F1201,0x939E303D,0xD16ED1D6,
0x5F4C95AF,0x1DBC7444,0xDAAD5678,0x985DB793,
0x84193F60,0xC6E9DE8B,0x01F8FCB7,0x43081D5C,
0xCD2A5925,0x8FDAB8CE,0x48CB9AF2,0x0A3B7B19,
0x70428B15,0x32B26AFE,0xF5A348C2,0xB753A929,
0x3971ED50,0x7B810CBB,0xBC902E87,0xFE60CF6C,
0xE224479F,0xA0D4A674,0x67C58448,0x253565A3,
0xAB1721DA,0xE9E7C031,0x2EF6E20D,0x6C0603E6,
0xF6FAE5C0,0xB40A042B,0x731B2617,0x31EBC7FC,
0xBFC98385,0xFD39626E,0x3A284052,0x78D8A1B9,
0x649C294A,0x266CC8A1,0xE17DEA9D,0xA38D0B76,
0x2DAF4F0F,0x6F5FAEE4,0xA84E8CD8,0xEABE6D33,
0x90C79D3F,0xD2377CD4,0x15265EE8,0x57D6BF03,
0xD9F4FB7A,0x9B041A91,0x5C1538AD,0x1EE5D946,
0x02A151B5,0x4051B05E,0x87409262,0xC5B07389,
0x4B9237F0,0x0962D61B,0xCE73F427,0x8C8315CC,
0x3A80143F,0x7870F5D4,0xBF61D7E8,0xFD913603,
0x73B3727A,0x31439391,0xF652B1AD,0xB4A25046,
0xA8E6D8B5,0xEA16395E,0x2D071B62,0x6FF7FA89,
0xE1D5BEF0,0xA3255F1B,0x64347D27,0x26C49CCC,
0x5CBD6CC0,0x1E4D8D2B,0xD95CAF17,0x9BAC4EFC,
0x158E0A85,0x577EEB6E,0x906FC952,0xD29F28B9,
0xCEDBA04A,0x8C2B41A1,0x4B3A639D,0x09CA8276,
0x87E8C60F,0xC51827E4,0x020905D8,0x40F9E433,
0x2CFFE7D5,0x6E0F063E,0xA91E2402,0xEBEEC5E9,
0x65CC8190,0x273C607B,0xE02D4247,0xA2DDA3AC,
0xBE992B5F,0xFC69CAB4,0x3B78E888,0x79880963,
0xF7AA4D1A,0xB55AACF1,0x724B8ECD,0x30BB6F26,
0x4AC29F2A,0x08327EC1,0xCF235CFD,0x8DD3BD16,
0x03F1F96F,0x41011884,0x86103AB8,0xC4E0DB53,
0xD8A453A0,0x9A54B24B,0x5D459077,0x1FB5719C,
0x919735E5,0xD367D40E,0x1476F632,0x568617D9,
0xE085162A,0xA275F7C1,0x6564D5FD,0x27943416,
0xA9B6706F,0xEB469184,0x2C57B3B8,0x6EA75253,
0x72E3DAA0,0x30133B4B,0xF7021977,0xB5F2F89C,
0x3BD0BCE5,0x79205D0E,0xBE317F32,0xFCC19ED9,
0x86B86ED5,0xC4488F3E,0x0359AD02,0x41A94CE9,
0xCF8B0890,0x8D7BE97B,0x4A6ACB47,0x089A2AAC,
0x14DEA25F,0x562E43B4,0x913F6188,0xD3CF8063,
0x5DEDC41A,0x1F1D25F1,0xD80C07CD,0x9AFCE626
}, crc64_table_l[256] = {
0x00000000,0xA9EA3693,0x53D46D26,0xFA3E5BB5,
0x0E42ECDF,0xA7A8DA4C,0x5D9681F9,0xF47CB76A,
0x1C85D9BE,0xB56FEF2D,0x4F51B498,0xE6BB820B,
0x12C73561,0xBB2D03F2,0x41135847,0xE8F96ED4,
0x90E185EF,0x390BB37C,0xC335E8C9,0x6ADFDE5A,
0x9EA36930,0x37495FA3,0xCD770416,0x649D3285,
0x8C645C51,0x258E6AC2,0xDFB03177,0x765A07E4,
0x8226B08E,0x2BCC861D,0xD1F2DDA8,0x7818EB3B,
0x21C30BDE,0x88293D4D,0x721766F8,0xDBFD506B,
0x2F81E701,0x866BD192,0x7C558A27,0xD5BFBCB4,
0x3D46D260,0x94ACE4F3,0x6E92BF46,0xC77889D5,
0x33043EBF,0x9AEE082C,0x60D05399,0xC93A650A,
0xB1228E31,0x18C8B8A2,0xE2F6E317,0x4B1CD584,
0xBF6062EE,0x168A547D,0xECB40FC8,0x455E395B,
0xADA7578F,0x044D611C,0xFE733AA9,0x57990C3A,
0xA3E5BB50,0x0A0F8DC3,0xF031D676,0x59DBE0E5,
0xEA6C212F,0x438617BC,0xB9B84C09,0x10527A9A,
0xE42ECDF0,0x4DC4FB63,0xB7FAA0D6,0x1E109645,
0xF6E9F891,0x5F03CE02,0xA53D95B7,0x0CD7A324,
0xF8AB144E,0x514122DD,0xAB7F7968,0x02954FFB,
0x7A8DA4C0,0xD3679253,0x2959C9E6,0x80B3FF75,
0x74CF481F,0xDD257E8C,0x271B2539,0x8EF113AA,
0x66087D7E,0xCFE24BED,0x35DC1058,0x9C3626CB,
0x684A91A1,0xC1A0A732,0x3B9EFC87,0x9274CA14,
0xCBAF2AF1,0x62451C62,0x987B47D7,0x31917144,
0xC5EDC62E,0x6C07F0BD,0x9639AB08,0x3FD39D9B,
0xD72AF34F,0x7EC0C5DC,0x84FE9E69,0x2D14A8FA,
0xD9681F90,0x70822903,0x8ABC72B6,0x23564425,
0x5B4EAF1E,0xF2A4998D,0x089AC238,0xA170F4AB,
0x550C43C1,0xFCE67552,0x06D82EE7,0xAF321874,
0x47CB76A0,0xEE214033,0x141F1B86,0xBDF52D15,
0x49899A7F,0xE063ACEC,0x1A5DF759,0xB3B7C1CA,
0x7D3274CD,0xD4D8425E,0x2EE619EB,0x870C2F78,
0x73709812,0xDA9AAE81,0x20A4F534,0x894EC3A7,
0x61B7AD73,0xC85D9BE0,0x3263C055,0x9B89F6C6,
0x6FF541AC,0xC61F773F,0x3C212C8A,0x95CB1A19,
0xEDD3F122,0x4439C7B1,0xBE079C04,0x17EDAA97,
0xE3911DFD,0x4A7B2B6E,0xB04570DB,0x19AF4648,
0xF156289C,0x58BC1E0F,0xA28245BA,0x0B687329,
0xFF14C443,0x56FEF2D0,0xACC0A965,0x052A9FF6,
0x5CF17F13,0xF51B4980,0x0F251235,0xA6CF24A6,
0x52B393CC,0xFB59A55F,0x0167FEEA,0xA88DC879,
0x4074A6AD,0xE99E903E,0x13A0CB8B,0xBA4AFD18,
0x4E364A72,0xE7DC7CE1,0x1DE22754,0xB40811C7,
0xCC10FAFC,0x65FACC6F,0x9FC497DA,0x362EA149,
0xC2521623,0x6BB820B0,0x91867B05,0x386C4D96,
0xD0952342,0x797F15D1,0x83414E64,0x2AAB78F7,
0xDED7CF9D,0x773DF90E,0x8D03A2BB,0x24E99428,
0x975E55E2,0x3EB46371,0xC48A38C4,0x6D600E57,
0x991CB93D,0x30F68FAE,0xCAC8D41B,0x6322E288,
0x8BDB8C5C,0x2231BACF,0xD80FE17A,0x71E5D7E9,
0x85996083,0x2C735610,0xD64D0DA5,0x7FA73B36,
0x07BFD00D,0xAE55E69E,0x546BBD2B,0xFD818BB8,
0x09FD3CD2,0xA0170A41,0x5A2951F4,0xF3C36767,
0x1B3A09B3,0xB2D03F20,0x48EE6495,0xE1045206,
0x1578E56C,0xBC92D3FF,0x46AC884A,0xEF46BED9,
0xB69D5E3C,0x1F7768AF,0xE549331A,0x4CA30589,
0xB8DFB2E3,0x11358470,0xEB0BDFC5,0x42E1E956,
0xAA188782,0x03F2B111,0xF9CCEAA4,0x5026DC37,
0xA45A6B5D,0x0DB05DCE,0xF78E067B,0x5E6430E8,
0x267CDBD3,0x8F96ED40,0x75A8B6F5,0xDC428066,
0x283E370C,0x81D4019F,0x7BEA5A2A,0xD2006CB9,
0x3AF9026D,0x931334FE,0x692D6F4B,0xC0C759D8,
0x34BBEEB2,0x9D51D821,0x676F8394,0xCE85B507
};

EXPORT const STRPTR coveragename[64] =
{   "------",
    "-----W",
    "----R-",
    "----RW",
    "---O--",
    "---O-W",
    "---OR-",
    "---ORW",
    "--E---",
    "--E--W",
    "--E-R-",
    "--E-RW",
    "--EO--",
    "--EO-W",
    "--EOR-",
    "--EORW",
    "-I-----",
    "-I---W",
    "-I--R-",
    "-I--RW",
    "-I-O--",
    "-I-O-W",
    "-I-OR-",
    "-I-ORW",
    "-IE---",
    "-IE--W",
    "-IE-R-",
    "-IE-RW",
    "-IEO--",
    "-IEO-W",
    "-IEOR-",
    "-IEORW",
    "A-----",
    "A----W",
    "A---R-",
    "A---RW",
    "A--O--",
    "A--O-W",
    "A--OR-",
    "A--ORW",
    "A-E---",
    "A-E--W",
    "A-E-R-",
    "A-E-RW",
    "A-EO--",
    "A-EO-W",
    "A-EOR-",
    "A-EORW",
    "AI----",
    "AI---W",
    "AI--R-",
    "AI--RW",
    "AI-O--",
    "AI-O-W",
    "AI-OR-",
    "AI-ORW",
    "AIE---",
    "AIE--W",
    "AIE-R-",
    "AIE-RW",
    "AIEO--",
    "AIEO-W",
    "AIEOR-",
    "AIEORW",
};
