// INCLUDES---------------------------------------------------------------

#ifdef AMIGA
    #include <gadgets/string.h>   // for STRINGA_TextVal
    #include "amiga.h"
    #include <dos/dostags.h>      // for SystemTags()
    #ifdef __amigaos4__
        #include <dos/obsolete.h> // for CurrentDir()
    #endif
    #include <proto/intuition.h>  // for WindowToFront()
    #include <proto/locale.h>     // for GetCatalogStr()
#endif
#ifdef WIN32
    #include "ibm.h"
    #define EXEC_TYPES_H
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#ifdef WIN32
    #include <conio.h>
#endif

#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"

// DEFINES----------------------------------------------------------------

#define MINLENGTH 2

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT       FLAG                     donecpu,
                                      rexx      = FALSE;
EXPORT       UBYTE                    watchmask;
EXPORT       TEXT                     firststring[FRIENDLYLENGTH + 1],
                                      fn_asm[   MAX_PATH      + 1],
                                      secondstring[FRIENDLYLENGTH + 1],
                                      thearg[7][MAX_PATH + 80 + 1],
                                      userinput[MAX_PATH + 80 + 1] = "";
EXPORT       STRPTR                   condstring;
EXPORT       int                      drawmode  = 0, // INTERTON/ELEKTOR/MALZAK: 0..3, ARCADIA/PIPBIN/CD2650/TWIN/PHUNSY/SELBST/ZACCARIA: 0..1
                                      friendlycolour,
                                      poketoken,
                                      tabpos;
EXPORT       struct ConditionalStruct bp[32768],
                                      wp[ALLTOKENS];

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                     multimode,
                                      tracing;
IMPORT       UBYTE                    cc,
                                      drivedata,
                                      memory[32768],
                                      psl,
                                      psu,
                                      r[7],
                                      startaddr_h,
                                      startaddr_l,
                                      reqsector,
                                      trackreg;
IMPORT       UBYTE*                   IOBuffer;
IMPORT       UWORD                    iar,
                                      mirror_r[32768],
                                      mirror_w[32768],
                                      pc,
                                      ras[8];
IMPORT       ULONG                    coverage[32768],
                                      paused,
                                      sound,
                                      usespeech,
                                      verbosedisk;
IMPORT       TEXT                     asciiname_short[259][3 + 1],
                                      diskext[100][3 + 1],
                                      diskname[100][10 + 1],
                                      file_game[MAX_PATH + 1],
                                      friendly[FRIENDLYLENGTH + 1],
                                      gtempstring[256 + 1],
                                      interpretstr[1024 + 1],
                                      netmsg_out[80 + 1],
                                      olduserinput[HISTORYLINES][MAX_PATH + 80 + 1];
IMPORT       int                      base,
                                      cd2650_biosver,
                                      cd2650_dosver,
                                      cd2650_vdu,
                                      connected,
                                      cpux, cpuy,
                                      crippled,
                                      debugdrive,
                                      disassembling,
                                      fromnum,
                                      historyline,
                                      interrupt_2650,
                                      logbios,
                                      loginefficient,
                                      log_illegal,
                                      log_interrupts,
                                      logreadwrites,
                                      log_sprites,
                                      logsubroutines,
                                      machine,
                                      memmap,
                                      n1, n2, n3, n4,
                                      nextdis,
                                      number,
                                      pausebreak,
                                      pauselog,
                                      phunsy_biosver, // needed by ISQWERTY
                                      rastn,
                                      runtointerrupt,
                                      runtoframe,
                                      runtoloopend,
                                      selbst_biosver, // needed by ISQWERTY
                                      speakable,
                                      spritemode,
                                      step,
                                      stepdir,
                                      style,
                                      supercpu,
                                      table_size_2650[256],
                                      timeunit,
                                      tolimit,
                                      tonum,
                                      trace,
                                      useguideray,
                                      userlabels,
                                      verbosity,
                                      warn,
                                      watchreads,
                                      watchwrites,
                                      whichgame;
IMPORT       char                     v_pse[9 + 1];
IMPORT const STRPTR                   coveragename[32];
IMPORT const TEXT                     arcadia_chars[64 + 1],
                                      astrowars_chars[256 + 1],
                                      cd2650_chars[128 + 1],
                                      elektor_chars1[256 + 1],
                                      galaxia_chars[128 + 1],
                                      instructor_chars1[256 + 1],
                                      lb_chars[256 + 1];
IMPORT       MEMFLAG                  memflags[ALLTOKENS];
IMPORT       struct DriveStruct       drive[DRIVES_MAX];
IMPORT       struct EquivalentStruct  equivalents[],
                                      symlabel[SYMLABELS_MAX + 1];
IMPORT       struct FlagNameStruct    flagname[CPUTIPS];
IMPORT       struct IOPortStruct      ioport[258];
IMPORT       struct MachineStruct     machines[MACHINES];
IMPORT       struct OpcodeStruct      opcodes[3][256];
IMPORT       struct SubWindowStruct   subwin[SUBWINDOWS];
IMPORT const struct KindStruct        filekind[KINDS];
IMPORT const struct KnownStruct       known[KNOWNGAMES];
IMPORT const struct MenuStruct        menuinfo1[MENUITEMS],
                                      menuinfo2[MENUOPTS];
#ifdef AMIGA
    IMPORT   int                      morphos;
    IMPORT   UWORD                    wbver;
    IMPORT   struct Catalog*          CatalogPtr;
    IMPORT   struct Gadget*           gadgets[GIDS];
    IMPORT   struct Window*           MainWindowPtr;
#endif
#ifdef WIN32
    IMPORT   int                      CatalogPtr; // APTR doesn't work
    IMPORT   HWND                     hDebugger,
                                      MainWindowPtr;
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE       TEXT                     listingbuf[(16 * KILOBYTE) + 1];
MODULE       struct DriveStruct       tempdrive;

/* MODULE STRUCTURES------------------------------------------------------

(None)

MODULE ARRAYS---------------------------------------------------------- */

MODULE const STRPTR p1dos_error[18 + 1] = {
"Unused"                                        , //  0
"errno_NoAccs: no access, wrong password"       , //  1
"errno_WrongCW: no access, wrong codeword"      , //  2
"errno_FileNF: file not found"                  , //  3
"errno_FilesOpen: too many files open"          , //  4
"errno_CRC: CRC error while reading disk"       , //  5
"errno_NotRdy: drive unit not ready"            , //  6
"errno_LostDATA: lost data reading/writing disk", //  7
"errno_RecordNF: sector not found"              , //  8
"errno_WriteP: disk is write protected"         , //  9
"errno_Seek: seek error"                        , // 10
"errno_TrkOVF: track or sector overflow"        , // 11
"errno_Exists: file already exists"             , // 12
"errno_BinFile: image file error"               , // 13
"errno_InvOp: invalid operation or command"     , // 14
"errno_NoSpace: no space left on disk"          , // 15
"errno_NoDirs: no directory space left (too many files)", // 16
"errno_TooLong: file too long"                  , // 17
"errno_TooSmall: file too small"                , // 18
}, twin_error[69 + 1] = {
"Unused"                             , //  0
"Directory read error"               , //  1
"Directory write error"              , //  2
"Command file not found"             , //  3
"Command file input error"           , //  4
"Command file busy"                  , //  5
"Device read error"                  , //  6
"Device write error or end-of-device", //  7
"Drive not specified when required"  , //  8
"Invalid drive number"               , //  9
"Overlay load failure"               , // 10
"Overlay area in use"                , // 11
"Invalid file name"                  , // 12
"Input file not found"               , // 13
"Invalid input device"               , // 14
"Invalid output device"              , // 15
"Input device assign failure"        , // 16
"Output device assign failure"       , // 17
"Device in use"                      , // 18
"Invalid channel number"             , // 19
"Channel in use"                     , // 20
"Channel assign failure"             , // 21
"Command line buffer overflow"       , // 22
"Invalid command"                    , // 23
"Job not active"                     , // 24
"Job not suspended"                  , // 25
"Job already suspended"              , // 26
"Job executing"                      , // 27
"Job under debug control"            , // 28
"PROM power failure (front panel)"   , // 29
"Invalid parameter"                  , // 30
"Parameter required"                 , // 31
"Too many parameters"                , // 32
"Bias parameter error"               , // 33
"Invalid address"                    , // 34
"Invalid start address"              , // 35
"Invalid end address"                , // 36
"Invalid go address"                 , // 37
"Unused"                             , // 38
"Invalid hex character"              , // 39
"Invalid RHEX input format"          , // 40
"Invalid breakpoint access mode"     , // 41
"Invalid register parameter"         , // 42
"Invalid data parameter"             , // 43
"Invalid trace mode parameter"       , // 44
"Invalid slave SRB address"          , // 45
"Slave halted"                       , // 46
"System area bad"                    , // 47
"Load file not found"                , // 48
"Load file assign failure"           , // 49
"File not a load module"             , // 50
"Invalid load request"               , // 51
"Invalid device"                     , // 52
"Unused"                             , // 53
"Invalid mode"                       , // 54
"Invalid memory"                     , // 55
"Invalid device address"             , // 56
"File name in use"                   , // 57
"Device assign failure"              , // 58
"Memory write error"                 , // 59
"End of media"                       , // 60
"File in use"                        , // 61
"Device not operational"             , // 62
"Directory full"                     , // 63
"Invalid diskette"                   , // 64
"Master memory parity error"         , // 65
"Slave memory parity error"          , // 66
"Unused"                             , // 67
"Debug utility routine conflict or memory wraparound", // 68
"Unused"                             , // 69
};

/* MODULE FUNCTIONS-------------------------------------------------------

(None)

CODE------------------------------------------------------------------- */

EXPORT FLAG debug_command(void)
{   TRANSIENT       int    address1, // not UWORD!
                           address2, // not UWORD!
                           address3, // not UWORD!
                           command,
                           found,
                           i, j, k,
                           length,
                           localsize,
                           numargs,
                           preferredsize,
                           result,
                           temp;
    TRANSIENT       FLAG   found2,
                           indirect,
                           ok,
                           started;
    TRANSIENT       TEXT   rowchars[16 + 1],
                           tempchar;
    TRANSIENT       UBYTE  t;
    TRANSIENT       FILE*  TheLocalHandle; // LocalHandle is a variable of winbase.h
    FAST            UBYTE  the2nd;
    FAST            ULONG  the1st;
    PERSIST         UBYTE  tempdata[5];
    PERSIST         TEXT   tempstring[MAX_PATH + 80 + 1],
                           extraarg[80 + 1];
    PERSIST         int    trainval  = OUTOFRANGE;
    PERSIST   const STRPTR wwname[3] = { "NONE", "SOME", "ALL" };

    if (userinput[0] == '*')
    {
#ifdef AMIGA
        DISCARD SystemTags
        (   (const char*) &userinput[1],
            SYS_Asynch, TRUE,
            SYS_Input,  NULL,
            SYS_Output, NULL,
        TAG_DONE);
#endif
#ifdef WIN32
        DISCARD ShellExecute(MainWindowPtr, "open", &userinput[1], NULL, NULL, SW_SHOWNORMAL);
#endif
        return FALSE;
    } elif (userinput[0] == QUOTES)
    {   if (connected == NET_SERVER || connected == NET_CLIENT)
        {   if (strlen((const char*) &userinput[1]) > 80)
            {   userinput[78] =
                userinput[79] =
                userinput[80] = '.';
                userinput[81] = EOS;
                // userinput[ 0    ] is  the quote
                // userinput[ 1..77] are the first 77 characters of the message
                // userinput[78..80] are an  ellipsis (...)
                // userinput[81    ] is  the EOS
            }
            strcpy((char*) netmsg_out, (const char*) &userinput[1]);
            zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        } else
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_ENGINE_UNAVAILABLE,
                    "Command is unavailable.\n\n"
            )   );
        }
        return FALSE;
    }

    for (i = 0; i < 7; i++)
    {   thearg[i][0] = EOS;
    }
    DISCARD sscanf((const char*) userinput, "%s %s %s %s %s %s %s", thearg[0], thearg[1], thearg[2], thearg[3], thearg[4], thearg[5], thearg[6]);

    if (thearg[0] == EOS)
    {   return FALSE;
    }

    command = -1;
    for (i = 0; i < MENUITEMS; i++)
    {   if
        (   !stricmp(thearg[0], menuinfo1[i].command_str1)
         || !stricmp(thearg[0], menuinfo1[i].command_str2)
         || !stricmp(thearg[0], menuinfo1[i].command_str3)
        )
        {   command = i;
            break; // for speed
    }   }
    if (command == -1)
    {   zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL(
                MSG_ENGINE_UNKNOWNCOMMAND,
                "Unknown command \"%s\" (\"H\" for help).\n\n"
            ),
            strupr((char*) thearg[0])
        );
        return FALSE;
    }

    if (thearg[1][0] == '?' && thearg[1][1] == EOS && thearg[2][0] == EOS)
    {   commandusage(command);
        return FALSE;
    }

    numargs = 0;
    for (i = 1; i < 7; i++)
    {   if (thearg[i][0])
        {   numargs++;
        } else
        {   break;
    }   }
    if (numargs < menuinfo1[command].minargs || numargs > menuinfo1[command].maxargs)
    {   commandusage(command);
        return FALSE;
    }

    switch (command)
    {
    case MENUITEM_SAY:
        if (sound && speakable)
        {   // we don't require usespeech
            if (strlen((const char*) &userinput[1]) > 80)
            {   userinput[81] = EOS;
            }
            if (speak((STRPTR) &userinput[strlen((const char*) thearg[0]) + 1]))
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
        }   }
        else
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_ENGINE_UNAVAILABLE,
                    "Command is unavailable.\n\n"
            )   );
            // maybe we should make it unavailable for non-speaking guests (eg. Arcadia)
        }
    acase MENUITEM_S:
        if (allowable(TRUE))
        {   if (!rexx)
            {   userinput[0] = EOS;
                historyline = -1;
#ifdef WIN32
                SendMessage(hDebugger, WM_SETTEXT, 0, (LPARAM) userinput); // to clear the "S"
#endif
#ifdef AMIGA
                SetGadgetAttrs(gadgets[GID_MA_ST4], MainWindowPtr, NULL, STRINGA_TextVal, userinput, TAG_END); // to clear the "S". This refreshes automatically
#endif
            }
            step = TRUE;
            donecpu = FALSE;
            switch (machine)
            {
            case  ARCADIA:                 do {  arcadia_anypixel(); } while (!donecpu);
            acase INTERTON: case ELEKTOR:  do {   newpvi_anypixel(); } while (!donecpu);
            acase PIPBUG:                  pipbug_one_instruction();
            acase BINBUG:                  do {   binbug_anypixel(); } while (!donecpu);
            acase INSTRUCTOR:                si50_one_instruction();
            acase TWIN:                      twin_one_instruction();
            acase CD2650:                  do {   cd2650_anypixel(); } while (!donecpu);
            acase PHUNSY:                  do {   phunsy_anypixel(); } while (!donecpu);
            acase SELBST:                  selbst_one_instruction();
            acase MIKIT:                    mikit_one_instruction();
            acase MALZAK:   case ZACCARIA: do {   oldpvi_anypixel(); } while (!donecpu);
        }   }
    acase MENUFAKE_SPR:
        if
        (   machine != ARCADIA
         && machines[machine].pvis == 0
         && machine != PONG
        )
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } else
        {   if     (!strcmp((const char*) thearg[1], "0"))
            {   spritemode = SPRITEMODE_INVISIBLE;
#ifdef WIN32
                if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } elif (!strcmp((const char*) thearg[1], "1"))
            {   spritemode = SPRITEMODE_VISIBLE;
#ifdef WIN32
                if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } elif (!strcmp((const char*) thearg[1], "2"))
            {   spritemode = SPRITEMODE_NUMBERED;
#ifdef WIN32
                if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   commandusage(command);
        }   }
    acase MENUITEM_O:
        if (allowable(TRUE))
        {   // shouldn't we resolve mirrors first?
            DISCARD number_to_friendly(iar, friendly, TRUE, 0, 15, TRUE);
            if ((memory[iar] & 0x78) == 0x38) // %x0111xxx
            {   zprintf
                (   TEXTPEN_TRACE,
                    LLL(
                        MSG_ENGINE_STEPPINGOVER,
                        "Stepping over subroutine call (%s) at %s.\n"
                    ),
                    opcodes[style][memory[iar]].name,
                    friendly
                );
                if (verbosity == VERBOSITY_MINIMUM) // ie. if we are not going to call view_next_2650()
                {   zprintf(TEXTPEN_TRACE, "\n");
                }
                memflags[(iar & PAGE) + ((iar + table_size_2650[memory[iar]]) & NONPAGE)] |= TEMPBREAKPOINT;
                emu_unpause();
            } else
            {   zprintf
                (   TEXTPEN_TRACE,
                    "%s at %s is not a subroutine call!\n\n", // localize
                    opcodes[style][memory[iar]].name,
                    friendly
                );
        }   }
    acase MENUITEM_ASM:
        if (allowable(TRUE))
        {   strcpy((char*) fn_asm, (const char*) thearg[1]);
            assemble();
        }
    acase MENUFAKE_BASE:
        if (thearg[1][0])
        {   if     (!strcmp((const char*) thearg[1],  "2") || !strcmp((const char*) thearg[1], "%"))
            {   base = BASE_BINARY;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s %s.\n\n",
                    LLL(MSG_WRITEBASE,   "Set default input base to"),
                    LLL(MSG_BINARY,      "binary")
                );
            } elif (!strcmp((const char*) thearg[1],  "8") || !strcmp((const char*) thearg[1], "@"))
            {   base = BASE_OCTAL;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s %s.\n\n",
                    LLL(MSG_WRITEBASE,   "Set default input base to"),
                    LLL(MSG_OCTAL,       "octal")
                );
            } elif (!strcmp((const char*) thearg[1], "10") || !strcmp((const char*) thearg[1], "!"))
            {   base = BASE_DECIMAL;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s %s.\n\n",
                    LLL(MSG_WRITEBASE,   "Set default input base to"),
                    LLL(MSG_DECIMAL,     "decimal")
                );
            } elif (!strcmp((const char*) thearg[1], "16") || !strcmp((const char*) thearg[1], "$"))
            {   base = BASE_HEX;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s %s.\n\n",
                    LLL(MSG_WRITEBASE,   "Set default input base to"),
                    LLL(MSG_HEXADECIMAL, "hexadecimal")
                );
            } else
            {   commandusage(command);
        }   }
        else
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                "%s ",
                LLL(MSG_READBASE, "Current default input base is")
            );
            switch (base)
            {
            case  BASE_DECIMAL: zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_DECIMAL,     "decimal"    ));
            acase BASE_HEX:     zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_HEXADECIMAL, "hexadecimal"));
            acase BASE_BINARY:  zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_BINARY,      "binary"     ));
            acase BASE_OCTAL:   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OCTAL,       "octal"      ));
        }   }
    acase MENUITEM_BC:
        if (allowable(TRUE))
        {   if (thearg[2][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (check_range(address1, address2))
                {   for (i = address1; i <= address2; i++)
                    {   memflags[i] &= ~(BREAKPOINT);
                    }
                    update_memory(TRUE);
                    update_monitor(TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            }   }
            elif (thearg[1][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                if (check_range(address1, MAX_ADDR))
                {   ok = FALSE;
                    if (memflags[address1] & BREAKPOINT)
                    {   memflags[address1] &= ~(BREAKPOINT);
                        ok = TRUE;
                    }
                    DISCARD number_to_friendly(address1, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                    if (ok)
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_CLEAREDBP,
                                "Cleared code breakpoint at %s.\n\n"
                            ),
                            friendly
                        );
                        update_memory(TRUE);
                        update_monitor(TRUE);
                    } else
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_BPNOTFOUND,
                                "Breakpoint not found at %s!\n\n"
                            ),
                            friendly
                        );
            }   }   }
            else
            {   ok = FALSE;
                for (address1 = 0; address1 <= MAX_ADDR; address1++)
                {   if (memflags[address1] & BREAKPOINT)
                    {   memflags[address1] &= ~(BREAKPOINT);
                        ok = TRUE;
                }   }
                if (ok)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_ENGINE_CLEAREDBPS,
                            "Cleared all code breakpoints.\n\n"
                        )
                    );
                    update_memory(TRUE);
                    update_monitor(TRUE);
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_NOBPS,
                            "No breakpoints to clear!\n\n"
                        )
                    );
        }   }   }
    acase MENUITEM_BL:
        if (allowable(TRUE))
        {   ok = FALSE;
            for (i = 0; i <= MAX_ADDR; i++)
            {   if (memflags[i] & BREAKPOINT)
                {   DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s", friendly);

                    if (bp[i].the2nd == COND_UN)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
                    } else
                    {   makestrings(&bp[i]);
                        zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            " %s %s %s %s\n",
                            LLL(MSG_WHEN, "when"),
                            firststring,
                            condstring,
                            secondstring
                        );
                    }
                    ok = TRUE;
                }
                if (memflags[i] & TEMPBREAKPOINT)
                {   DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s (temporary)\n", friendly);
                    ok = TRUE;
            }   }
            if (ok)
            {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
            } else
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s.\n\n",
                    LLL(
                        MSG_NONE,
                        "None"
                )   );
        }   }
    acase MENUITEM_BP:
        if (allowable(TRUE))
        {   if (thearg[5][0])
            {   // BP <start-address> <end-address> <address/register> <condition> <value>
                address1 = parse_expression((STRPTR) thearg[1],  MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2],  MAX_ADDR, FALSE);
                the1st   = parse_expression((STRPTR) thearg[3], ALLTOKENS, FALSE);
                the2nd   = string_to_cond(  (STRPTR) thearg[4]);
                address3 = parse_expression((STRPTR) thearg[5],       255, FALSE); // not really an address
                if
                (   address1 != OUTOFRANGE
                 && address2 != OUTOFRANGE
                 && address3 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   memflags[i]  |= BREAKPOINT;
                        bp[i].the1st =  the1st;
                        bp[i].the2nd =  the2nd;
                        bp[i].the3rd =  (UWORD) address3;
                    }
                    update_memory(TRUE);
                    update_monitor(TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_BP);
            }   }
            elif (thearg[4][0])
            {   // BP <start-address> <address/register> <condition> <value>
                address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR,  FALSE);
                the1st   = parse_expression((STRPTR) thearg[2], ALLTOKENS, FALSE);
                the2nd   = string_to_cond(  (STRPTR) thearg[3]);
                address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR,  FALSE); // not really an address
                DISCARD bp_add(address1, the1st, the2nd, address3);
            } elif (thearg[3][0])
            {   commandusage(MENUITEM_BP);
            } elif (thearg[2][0])
            {   // BP <start-address> <end-address>
                address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if
                (   address1 != OUTOFRANGE
                 && address2 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   memflags[i]  |= BREAKPOINT;
                        bp[i].the2nd =  COND_UN; // no need to set bp[i].the1st nor bp[i].the3rd
                    }
                    update_memory(TRUE);
                    update_monitor(TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_BP);
            }   }
            else
            {   // BP <start-address>
                address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                DISCARD bp_add(address1, 0, COND_UN, 0);
        }   }
    acase MENUITEM_VIEW_BASIC:
    case MENUITEM_VIEW_BIOS:
    case MENUITEM_VIEW_CPU:
    case MENUITEM_VIEW_PSG:
    case MENUITEM_VIEW_RAM:
    case MENUITEM_VIEW_SCRN:
    case MENUITEM_VIEW_UDG:
    case MENUITEM_VIEW_XVI:
        if (!stricmp((const char*) thearg[1], "BASIC"))
        {   switch (machine)
            {
            case  PIPBUG:
                pipbug_view_basic();
            acase CD2650:
                cd2650_view_basic();
            adefault:
                zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "BIOS"))
        {   view_bios_ram();
        } elif (!stricmp((const char*) thearg[1], "CPU"))
        {   if (allowable(TRUE))
            {   view_cpu_2650(TRUE);
        }   }
        elif (!stricmp((const char*) thearg[1], "PSG"))
        {   if (memmap == MEMMAP_F)
            {   view_psgs();
            } elif (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
            {   view_tms();
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "RAM"))
        {   if (allowable(TRUE))
            {   view_ram();
        }   }
        elif (!stricmp((const char*) thearg[1], "SCRN"))
        {   switch (machine)
            {
            case  ARCADIA:                   arcadia_viewscreen();
            acase INTERTON:   case ELEKTOR:       ie_viewscreen();
            acase PIPBUG:                     pipbug_viewscreen();
            acase BINBUG:                     binbug_viewscreen();
            acase INSTRUCTOR:                   si50_viewscreen();
            acase TWIN:                         twin_viewscreen();
            acase CD2650:                     cd2650_viewscreen();
            acase ZACCARIA:                 zaccaria_viewscreen();
            acase MALZAK:                     malzak_viewscreen();
            acase PHUNSY:                     phunsy_viewscreen();
            acase SELBST:                     selbst_viewscreen();
            acase MIKIT:                       mikit_viewscreen();
            acase TYPERIGHT:                      tr_viewscreen();
            adefault: // eg. PONG
                zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "UDG"))
        {   if (machine == ARCADIA || machines[machine].pvis || machine == BINBUG)
            {   view_udgs();
            } else // eg. PIPBUG, INSTRUCTOR, CD2650, PONG, TYPERIGHT
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "XVI"))
        {   if (machine == ARCADIA || machines[machine].pvis)
            {   view_xvi();
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        else
        {   commandusage(command);
        }
    acase MENUITEM_CLEARCOV:
        if (allowable(TRUE))
        {   clearcoverage();
            zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }
    acase MENUITEM_CLEARSYM:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   if (userlabels)
                {   found = -1;
                    for (i = 0; i < userlabels; i++)
                    {   if (!stricmp((const char*) thearg[1], (const char*) symlabel[i].name))
                        {   zprintf
                            (   TEXTPEN_CLIOUTPUT,
                                LLL(MSG_CLEARINGLABEL, "Clearing user-defined label %s (was $%X).\n"),
                                symlabel[i].name,
                                symlabel[i].address
                            );
                            found = i;
                            break;
                    }   }
                    if (found != -1)
                    {   if (found < userlabels - 1)
                        {   for (i = found + 1; i < userlabels; i++)
                            {   strcpy((char*) symlabel[i].name, (const char*) symlabel[i + 1].name);
                                symlabel[i].address = symlabel[i + 1].address;
                        }   }
                        userlabels--;
                }   }
                else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_LABELNOTFOUND, "Label not found.\n\n"));
            }   }
            else
            {   if (userlabels == 0)
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOLABELS, "No user-defined labels to clear!\n\n"));
                } else
                {   userlabels = 0;
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }   }
    acase MENUITEM_CLS:
        cls();
    acase MENUITEM_COMP:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            address3 = parse_expression((STRPTR) thearg[3], MAX_ADDR, FALSE);
            if
            (   address1 >  address2
             || address1 == OUTOFRANGE
             || address2 == OUTOFRANGE
             || address3 == OUTOFRANGE
            )
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    MAX_ADDR
                );
            } else
            {   j = 0;
                for (i = 0; i <= address2 - address1; i++)
                {   if (memory[address1 + i] != memory[address3 + i])
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            "$%04X/$%04X: $%02X vs. $%02X\n",
                            address1 + i,
                            address3 + i,
                            memory[address1 + i],
                            memory[address3 + i]
                        );
                        j++;
                }   }
                zprintf(TEXTPEN_CLIOUTPUT, "%d mismatch(es) found.\n\n", j);
        }   }
    acase MENUITEM_COPY:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            address3 = parse_expression((STRPTR) thearg[3], MAX_ADDR, FALSE);
            if
            (   address1 >  address2
             || address1 == OUTOFRANGE
             || address2 == OUTOFRANGE
             || address3 == OUTOFRANGE
            )
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    MAX_ADDR
                );
            } else
            {   if (address1 < address3) // copying from lower to higher memory
                {   for (i = address2 - address1; i >= 0; i--)
                    {   memory[address3 + i] = memory[address1 + i];
                }   }
                else // copying from higher to lower memory
                {   for (i = 0; i <= address2 - address1; i++)
                    {   memory[address3 + i] = memory[address1 + i];
                }   }
                update_memory(FALSE);
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
    acase MENUITEM_COVER:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   DISCARD stcd_l((const char*) thearg[1], (void*) &temp); // string -> decimal number
                if (temp >= 0 && temp <= 5)
                {   view_coverage(temp);
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_COVERERROR, "<reporttype> must be 0..5!\n"));
            }   }
            else
            {   view_coverage(0);
        }   }
    acase MENUFAKE_CPU:
        if (allowable(TRUE))
        {   if     (!strcmp((const char*) thearg[1], "0"))
            {   supercpu = 0;
                updatemenu(MENUFAKE_CPU);
                update_opcodes();
                if (subwin[SUBWINDOW_MONITOR_CPU].hwnd)
                {   close_subwindow(SUBWINDOW_MONITOR_CPU);
                    view_monitor(SUBWINDOW_MONITOR_CPU);
                }
#ifdef AMIGA
                if (subwin[SUBWINDOW_OPCODES].hwnd)
                {   close_subwindow(SUBWINDOW_OPCODES);
                    view_monitor(SUBWINDOW_OPCODES);
                }
#endif
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_CPUISNOW, "CPU is now %s.\n\n"), "2650/2650A");
            } elif (!strcmp((const char*) thearg[1], "1"))
            {   supercpu = 1;
                updatemenu(MENUFAKE_CPU);
                update_opcodes();
                if (subwin[SUBWINDOW_MONITOR_CPU].hwnd)
                {   close_subwindow(SUBWINDOW_MONITOR_CPU);
                    view_monitor(SUBWINDOW_MONITOR_CPU);
                }
#ifdef AMIGA
                if (subwin[SUBWINDOW_OPCODES].hwnd)
                {   close_subwindow(SUBWINDOW_OPCODES);
                    view_monitor(SUBWINDOW_OPCODES);
                }
#endif
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_CPUISNOW, "CPU is now %s.\n\n"), "2650B");
            } else
            {   commandusage(command);
        }   }
    acase MENUITEM_PEEK:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            if (thearg[2][0])
            {   address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            } else
            {   address2 = address1 + 255;
            }
            if (address2 % 16 != 15) // round up
            {   address2 = ((address2 / 16) * 16) + 15;
            }
            if (check_range(address1, address2))
            {   for (i = address1; i <= address2; i += 16)
                {   dumprow(i);
                }
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_DEFSYM:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (thearg[3][0])
            {   tempchar = toupper(thearg[3][0]);
                if (thearg[3][1] == EOS && (tempchar == 'C' || tempchar == 'D' || tempchar == 'P' || tempchar == 'U'))
                {   adduserlabel((STRPTR) thearg[1], (UWORD) address1, tempchar);
                    zprintf(TEXTPEN_CLIOUTPUT, "\n");
                } else
                {   commandusage(MENUITEM_DEFSYM);
            }   }
            else
            {   adduserlabel((STRPTR) thearg[1], (UWORD) address1, 'U');
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_DELETE:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK,       "No disk is inserted!\n\n"));
        } else
        {   dir_disk(TRUE, debugdrive);
            found2 = FALSE;
            switch (machine)
            {
            case BINBUG:
                for (i = 0; i < 100; i++)
                {   if (drive[0].filename[i][0] != EOS)
                    {   drive[0].filename[i][10] = EOS; // to avoid a spurious GCC warning
                        strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                        strcat((char*) tempstring, ".");
                        strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = TRUE;
                            binbug_delete_file(i);
                            binbug_dir_disk(TRUE, debugdrive);
                            break; // for speed
                }   }   }
            acase CD2650:
                for (i = 0; i < 64; i++)
                {   if (drive[0].filename[i][0] != EOS)
                    {   drive[0].filename[i][8] = EOS; // to avoid a spurious GCC warning
                        strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                        strcat((char*) tempstring, ".");
                        strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = cd2650_delete_file(i);
                            cd2650_dir_disk(TRUE, debugdrive);
                            break; // for speed
                }   }   }
            acase TWIN:
                for (i = 0; i < 78; i++)
                {   if (drive[debugdrive].filename[i][0] != EOS)
                    {   sprintf((char*) tempstring, "%s", drive[debugdrive].filename[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = TRUE;
                            twin_delete_file(i, debugdrive);
                            twin_dir_disk(TRUE, debugdrive);
                            break; // for speed
            }   }   }   }
            if (found2)
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
        }   }
    acase MENUITEM_DIR:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   dir_disk(FALSE, debugdrive);
        }
    acase MENUITEM_DIS:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            } else
            {   address1 = nextdis;
            }
            if (thearg[2][0])
            {   address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            } else
            {   if (verbosity == VERBOSITY_MAXIMUM)
                {   address2 = address1 + 11 - 1;
                } else
                {   address2 = address1 + 23 - 1;
// up to 23 lines of disassembly (to allow for blank line and prompt),
//  plus labels (up to 23 more lines)
// (IBM-PC console has 25 rows by 80 columns)
            }   }
            if (check_range(address1, address2))
            {   disassembling = 1; // means DIS command
                disassemble_2650(address1, address2, FALSE);
                disassembling = 0; // means tracing (or nothing)
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_DISGAME:
        if (allowable(TRUE))
        {   /* The legal possibilities are:
               DISGAME
               DISGAME <filename>
               DISGAME <start-address> <end-address>
               DISGAME <start-address> <end-address> <filename> */
            if (thearg[2][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (check_range(address1, address2))
                {   if (!thearg[3][0])
                    {   strcpy((char*) thearg[3], (const char*) file_game);
                    }
                    disgame(address1, address2, (STRPTR) thearg[3]);
            }   }
            else
            {   if (!thearg[1][0])
                {   strcpy((char*) thearg[1], (const char*) file_game);
                }
                disgame(0, 32767, (STRPTR) thearg[1]);
        }   }
    acase MENUFAKE_DRAW:
        if (allowable(TRUE))
        {   if (thearg[1][0] < '0' || thearg[1][0] > '4' || thearg[1][1] || thearg[2][0])
            {   commandusage(command);
            } elif
            (   machine == INSTRUCTOR
             || machine == MIKIT
             || machine == PONG
             || machine == TYPERIGHT
            )
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
            } elif
            (   (   machine == PIPBUG
                 || machine == BINBUG
                 || machine == TWIN
                 || machine == CD2650
                 || machine == ZACCARIA
                 || machine == PHUNSY
                 || machine == SELBST
               )
             && thearg[1][0] > '1'
            )
            {   zprintf(TEXTPEN_CLIOUTPUT, "Allowable range is 0..1!\n\n");
            } elif
            (   (   machine == ARCADIA
                 || machine == MALZAK
                )
             && thearg[1][0] > '3'
            )
            {   zprintf(TEXTPEN_CLIOUTPUT, "Allowable range is 0..3!\n\n");
            } else
            {   drawmode = thearg[1][0] - '0';
                draw_margins();
                redrawscreen();
#ifdef WIN32
                if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
    acase MENUITEM_DOKE:
        if (allowable(TRUE))
        {   if (thearg[2][0])
            {   if (poke_start((STRPTR) thearg[1], FALSE, TRUE))
                {   tonum = parse_expression((STRPTR) thearg[2], tolimit, FALSE);
                    poke_end(FALSE, TRUE);
            }   }
            elif (thearg[1][0])
            {   DISCARD debug_edit((STRPTR) thearg[1], FALSE, TRUE);
            } else
            {   commandusage(MENUITEM_DOKE);
        }   }
    acase MENUFAKE_DRIVE:
        if (thearg[1][0])
        {   DISCARD stcd_l((const char*) thearg[1], (void*) &temp);
            if (temp < 0 || temp >= machines[machine].drives)
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_INVALIDDRIVENUMBER, "Invalid drive number!\n\n"));
            } else
            {   debugdrive = temp;
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
        else
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_CURRENTDRIVEIS, "Current drive is #%d.\n\n"), debugdrive);
            if (verbosedisk && (machine == BINBUG || machine == CD2650))
            {   zprintf
                (   TEXTPEN_VERBOSE,
                    "Track register: $%02X\n" \
                    "Desired sector: $%02X\n" \
                    "Data register:  $%02X\n" \
                    "Step direction: %d\n" \
                    "Multi sectors?  %s\n\n",
                    trackreg,
                    reqsector,
                    drivedata,
                    stepdir,
                    multimode ? "Yes" : "No"
                );
        }   }
    acase MENUITEM_POKE: // we should also support "PR" synonym but don't
        if (allowable(TRUE))
        {   if (thearg[1][0] && thearg[2][0]) // E|POKE <address> <value>
            {   if (poke_start((STRPTR) thearg[1], FALSE, FALSE))
                {   tonum = parse_expression((STRPTR) thearg[2], tolimit, FALSE);
                    poke_end(FALSE, FALSE);
            }   }
            elif (thearg[1][0]) // E|POKE <address>
            {   DISCARD debug_edit((STRPTR) thearg[1], FALSE, FALSE);
            } else // E|POKE
            {   if (subwin[SUBWINDOW_MEMORY].hwnd)
                {
#ifdef WIN32
                    SetWindowPos(subwin[SUBWINDOW_MEMORY].hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
#endif
#ifdef AMIGA
                    WindowToFront(subwin[SUBWINDOW_MEMORY].hwnd);
#endif
                } else
                {   edit_memory();
                }
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
    acase MENUITEM_EDIT:
        if (!Exists((STRPTR) thearg[1]))
        {   fixextension(filekind[KIND_ASM].extension[0], (STRPTR) thearg[1], FALSE, "");
            // we should check whether it exists, and if it doesn't, we should tell the user so
        }
        if (strlen((const char*) thearg[1]) > MAX_PATH)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_PATHNAMEISTOOLONG, "Pathname is too long!\n\n"));
        } else
        {
            #ifdef AMIGA
                #ifdef __MORPHOS__
                    thearg[1][MAX_PATH] = EOS; // to avoid a spurious GCC warning
                    strcpy((char*) tempstring, "MOSSYS:C/Ed "); // spurious GCC warning if we use sprintf() for this
                    strcat((char*) tempstring, (const char*) thearg[1]);
                #else
                    #ifdef __amigaos4__
                         sprintf(tempstring, "SYS:Utilities/MEmacs %s", thearg[1]);
                    #else
                         if (wbver <= 45) sprintf(tempstring, "SYS:Tools/EditPad %s" , thearg[1]);
                         if (wbver == 46) sprintf(tempstring, "SYS:C/Ed %s"          , thearg[1]);
                         else             sprintf(tempstring, "SYS:Tools/TextEdit %s", thearg[1]);
                    #endif
                #endif
                DISCARD SystemTags
                (   (const char*) tempstring,
                    SYS_Asynch, TRUE,
                    SYS_Input,  NULL,
                    SYS_Output, NULL,
                TAG_DONE);
            #endif
            #ifdef WIN32
                DISCARD ShellExecute
                (   NULL,
                     "open",
                    "NotePad.exe", // it's in the path, so no need to specify the directory
                    thearg[1],
                    NULL, // default dir (don't care)
                    SW_SHOWNORMAL
                );
            #endif
        }
    acase MENUITEM_ERROR:
        if
        (   !(  (   machine == CD2650
                 && (cd2650_biosver == CD2650_IPL10 || cd2650_biosver == CD2650_IPL11)
                 && cd2650_dosver == DOS_P1DOS
                )
             || machine == TWIN
        )   )
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } else
        {   DISCARD stcd_l((const char*) thearg[1], (void*) &temp); // string -> decimal number
            if (temp < 1 || temp > 69)
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NUMBERMUSTBE, "<number> must be %d-%d!\n\n"), 1, 69);
            } else
            {   switch (machine)
                {
                case  CD2650: if (temp < 1 || temp > 18)
                              {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NUMBERMUSTBE, "<number> must be %d-%d!\n\n"), 1, 18);
                              } else
                              {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", p1dos_error[temp]);
                              }
                acase TWIN:   if (temp < 1 || temp > 69)
                              {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NUMBERMUSTBE, "<number> must be %d-%d!\n\n"), 1, 69);
                              } else
                              {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", twin_error[temp]);
        }   }   }             }
    acase MENUITEM_EXTRACT:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   dir_disk(TRUE, debugdrive);
            if (thearg[1][0])
            {   found2 = FALSE;
                switch (machine)
                {
                case BINBUG:
                    for (i = 0; i < 100; i++)
                    {   if (drive[0].filename[i][0] != EOS)
                        {   drive[0].filename[i][10] = EOS; // to avoid a spurious GCC warning
                            strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                            strcat((char*) tempstring, ".");
                            strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                            if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                            {   cd_projects();
                                if (binbug_extract_file(i))
                                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                                } else
                                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                                }
                                cd_progdir();
                                found2 = TRUE;
                                break; // for speed
                    }   }   }
                acase CD2650:
                    for (i = 0; i < 64; i++)
                    {   if (drive[0].filename[i][0] != EOS)
                        {   drive[0].filename[i][8] = EOS; // to avoid a spurious GCC warning
                            strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                            strcat((char*) tempstring, ".");
                            strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                            if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                            {   cd_projects();
                                if (cd2650_extract_file(i))
                                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                                } else
                                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                                }
                                cd_progdir();
                                found2 = TRUE;
                                break; // for speed
                    }   }   }
                acase TWIN:
                    for (i = 0; i < 78; i++)
                    {   if (drive[debugdrive].filename[i][0] != EOS)
                        {   sprintf((char*) tempstring, "%s", drive[debugdrive].filename[i]);
                            if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                            {   cd_projects();
                                if (twin_extract_file(i, debugdrive))
                                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                                } else
                                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                                }
                                cd_progdir();
                                found2 = TRUE;
                                break; // for speed
                }   }   }   }
                if (!found2)
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
            }   }
            else
            {   ok = TRUE;
                cd_projects();
                switch (machine)
                {
                case BINBUG:
                    for (i = 0; i < 100; i++)
                    {   if (drive[0].filename[i][0] != EOS && !binbug_extract_file(i))
                        {   ok = FALSE;
                    }   }
                acase CD2650:
                    for (i = 0; i < 64; i++)
                    {   if (drive[0].filename[i][0] != EOS && !cd2650_extract_file(i))
                        {   ok = FALSE;
                    }   }
                acase TWIN:
                    for (i = 0; i < 78; i++)
                    {   if (drive[debugdrive].filename[i][0] != EOS && !twin_extract_file(i, debugdrive))
                        {   ok = FALSE;
                }   }   }
                cd_progdir();
                if (ok)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
        }   }   }
    acase MENUITEM_FILL:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (check_range(address1, address2))
            {   tonum = parse_expression((STRPTR) thearg[3], 255, FALSE);
                if (tonum >= -128 && tonum <= 255)
                {   for (i = address1; i <= address2; i++)
                    {   memory[i] = (UBYTE) tonum;
                    }
                    update_memory(FALSE);
                    zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_FILLED,
                            "Filled $%X..$%X with $%X.\n\n"
                        ),
                        address1,
                        address2,
                        tonum
                    );
                } else
                {   commandusage(command);
        }   }   }
    acase MENUITEM_FIND:
        if (allowable(TRUE))
        {   if (numargs == 2)
            {   /* Possibilities are:
                FIND
                FIND <value>
                FIND <start-address> <end-address> <value> */
                zprintf(TEXTPEN_CLIOUTPUT, "%s\n", LLL(menuinfo1[command].desc_id, menuinfo1[command].desc_str));
                zprintf(TEXTPEN_CLIOUTPUT, LLL(menuinfo1[command].usage_id, menuinfo1[command].usage_str));
            } elif (thearg[1][0])
            {   if (thearg[3][0]) // FIND <start-address> <end-address> <value>
                {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                    address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                    if (check_range(address1, address2))
                    {   strcpy((char*) extraarg, (const char*) thearg[3]);
                    } else
                    {   extraarg[0] = EOS;
                }   }
                else // FIND <value>
                {   address1 = 0;
                    address2 = MAX_ADDR;
                    strcpy((char*) extraarg, (const char*) thearg[1]);
                }

                if (extraarg[0] == '"')
                {   if (machine == MIKIT)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
                    } else
                    {   length = (int) strlen((const char*) extraarg);
                        if (length >= 2 && extraarg[length - 1] == '"')
                        {   extraarg[--length] = EOS;
                        }
                        if (length >= 2)
                        {   for (i = 1; i < length; i++)
                            {   switch (machine)
                                {
                                case ARCADIA:
                                    for (j = 0; j < 64; j++)
                                    {   if (extraarg[i] == arcadia_chars[j])
                                        {   tempstring[i - 1] = j;
                                            break; // for speed
                                    }   }
                                acase ELEKTOR:
                                    for (j = 0; j < 256; j++)
                                    {   if (extraarg[i] == elektor_chars1[j])
                                        {   tempstring[i - 1] = j;
                                            break; // for speed
                                    }   }
                                acase PIPBUG:
                                case BINBUG:
                                case TWIN:
                                case SELBST:
                                case PHUNSY:
                                    tempstring[i - 1] = extraarg[i];
                                acase CD2650:
                                    if (cd2650_vdu == VDU_ASCII || (whichgame != -1 && known[whichgame].complang == CL_8KB13))
                                    {   tempstring[i - 1] = EOS;
                                        for (j = 32; j < 128; j++)
                                        {   if (extraarg[i] == cd2650_chars[j])
                                            {   tempstring[i - 1] = j;
                                                break; // for speed
                                        }   }
                                        // we do it this way so that uppercase characters are matched to their ASCII equivalents
                                        if (tempstring[i - 1] == EOS)
                                        {   for (j = 0; j < 32; j++)
                                            {   if (extraarg[i] == cd2650_chars[j])
                                                {   tempstring[i - 1] = j;
                                                    break; // for speed
                                    }   }   }   }
                                    else
                                    {   for (j = 0; j < 128; j++)
                                        {   if (extraarg[i] == cd2650_chars[j])
                                            {   tempstring[i - 1] = j;
                                                break; // for speed
                                    }   }   }
                                acase INSTRUCTOR:
                                    for (j = 0; j < 256; j++)
                                    {   if (extraarg[i] == instructor_chars1[j])
                                        {   tempstring[i - 1] = j;
                                            break; // for speed
                                    }   }
                                acase MALZAK:
                                    tempstring[i - 1] = extraarg[i] & 0x7F;
                                acase ZACCARIA:
                                    switch (memmap)
                                    {
                                    case MEMMAP_ASTROWARS:
                                        for (j = 0; j < 256; j++)
                                        {   if (extraarg[i] == astrowars_chars[j])
                                            {   tempstring[i - 1] = j;
                                                break; // for speed
                                        }   }
                                    acase MEMMAP_GALAXIA:
                                        for (j = 0; j < 128; j++)
                                        {   if (extraarg[i] == galaxia_chars[j])
                                            {   tempstring[i - 1] = j;
                                                break; // for speed
                                        }   }
                                    acase MEMMAP_LASERBATTLE:
                                    case MEMMAP_LAZARIAN:
                                        for (j = 0; j < 256; j++)
                                        {   if (extraarg[i] == lb_chars[j])
                                            {   tempstring[i - 1] = j;
                                                break; // for speed
                            }   }   }   }   }
                            tempstring[i - 1] = EOS;
                            length--;
                            // assert(length >= 1);
                            for (i = address1; i <= address2 - length + 1; i++)
                            {   found2 = TRUE;
                                for (j = 0; j < length; j++)
                                {   t = memory[i + j];
                                    if   (machine == ARCADIA                                                 ) t &= 0x3F;
                                    elif (machine == CD2650  || machine == MALZAK || memmap == MEMMAP_GALAXIA) t &= 0x7F;
                                    if (t != tempstring[j])
                                    {   found2 = FALSE;
                                        break; // for speed
                                }   }
                                if (found2)
                                {   DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 0, TRUE);
                                    zprintf(TEXTPEN_CLIOUTPUT, "%s\n", friendly);
                            }   }
                            zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                }   }   }
                elif (extraarg[0] != EOS)
                {   tonum = parse_expression((STRPTR) extraarg, 255, FALSE);
                    found2 = FALSE;
                    for (i = address1; i <= address2; i++)
                    {   if (memory[i] == tonum)
                        {   found2 = TRUE;
                            DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 0, TRUE);
                            zprintf(TEXTPEN_CLIOUTPUT, "%s\n", friendly);
                    }   }
                    if (!found2)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTHINGFOUND, "Nothing found.\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "\n");
            }   }
            else // FIND
            {   if (machine == MIKIT)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
                } else
                {   FLAG on, oldon;
                    int  startpoint = 0; // initialized to avoid compiler warning
                    on = FALSE;
                    for (i = 0; i <= MAX_ADDR; i++)
                    {   oldon = on;
                        t = memory[i];
                        if   (machine == ARCADIA                                                 ) t &= 0x3F;
                        elif (machine == CD2650  || machine == MALZAK || memmap == MEMMAP_GALAXIA) t &= 0x7F;
                        if
                        (   ( machine == ARCADIA                                                                                      &&   t >= 0x1A && t <= 0x33                                   )
                         || ( machine == ELEKTOR                                                                                      &&   t >= 0x0A && t <= 0x15                                   )
                         || ( machine == INSTRUCTOR                                                                                   && ((t >= 0x0A && t <= 0x15) ||  t == 0x00                   ))
                         || ( machine == CD2650                                                                                       && ((t >= 1    && t <= 26  ) || (t >= 64 + 1 && t <= 64 + 26)))
                         || ((machine == PIPBUG || machine == BINBUG || machine == TWIN || machine == SELBST || machine == PHUNSY || machine == MALZAK) && ((t >= 'A'  && t <= 'Z' ) || (t >= 'a'    && t <= 'z'    )))
                         || ((memmap  == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN                                            ) &&   t >= 0xC0 && t <= 0xD9                                   )
                         || ( memmap  == MEMMAP_GALAXIA                                                                               &&   t >= 0x41 && t <= 0x59                                   )
                         || ( memmap  == MEMMAP_ASTROWARS                                                                             &&   t >= 0xC1 && t <= 0xDA                                   )
                        )
                        {   on = TRUE;
                            if (!oldon)
                            {   startpoint = i;
                        }   }
                        else
                        {   on = FALSE;
                            if (oldon && i - startpoint >= MINLENGTH) // we just finished a string
                            {   showfound(startpoint, i - 1);
                    }   }   }
                    if (on && 32768 - startpoint >= MINLENGTH)
                    {   showfound(startpoint, 32767);
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }   }
    acase MENUITEM_FC:
        if (HASDISK)
        {   if (thearg[2][0]) // FC <start-address> <end-address>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                address2 = readbase((STRPTR) thearg[2], FALSE);
                if
                (   address1 >= 0
                 && address1 <  machines[machine].disksize
                 && address2 >= 0
                 && address2 <  machines[machine].disksize
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   drive[debugdrive].flags[i / 8] &= ~(1 << (i % 8));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                    update_floppydrive(TRUE, debugdrive);
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        machines[machine].disksize - 1
                    );
            }   }
            elif (thearg[1][0]) // FC <start-address>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                if
                (   address1 >= 0
                 && address1 <  machines[machine].disksize
                )
                {   sprintf((char*) tempstring, "$%X", address1);
                    if (drive[debugdrive].flags[address1 / 8] & (1 << (address1 % 8)))
                    {   drive[debugdrive].flags[address1 / 8] &= ~(1 << (address1 % 8));
                        zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_CLEAREDWP,
                                "Cleared data watchpoint at %s.\n\n"
                            ),
                            tempstring
                        );
                        update_floppydrive(TRUE, debugdrive);
                    } else
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_WPNOTFOUND,
                                "Watchpoint not found at %s!\n\n"
                            ),
                            tempstring
                        );
                }   }
                else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        machines[machine].disksize - 1
                    );
            }   }
            else // FC
            {   ok = FALSE;
                for (address1 = 0; address1 < machines[machine].disksize; address1++)
                {   if (drive[debugdrive].flags[address1 / 8] & (1 << (address1 % 8)))
                    {   drive[debugdrive].flags[address1 / 8] &= ~(1 << (address1 % 8));
                        ok = TRUE;
                }   }
                if (ok)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_ENGINE_CLEAREDWPS,
                            "Cleared all data watchpoints.\n\n"
                        )
                    );
                    update_floppydrive(TRUE, debugdrive);
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_NOWPS,
                            "No watchpoints to clear!\n\n"
                        )
                    );
        }   }   }
        else
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }
    acase MENUITEM_FL:
        if (HASDISK)
        {   ok = FALSE;
            for (address1 = 0; address1 < machines[machine].disksize; address1++)
            {   if (drive[debugdrive].flags[address1 / 8] & (1 << (address1 % 8)))
                {   zprintf(TEXTPEN_CLIOUTPUT, "$%X\n", address1);
                    ok = TRUE;
            }   }
            if (ok)
            {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
            } else
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s.\n\n",
                    LLL
                    (   MSG_NONE,
                        "None"
                )   );
        }   }
        else
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }
    acase MENUITEM_FP:
        if (HASDISK)
        {   if (thearg[2][0]) // FP <start-address> <end-address>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                address2 = readbase((STRPTR) thearg[2], FALSE);
                if
                (   address1 >= 0
                 && address1 <  machines[machine].disksize
                 && address2 >= 0
                 && address2 <  machines[machine].disksize
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   drive[debugdrive].flags[i / 8] |= (1 << (i % 8));
                    }
                    if (!watchreads && !watchwrites)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                    update_floppydrive(TRUE, debugdrive);
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        machines[machine].disksize - 1
                    );
            }   }
            elif (thearg[1][0]) // FP <addr>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                if
                (   address1 >= 0
                 && address1 <  machines[machine].disksize
                )
                {   if (drive[debugdrive].flags[address1 / 8] & (1 << (address1 % 8)))
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL(
                               MSG_WPALREADYSET,
                               "Watchpoint is already set!\n\n"
                        )   );
                    } else
                    {   drive[debugdrive].flags[address1 / 8] |= (1 << (address1 % 8));
                        update_floppydrive(TRUE, debugdrive);
                        sprintf((char*) tempstring, "$%X", address1);
                        zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ADDWP,
                                "Added data watchpoint at %s.\n\n"
                            ),
                            tempstring
                        );
                        if (!watchreads && !watchwrites)
                        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                }   }   }
                else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        machines[machine].disksize - 1
                    );
        }   }   }
        else
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }
    acase MENUITEM_FPEEK:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   address1 = readbase((STRPTR) thearg[1], FALSE);
            if (thearg[2][0])
            {   address2 = readbase((STRPTR) thearg[2], FALSE);
            } else
            {   address2 = address1 + 255;
            }
            if (address2 % 16 != 15) // round up
            {   address2 = ((address2 / 16) * 16) + 15;
            }
            if
            (   address1 >  address2
             || address1 >= machines[machine].disksize
             || address2 >= machines[machine].disksize
            )
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_INVALIDRANGE, "Valid range is $%X..$%X!\n\n"), 0, machines[machine].disksize - 1);
            } else
            {   for (i = address1; i <= address2; i += 16)
                {   for (j = 0; j < 16; j++)
                    {   rowchars[j] = guestchar(drive[debugdrive].contents[i + j]);
                    }
                    rowchars[16] = EOS;
                    zprintf
                    (   TEXTPEN_VIEW,
                        "$%05X: %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X %02X %02X %02X %02X %02X %02X %s\n",
                        i,
                        drive[debugdrive].contents[i     ],
                        drive[debugdrive].contents[i +  1],
                        drive[debugdrive].contents[i +  2],
                        drive[debugdrive].contents[i +  3],
                        drive[debugdrive].contents[i +  4],
                        drive[debugdrive].contents[i +  5],
                        drive[debugdrive].contents[i +  6],
                        drive[debugdrive].contents[i +  7],
                        drive[debugdrive].contents[i +  8],
                        drive[debugdrive].contents[i +  9],
                        drive[debugdrive].contents[i + 10],
                        drive[debugdrive].contents[i + 11],
                        drive[debugdrive].contents[i + 12],
                        drive[debugdrive].contents[i + 13],
                        drive[debugdrive].contents[i + 14],
                        drive[debugdrive].contents[i + 15],
                        rowchars
                    );
                }
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_FPOKE:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   address1 = readbase((STRPTR) thearg[1], FALSE);
            address2 = readbase((STRPTR) thearg[2], FALSE);
            if (address1 >= machines[machine].disksize)
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_INVALIDRANGE, "Valid range is $%X..$%X!\n\n"), 0, machines[machine].disksize - 1);
            } elif (address2 > 255)
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_ENGINE_OUTOFBOUNDS, "Value is out of bounds (limit is %d)!\n\n"), 255);
            } else
            {   drive[debugdrive].contents[address1] = address2;
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                update_floppydrive(TRUE, debugdrive);
        }   }
    acase MENUITEM_G:
        if (thearg[1][0])
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            DISCARD bp_add(address1, 0, COND_UN, 0);
            if (paused)
            {   emu_unpause();
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_ENGINE_GOING, "Unpausing...\n\n"));
        }   }
        else
        {   if (paused)
            {   emu_unpause();
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_ENGINE_GOING,   "Unpausing...\n\n"));
            } else
            {   emu_pause();
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_ENGINE_PAUSING, "Pausing...\n\n"));
        }   }
    acase MENUITEM_GI:
        if (machines[machine].pvis == 0 && machine != INSTRUCTOR && machine != PHUNSY)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } else
        {   interrupt_2650 = TRUE;
            if (psu & PSU_II)
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_PENDED,
                        "Queued user-requested interrupt.\n\n"
                    )
                );
            } else
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL
                    (   MSG_ENGINE_GENERATED,
                        "Generated user-requested interrupt.\n\n"
                    )
                );
            }
            checkinterrupt();
        }
    acase MENUITEM_GR:
        if
        (   machine == ARCADIA
         || machines[machine].pvis
         || machine == BINBUG
         || machine == CD2650
         || machine == PHUNSY
        )
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_DEBUG_USEGUIDEPIXEL,
                    "Use guide pixel"
            )   );
            fliplog(&useguideray);
            if (useguideray)
            {   if (paused)
                {   draw_guide_ray(FALSE);
            }   }
            else
            {   draw_guide_ray(TRUE);
            }
            updatescreen();
        } else // eg. PIPBUG, BINBUG, INSTRUCTOR, SELBST, MIKIT, PONG, TYPERIGHT
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }
    acase MENUITEM_HELP:
        if   (!strcmp(thearg[1],  "1") || !stricmp(thearg[1], "F")) help_commands( 1);
        elif (!strcmp(thearg[1],  "2") || !stricmp(thearg[1], "D")) help_commands( 2);
        elif (!strcmp(thearg[1],  "3") || !stricmp(thearg[1], "E")) help_commands( 3);
        elif (!strcmp(thearg[1],  "4") || !stricmp(thearg[1], "V")) help_commands( 4);
        elif (!strcmp(thearg[1],  "5") || !stricmp(thearg[1], "L")) help_commands( 5);
        elif (!strcmp(thearg[1],  "6") || !stricmp(thearg[1], "R")) help_commands( 6);
        elif (!strcmp(thearg[1],  "7") || !stricmp(thearg[1], "B")) help_commands( 7);
        elif (!strcmp(thearg[1],  "8") || !stricmp(thearg[1], "S")) help_commands( 8);
        elif (!strcmp(thearg[1],  "9") || !stricmp(thearg[1], "T")) help_commands( 9);
        elif (!strcmp(thearg[1], "10") || !stricmp(thearg[1], "O")) help_commands(10);
        elif (!strcmp(thearg[1], "11") || !stricmp(thearg[1], "A")) help_commands(11);
        else                                                        help_commands( 0);
    acase MENUITEM_I:
        if (allowable(TRUE))
        {   DISCARD number_to_friendly(iar, friendly, TRUE, 0, 15, TRUE);
            zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_ENGINE_IGNORING,
                    "Ignoring %s instruction at %s.\n"
                ),
                opcodes[style][memory[iar]].name,
                friendly
            );
            iar = (iar & PAGE) + ((iar + table_size_2650[memory[iar]]) & NONPAGE);
            if (verbosity >= VERBOSITY_TABLE)
            {   view_next_2650();
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_IC:
        if (allowable(TRUE))
        {   if (thearg[2][0]) // IC <start-port> <end-port>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                address2 = readbase((STRPTR) thearg[2], FALSE);
                if
                (   address1 >= 0
                 && address2 <= 257
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   ioport[i].ip = FALSE;
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        0x101
                    );
            }   }
            elif (thearg[1][0]) // IC <start-port>
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                if (address1 >= 0 && address1 <= 257)
                {   ok = FALSE;
                    if (ioport[address1].ip)
                    {   ioport[address1].ip = FALSE;
                        ok = TRUE;
                    }
                    if (ok)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "Cleared I/O port watchpoint on ");
                    } else
                    {   zprintf(TEXTPEN_CLIOUTPUT, "I/O port watchpoint not found on ");
                    }
                    switch (address1)
                    {
                    case  PORTC: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IOCONTROLPORT,  "I/O control port"       )          );
                    acase PORTD: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IODATAPORT,     "I/O data port"          )          );
                    adefault:    zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IOEXTENDEDPORT, "I/O extended port $%02X"), address1);
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, ".\n\n");
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        0x101
                    );
            }   }
            else // IC
            {   ok = FALSE;
                for (address1 = 0; address1 <= 257; address1++)
                {   if (ioport[address1].ip)
                    {   ioport[address1].ip = FALSE;
                        ok = TRUE;
                }   }
                if (ok)
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_ENGINE_CLEAREDIPS, "Cleared all I/O port watchpoints.\n\n"));
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_NOWPS,
                            "No watchpoints to clear!\n\n"
                        )
                    );
        }   }   }
    acase MENUITEM_IL:
        if (allowable(TRUE))
        {   ok = FALSE;
            for (i = 0; i <= 257; i++)
            {   if (ioport[i].ip)
                {   switch (i)
                    {
                    case  PORTC: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IOCONTROLPORT,  "I/O control port"       )   );
                    acase PORTD: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IODATAPORT,     "I/O data port"          )   );
                    adefault:    zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IOEXTENDEDPORT, "I/O extended port $%02X"), i);
                    }
                    switch (ioport[i].cond.the2nd)
                    {
                    case COND_UN:
                        zprintf(TEXTPEN_CLIOUTPUT, "\n");
                    acase COND_MASK:
                        dec_to_bin((UBYTE) ioport[i].cond.the3rd);
                        zprintf(TEXTPEN_CLIOUTPUT, " ");
                        zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_BITSONLY, "(bits %s only)\n"), v_pse);
                    adefault:
                        makestrings(&ioport[i].cond);
                        zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            " %s %s %s %s\n",
                            LLL(MSG_WHEN, "when"),
                            firststring,
                            condstring,
                            secondstring
                        );
                    }
                    ok = TRUE;
            }   }
            if (ok)
            {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
            } else
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s.\n\n",
                    LLL(
                        MSG_NONE,
                        "None"
                )   );
        }   }
    acase MENUITEM_HISTORY:
        for (i = HISTORYLINES - 1; i >= 0; i--) // 0 will always be "HISTORY". i must be signed!
        {   if (olduserinput[i][0] != EOS)
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n", olduserinput[i]);
        }   }
        zprintf(TEXTPEN_CLIOUTPUT, "\n");
    acase MENUITEM_IM:
        if (allowable(TRUE))
        {   if (thearg[3][0]) // <start-address> <end-address> <filename>
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (check_range(address1, address2))
                {   cd_projects();
                    fixextension(filekind[KIND_ASM].extension[0], (STRPTR) thearg[3], TRUE, "");
                    if ((TheLocalHandle = fopen((const char*) thearg[3], "wt")))
                    {   view_imagery(address1, address2, TheLocalHandle);
                        DISCARD fclose(TheLocalHandle);
                        // TheLocalHandle = NULL;
                    } else
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                    }
                    cd_progdir();
            }   }
            elif (thearg[2][0]) // <start-address> <end-address>
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (check_range(address1, address2))
                {   view_imagery(address1, address2, NULL);
            }   }
            elif (thearg[1][0]) // <filename>
            {   cd_projects();
                fixextension(filekind[KIND_ASM].extension[0], (STRPTR) thearg[3], TRUE, "");
                if ((TheLocalHandle = fopen((const char*) thearg[3], "wt")))
                {   view_imagery(0, 32767, TheLocalHandle);
                    DISCARD fclose(TheLocalHandle);
                    // TheLocalHandle = NULL;
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
            } else
            {   view_imagery(0, 32767, NULL);
        }   }
    acase MENUITEM_INJECT:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   dir_disk(TRUE, debugdrive);
            switch (machine)
            {
            case  BINBUG: binbug_inject_file(thearg[1]);
            acase CD2650: cd2650_inject_file(thearg[1]);
            acase TWIN:   twin_inject_file(thearg[1]);
        }   }
    acase MENUITEM_IP:
        if (allowable(TRUE))
        {   if (thearg[5][0])
            {   // IP <start-port> <end-port> <addr/reg> <condition> <value>
                address1 = readbase(        (STRPTR) thearg[1], FALSE);
                address2 = readbase(        (STRPTR) thearg[2], FALSE);
                the1st   = parse_expression((STRPTR) thearg[3], ALLTOKENS, FALSE);
                the2nd   = string_to_cond(  (STRPTR) thearg[4]);
                address3 = parse_expression((STRPTR) thearg[5], MAX_ADDR,  FALSE); // not really an address
                if
                (   address1 >= 0
                 && address2 <= 257
                 && address3 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   DISCARD ip_add(i, the1st, the2nd, address3, 0xFF, FALSE);
                    }
                    if (!watchreads && !watchwrites)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_IP);
            }   }
            elif (thearg[4][0])
            {   // IP <port> <addr/reg> <condition> <value>
                address1 = readbase(        (STRPTR) thearg[1], FALSE);
                the1st   = parse_expression((STRPTR) thearg[2], ALLTOKENS, FALSE);
                the2nd   = string_to_cond(  (STRPTR) thearg[3]);
                address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR,  FALSE); // not really an address
                DISCARD ip_add(address1, the1st, the2nd, address3, 0xFF, TRUE);
            } elif (thearg[3][0])
            {   commandusage(MENUITEM_IP);
            } elif (thearg[2][0])
            {   // IP <start-port> <end-port>
                address1 = readbase((STRPTR) thearg[1], FALSE);
                address2 = readbase((STRPTR) thearg[2], FALSE);
                if
                (   address1 >= 0
                 && address2 <= 257
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   DISCARD ip_add(i, 0, COND_UN, 0, 0xFF, FALSE);
                    }
                    update_memory(TRUE);
                    if (!watchreads && !watchwrites)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_IP);
            }   }
            elif (thearg[1][0])
            {   // IP <port>[:mask]
                address1 = readbase((STRPTR) thearg[1], TRUE);
                DISCARD ip_add(address1, 0, COND_UN, 0, watchmask, TRUE);
            } else
            {   // IP
                for (i = 0; i < 258; i++)
                {   DISCARD ip_add(i, 0, COND_UN, 0, 0xFF, FALSE);
                }
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
    acase MENUITEM_JUMP:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   tolimit = MAX_ADDR;
                tonum = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                if (tonum == OUTOFRANGE)
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_INVALIDRANGE, "Valid range is $%X..$%X!\n\n"), 0, MAX_ADDR);
                } else
                {   fromnum = (int) iar;
                    poketoken = TOKEN_IAR;
                    tolimit = 32767;
                    poke_end(FALSE, FALSE);
            }   }
            else
            {   commandusage(MENUITEM_JUMP);
        }   }
    acase MENUITEM_L_A:
    case MENUITEM_L_B:
    case MENUITEM_L_C:
    case MENUITEM_L_I:
    case MENUITEM_L_N:
    case MENUITEM_L_P:
    case MENUITEM_L_S:
        if (allowable(TRUE))
        {   if (!stricmp((const char*) thearg[1], "A"))
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_LOGREADWRITES,
                        "Log illegal reads/writes"
                )   );
                fliplog(&logreadwrites);
            } elif (!stricmp((const char*) thearg[1], "B"))
            {   if
                (   machine == ELEKTOR
                 || machine == PIPBUG
                 || machine == BINBUG
                 || machine == INSTRUCTOR
                 || machine == TWIN
                 || machine == CD2650
                 || machine == PHUNSY
                 || machine == SELBST
                )
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_ENGINE_LOGMONITOR,
                            "Log BIOS calls"
                    )   );
                    fliplog(&logbios);
                } else // eg. ARCADIA, INTERTON, coin-ops, MIKIT, PONG, TYPERIGHT
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
            }   }
            elif (!stricmp((const char*) thearg[1], "C"))
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_LOGINEFFICIENT,
                        "Log inefficient instructions"
                )   );
                fliplog(&loginefficient);
            } elif (!stricmp((const char*) thearg[1], "I"))
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_LOGINSTRUCTIONS,
                        "Log illegal instructions"
                )   );
                fliplog(&log_illegal);
            } elif (!stricmp((const char*) thearg[1], "N"))
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_LOGINTERRUPTS,
                        "Log interrupts"
                )   );
                fliplog(&log_interrupts);
            } elif (!stricmp((const char*) thearg[1], "P"))
            {   if
                (   machine == ARCADIA
                 || machine == INTERTON
                 || machine == ELEKTOR
                )
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_ENGINE_LOGSPRITES,
                            "Log sprites"
                    )   );
                    fliplog(&log_sprites);
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
            }   }
            elif (!stricmp((const char*) thearg[1], "S"))
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_ENGINE_LOGSUBROUTINES,
                        "Log subroutine calls/returns"
                )   );
                fliplog(&logsubroutines);
            } else
            {   commandusage(command);
        }   }
    acase MENUITEM_LIST:
        switch (machine)
        {
        case PIPBUG:
            if (numargs == 1)
            {   if (!stricmp(thearg[1], "MB"))
                {   temp = CL_MB;
                } elif (!stricmp(thearg[1], "MWB"))
                {   temp = CL_MWB;
                } elif (!stricmp(thearg[1], "TCT"))
                {   temp = CL_TCT;
                } else
                {   temp = -1;
                    zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }   }
            elif (whichgame == -1)
            {   temp = -1;
                zprintf(TEXTPEN_ERROR, "Unknown language!\n\n"); // localize
            } else
            {   temp = known[whichgame].complang;
            }
            switch (temp)
            {
            case CL_MB:
                i = 1;
                j = 0;
                do
                {   k = 0;
                    while (memory[0xB02 + j] != 0x0D)
                    {   listingbuf[k] = memory[0xB02 + j];
                        j++;
                        k++;
                    }
                    listingbuf[k] = EOS;
                    zprintf(TEXTPEN_LOG, "%d %s\n", i, listingbuf);
                    i++;
                    j++; // skip CR
                } while (memory[0xB02 + j] != 0x03 && j < 0x8000 - 0xB02); // end marker
                zprintf(TEXTPEN_LOG, "\n");
            acase CL_MWB:
                j = 0;
                do
                {   k = 0;
                    while (memory[0x2002 + j] != 0x0D)
                    {   listingbuf[k] = memory[0x2002 + j];
                        j++;
                        k++;
                    }
                    listingbuf[k] = EOS;
                    zprintf(TEXTPEN_LOG, "%s\n", listingbuf);
                    j++; // skip CR
                } while (memory[0x2002 + j] != 0x03 && j < 0x8000 - 0x2002); // end marker
                zprintf(TEXTPEN_LOG, "\n");
            acase CL_TCT:
                j = 0;
                do
                {   k = 0;
                    while (memory[0x1801 + j] != 0x0D)
                    {   i = (((memory[0x1801 + j] & 0xF0) >> 4) * 1000)
                          + (((memory[0x1801 + j] & 0x0F) >> 0) *  100)
                          + (((memory[0x1802 + j] & 0xF0) >> 4) *   10)
                          + (((memory[0x1802 + j] & 0x0F) >> 0) *    1);
                        j += 2;
                        while (memory[0x1801 + j] != 0x0D)
                        {   listingbuf[k] = memory[0x1801 + j];
                            j++;
                            k++;
                    }   }
                    listingbuf[k] = EOS;
                    zprintf(TEXTPEN_LOG, "%04d %s\n", i, listingbuf);
                    j++; // skip CR
                } while ((memory[0x1801 + j] != 0xFE || memory[0x1802 + j] != 0x0D || memory[0x1803 + j] != 0xFF) && j < 0x8000 - 0x1801); // end marker
                zprintf(TEXTPEN_LOG, "\n");
            adefault:
                zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }
        acase BINBUG:
        case PHUNSY:
            if (numargs == 1)
            {   if (!stricmp(thearg[1], "MWB"))
                {   temp = CL_MWB;
                } else
                {   temp = -1;
                    zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }   }
            elif (whichgame == -1)
            {   temp = -1;
                zprintf(TEXTPEN_ERROR, "Unknown language!\n\n"); // localize
            } else
            {   temp = known[whichgame].complang;
            }
            switch (temp)
            {
            case CL_MWB:
                j = 0;
                do
                {   k = 0;
                    while (memory[0x2002 + j] != 0x0D)
                    {   listingbuf[k] = memory[0x2002 + j];
                        j++;
                        k++;
                    }
                    listingbuf[k] = EOS;
                    zprintf(TEXTPEN_LOG, "%s\n", listingbuf);
                    j++; // skip CR
                } while (memory[0x2002 + j] != 0x03 && j < 0x8000 - 0x2002); // end marker
                zprintf(TEXTPEN_LOG, "\n");
            adefault:
                zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }
        acase CD2650:
            if (numargs == 1)
            {   if     (!stricmp(thearg[1], "8KBASIC"))
                {   temp = CL_8KB13;
                } elif (!stricmp(thearg[1], "FORTH"  ))
                {   temp = CL_FORTH;
                } else
                {   temp = -1;
                    zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }   }
            elif (whichgame == -1)
            {   temp = -1;
                zprintf(TEXTPEN_ERROR, "Unknown language!\n\n"); // localize
            } else
            {   temp = known[whichgame].complang;
            }
            switch (temp)
            {
            case CL_8KB13:
                zstrncpy(listingbuf, (const char*) &memory[0x4000], 16 * KILOBYTE);
                zprintf(TEXTPEN_LOG, "%s\n", listingbuf);
            acase CL_FORTH:
                found = 0x7000;
                for (i = 0x7000; i < 0x8000; i += 64)
                {   for (j = 0; j < 64; j++)
                    {   if (memory[i + j] != 0x00 && memory[i + j] != 0x20)
                        {   found = i;
                }   }   }
                for (i = 0x7000; i <= found; i += 64)
                {   zstrncpy(listingbuf, (const char*) &memory[i], 64);
                    zprintf(TEXTPEN_LOG, "%s\n", listingbuf);
                }
                zprintf(TEXTPEN_LOG, "\n");
            adefault:
                zprintf(TEXTPEN_ERROR, "Unsupported language!\n\n"); // localize
            }
        adefault:
            zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }
    acase MENUITEM_LOADBIN:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            if (address1 == OUTOFRANGE)
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    MAX_ADDR
                );
            } else
            {   cd_projects();
                if (getsize((STRPTR) thearg[2]) == 0)
                {   fixextension(filekind[KIND_BIN].extension[0], (STRPTR) thearg[2], FALSE, "");
                }
                localsize = (int) getsize((STRPTR) thearg[2]);
                if (localsize + address1 > MAX_ADDR + 1)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_ENGINE_TOOLARGE2,
                            "File is too large!\n\n"
                    )   );
                } elif ((TheLocalHandle = fopen((const char*) thearg[2], "rb")))
                {   if (fread(&memory[address1], (size_t) localsize, 1, TheLocalHandle) == 1)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                    } else
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                    }
                    DISCARD fclose(TheLocalHandle);
                    // TheLocalHandle = NULL;
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
        }   }
    acase MENUITEM_LOADSYM:
        if (allowable(TRUE))
        {   if (!thearg[1][0])
            {   userlabels = 0;
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   loadsym_full(thearg[1]);
        }   }
    acase MENUFAKE_N:
        if (allowable(TRUE))
        {   if     (!strcmp((const char*) thearg[1], "0"))
            {   style = STYLE_SIGNETICS1;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTATION_SIG1, "Notation is now non-extended Signetics.\n\n"));
                update_notation();
            } elif (!strcmp((const char*) thearg[1], "1"))
            {   style = STYLE_SIGNETICS2;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTATION_SIG2, "Notation is now extended Signetics.\n\n"    ));
                update_notation();
            } elif (!strcmp((const char*) thearg[1], "2"))
            {   style = STYLE_OLDCALM;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTATION_OLDCALM, "Notation is now old CALM.\n\n"           ));
                update_notation();
            } elif (!strcmp((const char*) thearg[1], "3"))
            {   style = STYLE_NEWCALM;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTATION_NEWCALM, "Notation is now new CALM.\n\n"           ));
                update_notation();
            } elif (!strcmp((const char*) thearg[1], "4"))
            {   style = STYLE_IEEE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTATION_IEEE, "Notation is now IEEE-694.\n\n"              ));
                update_notation();
            } else
            {   commandusage(command);
        }   }
    acase MENUITEM_PB:
        if (allowable(TRUE))
        {   if (pausebreak)
            {   pausebreak = FALSE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_PB_OFF, "Pause after breakpoints/watchpoints is now off.\n\n"));
            } else
            {   pausebreak = TRUE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_PB_ON,  "Pause after breakpoints/watchpoints is now on.\n\n" ));
        }   }
    acase MENUITEM_PL:
        if (allowable(TRUE))
        {   if (pauselog)
            {   pauselog = FALSE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_PL_OFF, "Pause after logging is now off.\n\n"));
            } else
            {   pauselog = TRUE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_PL_ON,  "Pause after logging is now on.\n\n" ));
        }   }
    acase MENUITEM_EQUALS:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   if (thearg[2][0]) { strcat(thearg[1], " "); strcat(thearg[1], thearg[2]); }
                if (thearg[3][0]) { strcat(thearg[1], " "); strcat(thearg[1], thearg[3]); }
                if (thearg[4][0]) { strcat(thearg[1], " "); strcat(thearg[1], thearg[4]); }
                if (thearg[5][0]) { strcat(thearg[1], " "); strcat(thearg[1], thearg[5]); }
                if (thearg[6][0]) { strcat(thearg[1], " "); strcat(thearg[1], thearg[6]); }
                address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE); // or address1 = parsenumber(thearg[1]));
                if (address1 == OUTOFRANGE)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        MAX_ADDR
                    );
                } else
                {   DISCARD number_to_friendly(address1, (STRPTR) friendly, FALSE, 1, 0, TRUE);
                    j = 0;
                    started = FALSE;
                    for (i = 0; i < 15; i++) // only expects up to 32K
                    {   if (address1 & (0x4000 >> i))
                        {   started = TRUE;
                            tempstring[j++] = '1';
                        } else
                        {   if (started)
                            {   tempstring[j++] = '0';
                    }   }   }
                    if (!started)
                    {   // assert(j == 0);
                        tempstring[j++] = '0';
                    }
                    tempstring[j] = EOS;
                    if (ISQWERTY && address1 <= 31)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%%%s, @%o, !%d, $%X, %s\n", tempstring, address1, address1, address1, asciiname_short[address1]);
                    } elif (ISQWERTY && address1 <= 127)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%%%s, @%o, !%d, $%X, '%c'\n", tempstring, address1, address1, address1, address1);
                    } elif (!ISQWERTY && machine != INTERTON && address1 <= 255)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%%%s, @%o, !%d, $%X, '%c'\n", tempstring, address1, address1, address1, guestchar((UBYTE) address1));
                    } else
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%%%s, @%o, !%d, $%X\n", tempstring, address1, address1, address1);
                    }

                    if (mirror_r[address1] != address1 || mirror_w[address1] != address1)
                    {   DISCARD number_to_friendly(mirror_r[address1], (STRPTR) friendly, TRUE, 0, 15, TRUE);
                        zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_READMIRROR,  "Read mirror of %s." ), friendly);
                        zprintf(TEXTPEN_CLIOUTPUT, " ");
                        DISCARD number_to_friendly(mirror_w[address1], (STRPTR) friendly, TRUE, 0, 15, TRUE);
                        zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WRITEMIRROR, "Write mirror of %s."), friendly);
                        zprintf(TEXTPEN_CLIOUTPUT, "\n");
                    }
                    /* This is redundant now as all data comments have it...
                    if (memflags[address1] & READONCE)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "Read-once!\n");
                    } */
                    if (memflags[address1] & NOREAD)
                    {   if (memflags[address1] & NOWRITE)
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND3, "Unmapped"));
                        } else
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND4, "Write-only"));
                    }   }
                    else
                    {   if (memflags[address1] & NOWRITE)
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND5, "Read-only"));
                        } else
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND5, "Read/write"));
                    }   }
                    if (memflags[address1] & BREAKPOINT)
                    {   if (bp[address1].the2nd == COND_UN)
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND1, "Breakpoint"));
                        } else
                        {   makestrings(&bp[address1]);
                            zprintf
                            (   TEXTPEN_CLIOUTPUT,
                                "%s %s %s %s %s.\n",
                                LLL(MSG_LEGEND1, "Breakpoint"),
                                LLL(MSG_WHEN, "when"),
                                firststring,
                                condstring,
                                secondstring
                            );
                    }   }
                    if (memflags[address1] & WATCHPOINT)
                    {   if (wp[address1].the2nd == COND_UN)
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_LEGEND7, "Watchpoint"));
                        } else
                        {   makestrings(&wp[address1]);
                            zprintf
                            (   TEXTPEN_CLIOUTPUT,
                                "%s %s %s %s %s.\n",
                                LLL(MSG_LEGEND7, "Watchpoint"),
                                LLL(MSG_WHEN, "when"),
                                firststring,
                                condstring,
                                secondstring
                            );
                    }   }
                    zprintf(TEXTPEN_CLIOUTPUT, "Coverage: %s\n", coveragename[coverage[address1] & COVERAGE_BITS]);
                    if (address1 <= 255)
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%s %s\n", LLL(MSG_OPCODE, "Opcode:"), opcodes[style][address1].name);
                    }

                    show_data_comment(address1, 1, NULL);
                    if
                    (   ( machine == ARCADIA                         && interpret_uvi(            address1))
                     || ((machine == INTERTON || machine == ELEKTOR) && interpret_intertonelektor(address1))
                     || ( memmap == MEMMAP_F                         && interpret_psgs(           address1))
                     || ( machines[machine].pvis                     && interpret_pvis(           address1))
                    )
                    {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n", interpretstr);
                    }

                    zprintf(TEXTPEN_CLIOUTPUT, "\n");
            }   }
            else
            {   tabpos = 0;
                for (i = 0; i <= 0x7FFF; i++)
                {   DISCARD number_to_friendly(i, (STRPTR) friendly, FALSE, 2, 0, TRUE);
                }
                if (!tabpos)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.", LLL(MSG_NONE, "None"));
                }
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
                check_labels();
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUITEM_R:
        if (!stricmp((const char*) thearg[1], "F"))
        {   clearruntos();
            runtoframe = TRUE;
            emu_unpause();
        } elif (!stricmp((const char*) thearg[1], "I"))
        {   if (machines[machine].pvis || machine == INSTRUCTOR || machine == TWIN || machine == PHUNSY || machine == BINBUG)
            {   clearruntos();
                runtointerrupt = TRUE;
                emu_unpause();
            } else // eg. ARCADIA, PIPBUG, CD2650, PONG, TYPERIGHT
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "L"))
        {   if (allowable(TRUE))
            {   clearruntos();
                runtoloopend = TRUE;
                emu_unpause();
        }   }
        elif (!stricmp((const char*) thearg[1], "R"))
        {   if (hasrastlines())
            {   clearruntos();
                rastn = cpuy + 1;
                if (rastn >= PVI_RASTLINES)
                {   rastn = 0;
                }
                emu_unpause();
            } else // eg. PIPBUG, BINBUG, INSTRUCTOR, CD2650, PHUNSY, PONG, TYPERIGHT
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
        elif (!stricmp((const char*) thearg[1], "S"))
        {   if (allowable(TRUE))
            {   if ((psu & PSU_SP) == 0)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        (STRPTR) LLL(
                            MSG_RUNNING_TO,
                            "Running to $%X.\n\n"
                        ),
                        ras[7]
                    );
                    clearruntos();
                    memflags[ras[7]] |= BREAKPOINT;
                    emu_unpause();
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        (STRPTR) LLL(
                            MSG_RUNNING_TO,
                            "Running to $%X.\n\n"
                        ),
                        ras[(psu & PSU_SP) - 1]
                    );
                    clearruntos();
                    memflags[ras[(psu & PSU_SP) - 1]] |= BREAKPOINT;
                    emu_unpause();
        }   }   }
        else // R <number>
        {   if (hasrastlines())
            {   clearruntos();
                DISCARD stcd_l((const char*) thearg[1], (void*) &rastn); // string -> decimal number
                /* if (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR)
                {   rastn += USG_YMARGIN;
                } */
                emu_unpause();
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        }   }
    acase MENUITEM_READPORT:
        if (allowable(TRUE))
        {   if (!stricmp(thearg[1], "CTRL"))
            {   zprintf(TEXTPEN_CLIOUTPUT, "$%02X\n\n", readport(PORTC));
            } elif (!stricmp(thearg[1], "DATA"))
            {   zprintf(TEXTPEN_CLIOUTPUT, "$%02X\n\n", readport(PORTD));
            } else
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                if (address1 >= 0 && address1 <= 255)
                {   zprintf(TEXTPEN_CLIOUTPUT, "$%02X\n\n", readport(address1));
                } else
                {   commandusage(MENUITEM_READPORT);
        }   }   }
    acase MENUITEM_REL:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address1 = (address1 & PAGE) + ((address1 + 2) & NONPAGE);
            if (thearg[2][0] == '*')
            {   indirect = TRUE;
                address2 = parse_expression((STRPTR) &thearg[2][1], MAX_ADDR, FALSE);
            } else
            {   indirect = FALSE;
                address2 = parse_expression((STRPTR)  thearg[2]   , MAX_ADDR, FALSE);
            }
            if (address1 == OUTOFRANGE || address2 == OUTOFRANGE)
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                        0,
                    MAX_ADDR
                );
            } elif ((address1 & PAGE) != (address2 & PAGE))
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_SAMEPAGE, "Addresses must be on the same page!\n\n"));
            } else
            {   address3 =  address1 & PAGE;
                address1 &= NONPAGE;
                address2 &= NONPAGE;
                if (address2 < address1 - 64)
                {   address2 += PLEN; // or could do address1 -= PLEN;
                } elif (address2 > address1 + 63)
                {   address1 += PLEN; // or could do address2 -= PLEN;
                }
                if (address2 < address1 - 64 || address2 > address1 + 63)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        address3 + ((address1 - 64) & NONPAGE),
                        address3 + ((address1 + 63) & NONPAGE)
                    );
                } else
                {   result = address2 - address1;
                    if (result < 0)
                    {   result = 0x80 + result; // -64..-1 -> $40..$7F
                    }
                    if (indirect)
                    {   result += 0x80;
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "$%02X\n\n", result);
        }   }   }
    acase MENUITEM_RENAME:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } elif (!drive[debugdrive].inserted)
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NODISK, "No disk is inserted!\n\n"));
        } else
        {   dir_disk(TRUE, debugdrive);
            found2 = FALSE;
            switch (machine)
            {
            case BINBUG:
                for (i = 0; i < 100; i++)
                {   if (drive[0].filename[i][0] != EOS)
                    {   drive[0].filename[i][10] = EOS; // to avoid a spurious GCC warning
                        strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                        strcat((char*) tempstring, ".");
                        strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = binbug_rename_file(i, thearg[2]);
                            if (found2)
                            {   binbug_dir_disk(TRUE, debugdrive);
                            }
                            break; // for speed
                }   }   }
            acase CD2650:
                for (i = 0; i < 64; i++)
                {   if (drive[0].filename[i][0] != EOS)
                    {   drive[0].filename[i][8] = EOS; // to avoid a spurious GCC warning
                        strcpy((char*) tempstring, (const char*) drive[0].filename[i]); // spurious GCC warning if we use sprintf() for this
                        strcat((char*) tempstring, ".");
                        strcat((char*) tempstring, (const char*) drive[0].fileext[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = cd2650_rename_file(i, thearg[2]);
                            if (found2)
                            {   cd2650_dir_disk(TRUE, debugdrive);
                            }
                            break; // for speed
                }   }   }
            acase TWIN:
                for (i = 0; i < 78; i++)
                {   if (drive[debugdrive].filename[i][0] != EOS)
                    {   sprintf((char*) tempstring, "%s", drive[debugdrive].filename[i]);
                        if (!stricmp((const char*) tempstring, (const char*) thearg[1]))
                        {   found2 = twin_rename_file(i, debugdrive, thearg[2]);
                            if (found2)
                            {   twin_dir_disk(TRUE, debugdrive);
                            }
                            break; // for speed
            }   }   }   }
            if (found2)
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
        }   }
    acase MENUITEM_SAVEBIN:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (check_range(address1, address2))
            {   cd_projects();
                fixextension(filekind[KIND_BIN].extension[0], (STRPTR) thearg[3], TRUE, "");
                if ((TheLocalHandle = fopen((const char*) thearg[3], "wb")))
                {   DISCARD fwrite(&memory[address1], (size_t) (address2 - address1 + 1), 1, TheLocalHandle);
                    DISCARD fclose(TheLocalHandle);
                    // TheLocalHandle = NULL;
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
#ifdef AMIGA
                writeicon(KIND_BIN, (STRPTR) thearg[3]);
#endif
                cd_progdir();
        }   }
    acase MENUITEM_SAVEAOF:
        if (allowable(TRUE))
        {   if (!thearg[3][0])
            {   if (file_game[0])
                {   strcpy(thearg[3], file_game);
                } else
                {   strcpy(thearg[3], "Untitled");
            }   }
            if (thearg[1][0] && thearg[2][0] && thearg[3][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (thearg[4][0])
                {   address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR, FALSE);
                } else
                {   address3 = (startaddr_h * 256) + startaddr_l;
                }
                if
                (   address1 >  address2 // perhaps we might want a different error message for this case
                 || address1 == OUTOFRANGE
                 || address2 == OUTOFRANGE
                 || address3 == OUTOFRANGE
                )
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        MAX_ADDR
                    );
                } else
                {   if (thearg[5][0])
                    {   preferredsize = readbase((STRPTR) thearg[5], FALSE);
                    } else
                    {   preferredsize = (machine == ELEKTOR) ? 16 : 30;
                    }
                    if (preferredsize < 1 || preferredsize > 255)
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_INVALIDRANGE,
                                "Valid range is $%X..$%X!\n\n"
                            ),
                            1,
                            0xFF
                        );
                    } else
                    {   cd_projects(); // or perhaps cd_games()?
                        if (machine == ELEKTOR)
                        {   fixextension(filekind[KIND_EOF].extension[0], (STRPTR) thearg[3], TRUE, "");
                            if (save_eof((STRPTR) thearg[3], address1, address2, address3, preferredsize))
                            {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                            } else
                            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                        }   }
                        else
                        {   fixextension(filekind[KIND_AOF].extension[0], (STRPTR) thearg[3], TRUE, "");
                            if (save_aof((STRPTR) thearg[3], address1, address2, address3, preferredsize))
                            {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                            } else
                            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                        }   }
                        cd_progdir();
        }   }   }   }
    acase MENUITEM_SAVEBPNF:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (check_range(address1, address2))
            {   cd_projects();
                fixextension(filekind[KIND_BPNF].extension[0], (STRPTR) thearg[3], TRUE, "");
                if (save_bpnf((STRPTR) thearg[3], address1, address2))
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
        }   }
    acase MENUITEM_SAVESMS:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            if (check_range(0, address1))
            {   cd_projects();
                fixextension(filekind[KIND_SMS].extension[0], (STRPTR) thearg[3], TRUE, "");
                if (save_sms((STRPTR) thearg[2], address1))
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
        }   }
    acase MENUITEM_SAVECMD:
        if (!HASDISK)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } else
        {   if (!thearg[3][0])
            {   if (file_game[0])
                {   strcpy(thearg[3], file_game);
                } else
                {   strcpy(thearg[3], "Untitled");
            }   }
            address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (thearg[4][0])
            {   address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR, FALSE);
            } else
            {   address3 = (startaddr_h * 256) + startaddr_l;
            }
            if
            (   address1 >  address2 // perhaps we might want a different error message for this case
             || address1 == OUTOFRANGE
             || address2 == OUTOFRANGE
             || address3 == OUTOFRANGE
            )
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    MAX_ADDR
                );
            } else
            {   if     (machine == BINBUG && stricmp((const char*) thearg[0], "SAVECMD" ))
                {   zprintf(TEXTPEN_ERROR, "Assuming you meant SAVECMD.\n");
                } elif (machine == CD2650 && stricmp((const char*) thearg[0], "SAVEIMAG"))
                {   zprintf(TEXTPEN_ERROR, "Assuming you meant SAVEIMAG.\n");
                } elif (machine == TWIN   && stricmp((const char*) thearg[0], "SAVEMOD" ))
                {   zprintf(TEXTPEN_ERROR, "Assuming you meant SAVEMOD.\n");
                }
                cd_projects();
                switch (machine)
                {
                case BINBUG:
                    fixextension(filekind[KIND_CMD].extension[0], (STRPTR) thearg[3], TRUE, "");
                    ok = save_cmd_or_imag((STRPTR) thearg[3], address1, address2, address3);
                acase TWIN:
                    fixextension(filekind[KIND_MOD].extension[0], (STRPTR) thearg[3], TRUE, "");
                    ok = save_mod((STRPTR) thearg[3], address1, address2, address3);
                acase CD2650:
                    fixextension(filekind[KIND_IMAG].extension[0], (STRPTR) thearg[3], TRUE, "");
                    ok = save_cmd_or_imag((STRPTR) thearg[3], address1, address2, address3);
                adefault:
                    ok = FALSE; // to avoid a spurious SAS/C warning
                }
                if (ok)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
        }   }
    acase MENUITEM_SAVEHEX:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            if (check_range(address1, address2))
            {   cd_projects();
                fixextension(filekind[KIND_HEX].extension[0], (STRPTR) thearg[3], TRUE, "");
                if (save_iof((STRPTR) thearg[3], address1, address2))
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                }
                cd_progdir();
        }   }
    acase MENUITEM_SAVESYM:
        if (allowable(TRUE))
        {   cd_projects();
            fixextension(filekind[KIND_SYM].extension[0], (STRPTR) thearg[1], TRUE, "");
            if ((TheLocalHandle = fopen((const char*) thearg[1], "wb")))
            {   savesym(TheLocalHandle);
                DISCARD fclose(TheLocalHandle);
                // TheLocalHandle = NULL;
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
            }
            cd_progdir();
        }
    acase MENUITEM_SAVETVC:
        if (machine != ELEKTOR)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
        } else
        {   if (!thearg[3][0])
            {   if (file_game[0])
                {   strcpy(thearg[3], file_game);
                } else
                {   strcpy(thearg[3], "Untitled");
            }   }
            if (thearg[1][0] && thearg[2][0] && thearg[3][0])
            {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
                if (thearg[4][0])
                {   address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR, FALSE);
                } else
                {   address3 = (startaddr_h * 256) + startaddr_l;
                }
                if
                (   address1 >  address2 // perhaps we might want a different error message for this case
                 || address1 == OUTOFRANGE
                 || address2 == OUTOFRANGE
                 || address3 == OUTOFRANGE
                )
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        MAX_ADDR
                    );
                } else
                {   cd_projects(); // or perhaps cd_games()?
                    fixextension(filekind[KIND_TVC].extension[0], (STRPTR) thearg[3], TRUE, "");
                    if ((TheLocalHandle = fopen((const char*) thearg[3], "wb")))
                    {   tempdata[0] = 2;
                        tempdata[1] = address1 / 256;
                        tempdata[2] = address1 % 256;
                        tempdata[3] = address3 / 256;
                        tempdata[4] = address3 % 256;
                        DISCARD fwrite(tempdata, 5, 1, TheLocalHandle);
                        DISCARD fwrite(&memory[address1], address2 - address1 + 1, 1, TheLocalHandle);
                        DISCARD fclose(TheLocalHandle);
                        // TheLocalHandle = NULL;
                        zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                    } else
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
                    }
                    cd_progdir();
        }   }   }
    acase MENUITEM_SWAP:
        if (allowable(TRUE))
        {   address1 = parse_expression((STRPTR) thearg[1], MAX_ADDR, FALSE);
            address2 = parse_expression((STRPTR) thearg[2], MAX_ADDR, FALSE);
            address3 = parse_expression((STRPTR) thearg[3], MAX_ADDR, FALSE);
            if
            (   address1 >  address2
             || address1 == OUTOFRANGE
             || address2 == OUTOFRANGE
             || address3 == OUTOFRANGE
            )
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL(
                        MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    MAX_ADDR
                );
            } else
            {   for (i = 0; i <= address2 - address1; i++)
                {   t                    = memory[address1 + i];
                    memory[address1 + i] = memory[address3 + i];
                    memory[address3 + i] = t;
                }
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }
    acase MENUITEM_SWAPDISKS:
        if (allowable(TRUE))
        {   if (machines[machine].drives < 2)
            {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
            } else
            {   address1 = parse_expression((STRPTR) thearg[1], machines[machine].drives - 1, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], machines[machine].drives - 1, FALSE);
                if (address1 < 0 || address1 >= machines[machine].drives || address2 < 0 || address2 >= machines[machine].drives)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        machines[machine].drives - 1
                    );
                } elif (address1 == address2)
                {   zprintf(TEXTPEN_CLIOUTPUT, "Both drives are the same!\n\n");
                } else
                {   tempdrive       = drive[address1];
                    drive[address1] = drive[address2];
                    drive[address2] = tempdrive;

                    update_floppydrive(TRUE, address1);
                    update_floppydrive(TRUE, address2);
#ifdef WIN32
                    if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
                        zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        }   }   }
    acase MENUITEM_SYSTEM:
        cleanexit(EXIT_SUCCESS);
    acase MENUITEM_T:
        if (allowable(TRUE))
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_ENGINE_TRACECPU,
                    "CPU tracing"
            )   );
            fliplog(&trace);
            if (trace && verbosity == VERBOSITY_TABLE)
            {   zprintf
                (   TEXTPEN_TRACE,
                    "Loca InOpAd Mnemoni XRU  IAdd IV EAdd    R0 R1 R2 R3 R4 R5 R6 PU PL IAR\n" \
                    "---- ------ ------- --- ----- -- ----    -- -- -- -- -- -- -- -- -- ----\n"
                );
            }
            if (!paused)
            {   crippled = TRUE;
                reset_fps();
                updatemenus();
        }   }
    acase MENUITEM_TRAIN:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   trainval = parse_expression((STRPTR) thearg[1], 255, FALSE);
                if (trainval == OUTOFRANGE)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_INVALIDRANGE,
                            "Valid range is $%X..$%X!\n\n"
                        ),
                        0,
                        255
                    );
                } else
                {   for (i = 0; i <= 0x7FFF; i++)
                    {   if
                        (   !(memflags[i] & (NOREAD | NOWRITE))
                         && memory[i] == (UBYTE) trainval
                        )
                        {   DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                            zprintf(TEXTPEN_CLIOUTPUT, "%s\n", friendly);
                            memflags[i] |= TRAINABLE;
                        } else
                        {   memflags[i] &= ~(TRAINABLE);
                    }   }
                    zprintf(TEXTPEN_CLIOUTPUT, "\n");
            }   }
            else
            {   found2 = FALSE;
                for (i = 0; i <= 0x7FFF; i++)
                {   if
                    (   (memflags[i] & TRAINABLE)
                     && memory[i] != (UBYTE) trainval
                    )
                    {   found2 = TRUE;
                        DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                        if (memory[i] > (UBYTE) trainval)
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s (+%3d) \n", friendly, memory[i] - trainval);
                        } else
                        {   zprintf(TEXTPEN_CLIOUTPUT, "%s (-%3d) \n", friendly, trainval - memory[i]);
                }   }   }
                if (!found2)
                {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_NOTHINGFOUND, "Nothing found.\n"));
                }
                zprintf(TEXTPEN_CLIOUTPUT, "\n");
        }   }
    acase MENUFAKE_TU:
        if (allowable(TRUE))
        {   if (thearg[1][0] < '0' || thearg[1][0] > '2' || thearg[1][1])
            {   commandusage(MENUFAKE_TU);
            } else
            {   timeunit = thearg[1][0] - '0';
                changetimeunitnames();
                update_opcodes();
                if (subwin[SUBWINDOW_MONITOR_CPU].hwnd)
                {   close_subwindow(SUBWINDOW_MONITOR_CPU);
                    view_monitor(SUBWINDOW_MONITOR_CPU);
                }
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
#ifdef AMIGA
                debugger_enter();
#endif
        }   }
    acase MENUFAKE_VERBOSITY:
        if (allowable(TRUE))
        {   if (thearg[1][0] < '0' || thearg[1][0] > '2' || thearg[1][1] || thearg[2][0])
            {   commandusage(command);
            } else
            {   verbosity = thearg[1][0] - '0';
                switch (verbosity)
                {
                case  0: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_VB_0, "Minimum verbosity.\n\n" ));
                acase 1: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_VB_1, "Table tracing mode.\n\n"));
                acase 2: zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_VB_2, "Maximum verbosity.\n\n" ));
        }   }   }
    acase MENUITEM_WARN:
        if (allowable(TRUE))
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_DEBUG_ASMWARNINGS,
                    "Assembler warnings"
            )   );
            fliplog(&warn);
        }
    acase MENUITEM_WC:
        if (allowable(TRUE))
        {   if (thearg[2][0])
            {   address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], LASTTOKEN, FALSE);
                if
                (   address1 != OUTOFRANGE
                 && address2 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   memflags[i] &= ~(WATCHPOINT);
                    }
                    update_memory(TRUE);
                    update_monitor(TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGEWP,
                            "Valid range is $0000..$7FFF and %s..%s!\n\n"
                        ),
                        flagname[NAME_R0].shorter[style],
                        flagname[NAME_R6].shorter[style]
                    );
            }   }
            elif (thearg[1][0])
            {   address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, FALSE);
                if (address1 < 0 || address1 > LASTTOKEN)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(
                            MSG_INVALIDRANGEWP,
                            "Valid range is $0000..$7FFF and %s..%s!\n\n"
                        ),
                        flagname[NAME_R0].shorter[style],
                        flagname[NAME_R6].shorter[style]
                    );
                } else
                {   ok = FALSE;
                    if (memflags[address1] & WATCHPOINT)
                    {   memflags[address1] &= ~(WATCHPOINT);
                        ok = TRUE;
                    }
                    DISCARD number_to_friendly(address1, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                    if (ok)
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_CLEAREDWP,
                                "Cleared data watchpoint at %s.\n\n"
                            ),
                            friendly
                        );
                        update_memory(TRUE);
                        update_monitor(TRUE);
                    } else
                    {   zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            LLL
                            (   MSG_ENGINE_WPNOTFOUND,
                                "Watchpoint not found at %s!\n\n"
                            ),
                            friendly
                        );
            }   }   }
            else
            {   ok = FALSE;
                for (address1 = 0; address1 <= LASTTOKEN; address1++)
                {   if (memflags[address1] & WATCHPOINT)
                    {   memflags[address1] &= ~(WATCHPOINT);
                        ok = TRUE;
                }   }
                if (ok)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_ENGINE_CLEAREDWPS,
                            "Cleared all data watchpoints.\n\n"
                        )
                    );
                    update_memory(TRUE);
                    update_monitor(TRUE);
                } else
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL
                        (   MSG_NOWPS,
                            "No watchpoints to clear!\n\n"
                        )
                    );
        }   }   }
    acase MENUITEM_WL:
        if (allowable(TRUE))
        {   ok = FALSE;
            for (i = 0; i <= LASTTOKEN; i++)
            {   if (memflags[i] & WATCHPOINT)
                {   DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                    zprintf(TEXTPEN_CLIOUTPUT, "%s", friendly);

                    switch (wp[i].the2nd)
                    {
                    case COND_UN:
                        zprintf(TEXTPEN_CLIOUTPUT, "\n");
                    acase COND_MASK:
                        dec_to_bin((UBYTE) wp[i].the3rd);
                        zprintf(TEXTPEN_CLIOUTPUT, " ");
                        zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_BITSONLY, "(bits %s only)\n"), v_pse);
                    adefault:
                        makestrings(&wp[i]);
                        zprintf
                        (   TEXTPEN_CLIOUTPUT,
                            " %s %s %s %s\n",
                            LLL(MSG_WHEN, "when"),
                            firststring,
                            condstring,
                            secondstring
                        );
                    }
                    ok = TRUE;
            }   }
            if (ok)
            {   zprintf(TEXTPEN_CLIOUTPUT, "\n");
            } else
            {   zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%s.\n\n",
                    LLL(
                        MSG_NONE,
                        "None"
                )   );
        }   }
    acase MENUITEM_WP:
        if (allowable(TRUE))
        {   if (thearg[5][0])
            {   // WP <start-address> <end-address> <address/register> <condition> <value>
                address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], LASTTOKEN, FALSE);
                the1st   = parse_expression((STRPTR) thearg[3], ALLTOKENS, FALSE);
                the2nd   = string_to_cond(  (STRPTR) thearg[4]);
                address3 = parse_expression((STRPTR) thearg[5], MAX_ADDR,  FALSE); // not really an address
                if
                (   address1 != OUTOFRANGE
                 && address2 != OUTOFRANGE
                 && address3 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   DISCARD wp_add(i, the1st, the2nd, address3, 0xFF, FALSE);
                    }
                    update_memory(TRUE);
                    if (!watchreads && !watchwrites)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_WP);
            }   }
            elif (thearg[4][0])
            {   // WP <start-address> <address/register> <condition> <value>
                address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, FALSE);
                the1st   = parse_expression((STRPTR) thearg[2], ALLTOKENS, FALSE);
                the2nd   = string_to_cond((STRPTR) thearg[3]);
                address3 = parse_expression((STRPTR) thearg[4], MAX_ADDR, FALSE); // not really an address
                DISCARD wp_add(address1, the1st, the2nd, address3, 0xFF, TRUE);
            } elif (thearg[3][0])
            {   commandusage(MENUITEM_WP);
            } elif (thearg[2][0])
            {   // WP <start-address> <end-address>
                address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, FALSE);
                address2 = parse_expression((STRPTR) thearg[2], LASTTOKEN, FALSE);
                if
                (   address1 != OUTOFRANGE
                 && address2 != OUTOFRANGE
                 && address1 <= address2
                )
                {   for (i = address1; i <= address2; i++)
                    {   DISCARD wp_add(i, 0, COND_UN, 0, 0xFF, FALSE);
                    }
                    update_memory(TRUE);
                    if (!watchreads && !watchwrites)
                    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
                    }
                    zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_WP);
            }   }
            else
            {   // WP <start-address>[:mask]
                address1 = parse_expression((STRPTR) thearg[1], LASTTOKEN, TRUE);
                DISCARD wp_add(address1, 0, COND_UN, 0, watchmask, TRUE);
        }   }
    acase MENUITEM_WR:
        if (allowable(TRUE))
        {   if (watchreads)
            {   watchreads = FALSE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WR_OFF, "Watch reads off.\n\n"));
            } else
            {   watchreads = TRUE;
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WR_ON,  "Watch reads on.\n\n" ));
        }   }
    acase MENUFAKE_WW:
        if (allowable(TRUE))
        {   if (thearg[1][0])
            {   if   (!stricmp((const char*) thearg[1], "NONE") || !stricmp((const char*) thearg[1], "N") || !strcmp((const char*) thearg[1], "0") || !stricmp((const char*) thearg[1], "OFF")) { watchwrites = WATCH_NONE; zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK")); }
                elif (!stricmp((const char*) thearg[1], "SOME") || !stricmp((const char*) thearg[1], "S") || !strcmp((const char*) thearg[1], "1")                                 ) { watchwrites = WATCH_SOME; zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK")); }
                elif (!stricmp((const char*) thearg[1], "ALL" ) || !stricmp((const char*) thearg[1], "A") || !strcmp((const char*) thearg[1], "2")                                 ) { watchwrites = WATCH_ALL ; zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK")); }
                else
                {   commandusage(command);
                    zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_CURRENTSETTING, "Current setting is %s.\n\n"), wwname[watchwrites]);
            }   }
            else
            {   commandusage(command);
                zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_CURRENTSETTING, "Current setting is %s.\n\n"), wwname[watchwrites]);
        }   }
    acase MENUITEM_WRITEPORT:
        if (allowable(TRUE))
        {   address2 = readbase((STRPTR) thearg[2], FALSE);
            if (!stricmp(thearg[1], "CTRL"))
            {   writeport(PORTC, (UBYTE) address2);
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } elif (!stricmp(thearg[1], "DATA"))
            {   writeport(PORTD, (UBYTE) address2);
                zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
            } else
            {   address1 = readbase((STRPTR) thearg[1], FALSE);
                if (address1 >= 0 && address1 <= 255)
                {   writeport(address1, (UBYTE) address2);
                   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
                } else
                {   commandusage(MENUITEM_WRITEPORT);
    }   }   }   }

    return FALSE;
}
