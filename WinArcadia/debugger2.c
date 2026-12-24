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

// #define CHECKLITERALS
// whether check_labels() should also check for any tokens/symbols/labels
// which could be interpreted as hex literals

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT int foundequiv;

EXPORT const TEXT led_chars[128 + 1] =
// 0               1               2               3
// 0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF
  " ·'·,·17_=····J·············u·J·'r·n···7········1······nLC···GU0" \
  "-=······=······3r··?n···c··2o·da·cuo··49·····5Y9·F·Ph·HAtE··66·8";

EXPORT const TEXT pswbit[STYLES][9 + 1] =
{ "SFIDRWOMC", "SFIDRWOMC", "IOFHBWVLC", "IOFHBWVLC", "SFIDRWOMC"
};

EXPORT const STRPTR ccstring[STYLES][4] =
{ { "eq",
    "gt",
    "lt",
    "un"
  },
  { "eq",
    "gt",
    "lt",
    "un"
  },
  { ",EQ",
    ",GT",
    ",LT",
    "   "
  },
  { ",EQ",
    ",GT",
    ",LT",
    "   "
  },
  { "EQ",
    "GT",
    "LT",
    "  "
} };

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                     assembling,
                                      yank;
IMPORT       UBYTE                    banked,
                                      coverage_io[258],
                                      memory[32 * KILOBYTE],
                                      psu, psl,
                                      q_bank[16][16384],
                                      r[7],
                                      u_bank[16][2048],
                                      watchmask;
IMPORT const UBYTE                    from_a[2][24];
IMPORT       TEXT                     asciiname_short[259][3 + 1],
                                      firststring[FRIENDLYLENGTH + 1],
                                      friendly[FRIENDLYLENGTH + 1],
                                      gtempstring[1024],
                                      letters[8 + 1],
                                      olduserinput[HISTORYLINES][MAX_PATH + 80 + 1],
                                      ProgDir[MAX_PATH + 1],
                                      secondstring[FRIENDLYLENGTH + 1],
                                      userinput[MAX_PATH + 80 + 1],
                                      XStr[4 + 1], YStr[3 + 1];
IMPORT const TEXT                     arcadia_chars[64 + 1],
                                      astrowars_chars[256 + 1],
                                      cd2650_chars[128 + 1],
                                      elektor_chars1[256 + 1],
                                      galaxia_chars[128 + 1],
                                      instructor_chars1[256 + 1],
                                      lb_chars[256 + 1];
IMPORT       UWORD                    iar,
                                      mirror_r[32768],
                                      mirror_w[32768],
                                      ras[8];
IMPORT       ULONG                    asicreads[32768],
                                      asicwrites[32768],
                                      coverage[32768],
                                      cycles_2650,
                                      region;
IMPORT       STRPTR                   colourname[8],
                                      condstring,
                                      timeunitstr1,
                                      timeunitstr2;
IMPORT const STRPTR                   coveragename[32],
                                      hexchars[STYLES],
                                      tokenname[LASTTOKEN - FIRSTTOKEN + 1][STYLES];
IMPORT       char                     pslbits[6 + 1],
                                      psubits[5 + 1],
                                      v_pse[9 + 1];
IMPORT       int                      cd2650_dosver,
                                      cpux, cpuy,
                                      firstdosequiv, lastdosequiv,
                                      flagline,
                                      friendlycolour,
                                      lastparse,
                                      memmap,
                                      machine,
                                      pass,
                                      phunsy_biosver,
                                      ppc,
                                      pvibase,
                                      rastn,
                                      runtoframe,
                                      runtointerrupt,
                                      runtoloopend,
                                      selbst_biosver,
                                      style,
                                      tabpos,
                                      timeunit,
                                      twin_dosver,
                                      userlabels,
                                      verbosity,
                                      watchreads,
                                      watchwrites,
                                      whichgame;
IMPORT       float                    dividend;
IMPORT       MEMFLAG                  memflags[ALLTOKENS];
IMPORT       struct ConditionalStruct bp[32768],
                                      wp[ALLTOKENS];
IMPORT       struct EquivalentStruct  equivalents[],
                                      symlabel[SYMLABELS_MAX + 1];
IMPORT       struct FlagNameStruct    flagname[CPUTIPS];
IMPORT       struct IdealStruct       idealfreq_ntsc[256],
                                      idealfreq_pal[256];
IMPORT       struct IOPortStruct      ioport[258];
IMPORT const struct KindStruct        filekind[KINDS];
IMPORT const struct KnownStruct       known[KNOWNGAMES];
IMPORT       struct MachineStruct     machines[MACHINES];
IMPORT const struct MenuStruct        menuinfo1[MENUITEMS],
                                      menuinfo2[MENUOPTS];
IMPORT       struct NoteStruct        notes[NOTES + 1];
IMPORT       struct PathStruct        paths[PATHS];
IMPORT       struct SubWindowStruct   subwin[SUBWINDOWS];
#ifdef AMIGA
    IMPORT   BPTR                     ProgLock;
    IMPORT   struct Catalog*          CatalogPtr;
#endif
#ifdef WIN32
    IMPORT   int                      CatalogPtr; // APTR doesn't work
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE UBYTE  AOFBuffer[13 + (255 * 2) + 1];
MODULE STRPTR SymBuffer;
MODULE int    symoffset,
              symsize;

// MODULE FUNCTIONS-------------------------------------------------------

MODULE FLAG checkagainst(int number1, int number2, STRPTR thestring, FLAG both, int which);
MODULE FLAG checkagainst_sym(int number1, int number2, STRPTR thestring, FLAG both, int which);
MODULE STRPTR labelstring1(TEXT whichkind);
MODULE void multifunc(int number, TEXT labelkind, int multimode);
MODULE int showasic(int whichmem, ULONG whichflag);
MODULE void skipws(TEXT* bufptr);
MODULE void skipnonws(TEXT* bufptr);
MODULE void skipline(TEXT* bufptr);
MODULE void write_aof_byte(UBYTE* output, UBYTE value);
                    
// CODE-------------------------------------------------------------------

EXPORT void help_commands(int which)
{   int i, j,
        length;

    switch (which)
    {
    case   0: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_GENERAL, "General"    ));
    acase  2: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_DISK,    "Disk"       ));
    acase  3: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_EDIT,    "Edit"       ));
    acase  4: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_VIEW,    "View"       ));
    acase  5: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_LOG,     "Log"        ));
    acase  6: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_RUN,     "Run"        ));
    acase  7: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_BP,      "Breakpoints"));
    acase  8: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_SYMBOLS, "Symbols"    ));
    acase  9: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_TOOLS,   "Tools"      ));
    acase 11: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_GRAPHICS_MENU,"Graphics"   ));
#ifdef WIN32
    acase  1: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_FILE,    "File"       ));
    acase 10: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_OPTIONS ,"Options"    ));
#endif
#ifdef AMIGA
    acase  1: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_PROJECT, "Project"    ));
    acase 10: zprintf(TEXTPEN_CLIOUTPUT, "%s:\n", LLL(MSG_MENU_SETTINGS,"Settings"   ));
#endif
    }

    for (i = 0; i < MENUITEMS; i++)
    {   if (menuinfo1[i].submenu == which && menuinfo1[i].desc_str[0] != EOS)
        {   if (menuinfo1[i].usage_str[0])
            {   strcpy(gtempstring, menuinfo1[i].usage_str);
            } else
            {   strcpy(gtempstring, menuinfo1[i].command_str1);
                if (menuinfo1[i].command_str2[0] != EOS)
                {   strcat(gtempstring, "|");
                    strcat(gtempstring, menuinfo1[i].command_str2);
                    if (menuinfo1[i].command_str3[0] != EOS)
                    {   strcat(gtempstring, "|");
                        strcat(gtempstring, menuinfo1[i].command_str3);
            }   }   }
            length = (int) strlen(gtempstring);
            if (length < 32)
            {   for (j = length; j < 32; j++)
                {   strcat(gtempstring, " ");
            }   }
            else
            {   strcat(gtempstring, "\n                                "); // 32 spaces
            }                    
            zprintf(TEXTPEN_CLIOUTPUT, "%s", gtempstring);
            zprintf(TEXTPEN_VERBOSE,   "%s\n", menuinfo1[i].desc_str);
    }   }
    for (i = 0; i < MENUOPTS; i++)
    {   if (menuinfo2[i].submenu == which)
        {   strcpy(gtempstring, menuinfo2[i].usage_str);
            length = (int) strlen(gtempstring);
            if (length < 32)
            {   for (j = length; j < 32; j++)
                {   strcat(gtempstring, " ");
            }   }
            else
            {   strcat(gtempstring, "\n                                "); // 32 spaces
            }                    
            zprintf(TEXTPEN_CLIOUTPUT, "%s", gtempstring);
            zprintf(TEXTPEN_VERBOSE,   "%s\n", menuinfo2[i].desc_str);
    }   }
    zprintf(TEXTPEN_CLIOUTPUT, "\n");
}

EXPORT void loadsym(TEXT* bufptr)
{   int   address   = 0,
          i;
    UBYTE labelkind = UNKNOWN;
    TEXT  tempstring[LABELLIMIT + 1];

    // assert(bufptr);

    symoffset = 0;
    while (symoffset < symsize)
    {   skipws(bufptr);
        if (bufptr[symoffset] == ';')
        {   skipline(bufptr);
        } elif
        (   !strnicmp(&bufptr[symoffset], "addrtab"  , 7)
         || !strnicmp(&bufptr[symoffset], "byte"     , 4)
         || !strnicmp(&bufptr[symoffset], "code"     , 4)
         || !strnicmp(&bufptr[symoffset], "string"   , 6)
         || !strnicmp(&bufptr[symoffset], "symbol"   , 6)
         || !strnicmp(&bufptr[symoffset], "vectab"   , 6)
         || !strnicmp(&bufptr[symoffset], "vector"   , 6)
         || !strnicmp(&bufptr[symoffset], "word"     , 4)
        )
        {   skipnonws(bufptr);
            skipws(bufptr);
            if (bufptr[symoffset] == '0')
            {   if (bufptr[symoffset + 1] == 'x')
                {   symoffset += 2;
                    address = readnum_hex(&bufptr[symoffset], 4);
                } else
                {   symoffset++;
                    address = readnum_octal(&bufptr[symoffset], 5);
            }   }
            elif (bufptr[symoffset] >= '1' && bufptr[symoffset] <= '9')
            {   address = readnum_decimal(&bufptr[symoffset], 5);
            }

            if
            (   !strnicmp(&bufptr[symoffset], "code"     , 4) // code
            )
            {   labelkind = CODE;
            } elif
            (   !strnicmp(&bufptr[symoffset], "vector"   , 6) // single pointer to code
             || !strnicmp(&bufptr[symoffset], "vectab"   , 6) // multiple pointers to code
            )
            {   labelkind = POINTER;
            } elif
            (   !strnicmp(&bufptr[symoffset], "addrtab"  , 7) // multiple pointers to data
             || !strnicmp(&bufptr[symoffset], "byte"     , 4) // one or more data bytes
             || !strnicmp(&bufptr[symoffset], "string"   , 6) // one or more data bytes
             || !strnicmp(&bufptr[symoffset], "word"     , 4) // two or more data bytes
            )
            {   labelkind = DATA;
            } elif
            (   !strnicmp(&bufptr[symoffset], "symbol"   , 6) // anything
            )
            {   labelkind = UNKNOWN;
            }

            skipnonws(bufptr);
            skipws(bufptr);
            // parse label
            i = 0;
            while
            (   bufptr[symoffset] != CR
             && bufptr[symoffset] != LF
             && bufptr[symoffset] != ' '
             && bufptr[symoffset] != HT
             && i < LABELLIMIT
            )
            {   tempstring[i] = bufptr[symoffset];
                symoffset++;
                i++;
            }
            tempstring[i] = EOS;
            skipline(bufptr);

            if (address == OUTOFRANGE)
            {   zprintf
                (   TEXTPEN_ERROR,
                    LLL
                    (   MSG_OUTOFRANGE,
                        "Label %s is out of range!\n"
                    ),
                    tempstring
                );
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    LLL
                    (   MSG_INVALIDRANGE,
                        "Valid range is $%X..$%X!\n\n"
                    ),
                    0,
                    0x7FFF
                );
            } else
            {   adduserlabel((STRPTR) tempstring, (UWORD) address, labelkind);
        }   }
        else /* if
        (   !strnicmp(&bufptr[symoffset], "cpu"      , 3)
         || !strnicmp(&bufptr[symoffset], "include"  , 7)
         || !strnicmp(&bufptr[symoffset], "message"  , 7)
         || !strnicmp(&bufptr[symoffset], "numformat", 9)
         || !strnicmp(&bufptr[symoffset], "org"      , 3)
         || !strnicmp(&bufptr[symoffset], "skip"     , 4)
        ) */
        {   skipline(bufptr);
}   }   }

EXPORT void adduserlabel(STRPTR name, UWORD address, TEXT kind)
{   int  i,
         length;
    TEXT errorstring[80 + 1];

    length = (int) strlen(name);
    if (length == 0)
    {   strcpy((char*) errorstring, "symbol has zero-length name");
        goto PRINTERROR;
    }
    if (length > LABELLIMIT)
    {   strcpy((char*) errorstring, "symbol name is too long");
        goto PRINTERROR;
    }

    strcpy((char*) symlabel[userlabels].name, name);
    strupr((char*) symlabel[userlabels].name);
    symlabel[userlabels].address = address;
    symlabel[userlabels].kind    = kind;

    for (i = 0; i < length; i++)
    {   if
        (   (symlabel[userlabels].name[i] >= 'A' && symlabel[userlabels].name[i] <= 'Z'          )
         || (symlabel[userlabels].name[i] >= '0' && symlabel[userlabels].name[i] <= '9' && i >= 1)
         ||  symlabel[userlabels].name[i] == '_'
        )
        {   ;
        } else
        {   sprintf((char*) errorstring, "illegal symbol name \"%s\"", symlabel[userlabels].name);
            goto PRINTERROR;
    }   }

    if (userlabels)
    {   for (i = 0; i < userlabels; i++)
        {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) symlabel[i].name))
            {   if (symlabel[userlabels].address != symlabel[i].address || symlabel[userlabels].kind != symlabel[i].kind)
                {   zprintf
                    (   TEXTPEN_CLIOUTPUT,
                        LLL(MSG_REDEFININGLABEL, "Redefining user-defined label %s (was $%X (%c), now $%X (%c)).\n"),
                        symlabel[userlabels].name,
                        symlabel[i].address,
                        symlabel[i].kind,
                        symlabel[userlabels].address,
                        symlabel[userlabels].kind
                    );
                    symlabel[i].address = symlabel[userlabels].address;
                    symlabel[i].kind    = symlabel[userlabels].kind;
                    // name doesn't need copying as both are the same
                }
                return;
    }   }   }
    // If we they redefine it to be the same as its built-in value, we should ideally remove the entry altogether

    if (userlabels >= SYMLABELS_MAX)
    {   strcpy((char*) errorstring, "too many user-defined symbols");
        goto PRINTERROR;
    }

    for (i = FIRSTCPUEQUIV; i <= LASTCPUEQUIV; i++)
    {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
        {   if (symlabel[userlabels].address == equivalents[i].address)
            {   goto ZIGNORE;
            } else
            {   goto OVERRIDE;
    }   }   }
    if (machines[machine].firstequiv != -1)
    {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
        {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
            {   if (symlabel[userlabels].address == equivalents[i].address)
                {   goto ZIGNORE;
                } else
                {   goto OVERRIDE;
    }   }   }   }
    if (machine == BINBUG)
    {   if (firstdosequiv != -1)
        {   for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
                {   if (symlabel[userlabels].address == equivalents[i].address)
                    {   goto ZIGNORE;
                    } else
                    {   goto OVERRIDE;
        }   }   }   }
        for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
        {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
            {   if (symlabel[userlabels].address == equivalents[i].address)
                {   goto ZIGNORE;
                } else
                {   goto OVERRIDE;
    }   }   }   }
    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
            {   if (symlabel[userlabels].address == equivalents[i].address)
                {   goto ZIGNORE;
                } else
                {   goto OVERRIDE;
    }   }   }   }
    if (machines[machine].pvis)
    {   for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
        {   if (!stricmp((const char*) symlabel[userlabels].name, (const char*) equivalents[i].name))
            {   if (symlabel[userlabels].address == pvibase + equivalents[i].address)
                {   goto ZIGNORE;
                } else
                {   goto OVERRIDE;
    }   }   }   }

    zprintf
    (   TEXTPEN_CLIOUTPUT,
        LLL(MSG_ADDINGLABEL, "Adding user-defined %s label %s as $%X.\n"),
        labelstring2(symlabel[userlabels].kind),
        symlabel[userlabels].name,
        symlabel[userlabels].address
    );
    userlabels++;
    return;

ZIGNORE:
    zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IGNORINGLABEL  , "Ignoring redundant definition of %s as $%X.\n"), symlabel[userlabels].name, symlabel[userlabels].address);
    return;

OVERRIDE:
    zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_OVERRIDINGLABEL, "Overriding built-in label %s as $%X.\n"       ), symlabel[userlabels].name, symlabel[userlabels].address);
    userlabels++;
    return;

PRINTERROR:
    if (assembling)
    {   // assert(pass == 1);
        pass = 2;
        asmerror((STRPTR) errorstring);
        pass = 1;
    } else
    {   zprintf(TEXTPEN_CLIOUTPUT, "Error: %s\n", errorstring);
}   }

MODULE STRPTR labelstring1(TEXT whichkind)
{   // Strings for assemblers
    switch (whichkind)
    {
    case CODE:    return "code  ";
    case DATA:    return "data  ";
    case POINTER: return "vector";
    default:      return "symbol";
}   }

EXPORT void savesym(FILE* symhandle)
{   int i;

    fprintf(symhandle, ";CPU flags:\n");
    for (i = FIRSTCPUEQUIV; i <= LASTCPUEQUIV; i++)
    {   fprintf(        symhandle, "%s          0x%04X  %s\n", labelstring1(equivalents[i].kind),                  equivalents[i].address , equivalents[i].name);
    }

    if (machines[machine].firstequiv != -1 || machines[machine].pvis)
    {   fprintf(symhandle, ";Guest-specific:\n");
        if (machines[machine].firstequiv != -1)
        {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
            {   fprintf(symhandle, "%s          0x%04X  %s\n", labelstring1(equivalents[i].kind),                  equivalents[i].address , equivalents[i].name);
        }   }

        if (machine == BINBUG && firstdosequiv != -1)
        {   for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   fprintf(symhandle, "%s          0x%04X  %s\n", labelstring1(equivalents[i].kind),                  equivalents[i].address , equivalents[i].name);
        }   }

        if (machines[machine].pvis)
        {   for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
            {   fprintf(symhandle, "%s          0x%04X  %s\n", labelstring1(equivalents[i].kind), (int) (pvibase + equivalents[i].address), equivalents[i].name);
    }   }   }

    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   fprintf(symhandle, ";Game-specific:\n");
        for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   fprintf(    symhandle, "%s          0x%04X  %s\n", labelstring1(equivalents[i].kind),                  equivalents[i].address , equivalents[i].name);
    }   }

    if (userlabels)
    {   fprintf(symhandle, ";User-defined:\n");
        for (i = 0; i < userlabels; i++)
        {   if (!assembling || symlabel[i].used)
            {   fprintf(        symhandle, "%s          0x%04X  %s\n",            labelstring1(symlabel[   i].kind),                  symlabel[   i].address , symlabel[   i].name);
            } else
            {   fprintf(        symhandle, "%s          0x%04X  %-17s ;Unused\n", labelstring1(symlabel[   i].kind),                  symlabel[   i].address , symlabel[   i].name);
}   }   }   }

MODULE void skipws(TEXT* bufptr)
{   while (bufptr[symoffset] == ' ' || bufptr[symoffset] == HT)
    {   symoffset++;
}   }
MODULE void skipnonws(TEXT* bufptr)
{   while (bufptr[symoffset] != ' ' && bufptr[symoffset] != HT)
    {   symoffset++;
}   }
MODULE void skipline(TEXT* bufptr)
{   while (bufptr[symoffset] != LF)
    {   symoffset++;
    }
    symoffset++; // get past the LF
}

EXPORT FLAG bp_add(int address, ULONG the1st, UBYTE the2nd, ULONG the3rd)
{   if (address < 0 || address > MAX_ADDR)
    {   zprintf
        (   TEXTPEN_DEBUG,
            LLL
            (   MSG_INVALIDRANGE,
                "Valid range is $%X..$%X!\n\n"
            ),
            0,
            MAX_ADDR
        );
        return FALSE;
    }

    if
    (   (memflags[address] & BREAKPOINT)
     && bp[address].the1st == the1st
     && bp[address].the2nd == the2nd
     && bp[address].the3rd == the3rd
    )
    {   zprintf
        (   TEXTPEN_DEBUG,
            LLL(
                MSG_BPALREADYSET,
                "Breakpoint is already set!\n\n"
        )   );
        return FALSE;
    }

    if (the1st == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional token is out of range!\n\n");
        return FALSE;
    }
    if (the3rd == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional value is out of range!\n\n");
        return FALSE;
    }

    memflags[address]  |= BREAKPOINT;
    bp[address].the1st =  the1st;
    bp[address].the2nd =  the2nd;
    bp[address].the3rd =  (UWORD) the3rd;

    DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE); // makestrings() relies on this!

    if (the2nd == COND_UN)
    {   zprintf
        (   TEXTPEN_DEBUG,
            LLL
            (   MSG_ADDBP,
                "Added code breakpoint at %s.\n\n"
            ),
            friendly
        );
    } else
    {   makestrings(&bp[address]);
        DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE); // must be done *after* makestrings()!
        zprintf
        (   TEXTPEN_DEBUG,
            LLL
            (   MSG_ADDBPCOND,
                "Added code breakpoint at %s when %s %s %s.\n\n"
            ),
            friendly,
            firststring,
            condstring,
            secondstring
        );
    }

    update_memory(TRUE);
    update_monitor(TRUE); // to update button colours

    return TRUE;
}
EXPORT FLAG wp_add(int address, ULONG the1st, UBYTE the2nd, ULONG the3rd, UBYTE mask, FLAG update)
{   if
    (    address >= 0
     && (address <= MAX_ADDR || (address >= TOKEN_R0 && address <= TOKEN_R6))
    )
    {   ;
    } else
    {   if (update)
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_INVALIDRANGEWP,
                    "Valid range is $0000..$7FFF and %s..%s!\n\n"
                ),
                flagname[NAME_R0].shorter[style],
                flagname[NAME_R6].shorter[style]
            );
        }
        return FALSE;
    }

    if (mask != 0xFF)
    {   the1st = address;
        the2nd = COND_MASK;
        the3rd = mask;
    }

    if
    (   (memflags[address] & WATCHPOINT)
     && wp[address].the1st == the1st
     && wp[address].the2nd == the2nd
     && wp[address].the3rd == the3rd
    )
    {   if (update)
        {   zprintf
            (   TEXTPEN_DEBUG,
                LLL(
                    MSG_WPALREADYSET,
                    "Watchpoint is already set!\n\n"
            )   );
        }
        return FALSE;
    }

    if (the1st == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional token is out of range!\n\n");
        return FALSE;
    }
    if (the3rd == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional value is out of range!\n\n");
        return FALSE;
    }

    memflags[address]  |= WATCHPOINT;
    wp[address].the1st =  the1st;
    wp[address].the2nd =  the2nd;
    wp[address].the3rd =  (UWORD) the3rd;

    if (!update)
    {   return TRUE;
    }

    update_memory(TRUE);
    update_monitor(TRUE); // to update button colours

    if (!watchreads && !watchwrites)
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
    }

    switch (the2nd)
    {
    case COND_UN:
        DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE);
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL
            (   MSG_ADDWP,
                "Added data watchpoint at %s.\n\n"
            ),
            friendly
        );
    acase COND_MASK:
        DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE);
        dec_to_bin((UBYTE) the3rd);
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL
            (   MSG_ADDWPBITS,
                "Added data watchpoint at %s (bits %s only).\n\n"
            ),
            friendly,
            v_pse
        );
    adefault:
        makestrings(&wp[address]);
        DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE); // must be done *after* makestrings()!
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL
            (   MSG_ADDWPCOND,
                "Added data watchpoint at %s when %s %s %s.\n\n"
            ),
            friendly,
            firststring,
            condstring,
            secondstring
        );
    }

    return TRUE;
}

EXPORT FLAG ip_add(int address, ULONG the1st, UBYTE the2nd, ULONG the3rd, UBYTE mask, FLAG update)
{   FAST TEXT ipstring[40 + 1];

    if
    (   address <   0
     || address > 257
    )
    {   if (update)
        {   zprintf
            (   TEXTPEN_CLIOUTPUT,
                LLL(
                    MSG_INVALIDRANGE,
                    "Valid range is $%X..$%X!\n\n"
                ),
                0,
                0x101
            );
        }
        return FALSE;
    }

    if (mask != 0xFF)
    {   the1st = address;
        the2nd = COND_MASK;
        the3rd = mask;
    }

    if
    (   ioport[address].ip
     && ioport[address].cond.the1st == the1st
     && ioport[address].cond.the2nd == the2nd
     && ioport[address].cond.the3rd == the3rd
    )
    {   if (update)
        {   zprintf
            (   TEXTPEN_DEBUG,
                LLL(
                    MSG_WPALREADYSET,
                    "Watchpoint is already set!\n\n"
            )   );
        }
        return FALSE;
    }

    if (the1st == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional token is out of range!\n\n");
        return FALSE;
    }
    if (the3rd == OUTOFRANGE)
    {   zprintf(TEXTPEN_DEBUG, "Conditional value is out of range!\n\n");
        return FALSE;
    }

    ioport[address].ip          = TRUE;
    ioport[address].cond.the1st = the1st;
    ioport[address].cond.the2nd = the2nd;
    ioport[address].cond.the3rd = (UWORD) the3rd;

    if (!update)
    {   return TRUE;
    }

    if (!watchreads && !watchwrites)
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_WPWARNING, "Warning: watching of reads and writes is currently turned off! (WR and WW to enable.)\n"));
    }

    switch (address)
    {
    case  PORTC: strcpy( ipstring, LLL(MSG_IOCONTROLPORT,  "I/O control port"       )         );
    acase PORTD: strcpy( ipstring, LLL(MSG_IODATAPORT,     "I/O data port"          )         );
    adefault:    sprintf(ipstring, LLL(MSG_IOEXTENDEDPORT, "I/O extended port $%02X"), address);
    }

    switch (the2nd)
    {
    case COND_UN:
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL(
                MSG_ADDIP,
                "Added I/O port watchpoint on %s.\n\n"
            ),
            ipstring
        );
    acase COND_MASK:
        dec_to_bin((UBYTE) the3rd);
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL(
                MSG_ADDIPBITS,
                "Added I/O port watchpoint on %s (bits %s only).\n\n"
            ),
            ipstring,
            v_pse
        );
    adefault:
        makestrings(&ioport[address].cond);
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            LLL(
                MSG_ADDIPCOND,
                "Added I/O port watchpoint on %s when %s %s %s.\n\n"
            ),
            ipstring,
            firststring,
            condstring,
            secondstring
        );
    }

    return TRUE;
}

EXPORT void makestrings(struct ConditionalStruct* cond)
{   if (cond->the1st >= FIRSTTOKEN)
    {   strcpy(firststring, tokenname[cond->the1st - FIRSTTOKEN][style]);
    } else
    {   DISCARD number_to_friendly(cond->the1st, (STRPTR) firststring, TRUE, 0, 0, TRUE);
    }

    switch (cond->the2nd)
    {
    case  COND_LT: condstring = "<";
    acase COND_LE: condstring = "<=";
    acase COND_EQ: condstring = "==";
    acase COND_NE: condstring = "!=";
    acase COND_GE: condstring = ">=";
    acase COND_GT: condstring = ">";
    }

    DISCARD number_to_friendly(cond->the3rd, (STRPTR) secondstring, TRUE, 0, 0, TRUE);
}

EXPORT int string_to_cond(STRPTR thearg)
{   if   (!strcmp(thearg, "<" ) || !stricmp(thearg, "LT"  )                                                  ) return COND_LT;
    elif (!strcmp(thearg, "<=") || !stricmp(thearg, "LE"  ) || !strcmp( thearg, "=<")                        ) return COND_LE;
    elif (!strcmp(thearg, "==") || !stricmp(thearg, "EQ"  ) || !stricmp(thearg, "IS") || !strcmp(thearg, "=")) return COND_EQ;
    elif (!strcmp(thearg, "!=") || !stricmp(thearg, "NE"  ) || !strcmp( thearg, "<>")                        ) return COND_NE;
    elif (!strcmp(thearg, ">" ) || !stricmp(thearg, "GT"  )                                                  ) return COND_GT;
    elif (!strcmp(thearg, ">=") || !stricmp(thearg, "GE"  ) || !strcmp( thearg, "=>")                        ) return COND_GE;
    else                                                                                      /* assert(0); */ return COND_UN;
}

EXPORT FLAG save_aof(STRPTR filename, int startaddr, int endaddr, int progstart, int preferredsize)
{   FILE* AOFHandle;
    int   blocksize,
          cursor,
          i,
          tempstart,
          tempend;

    // assert(startaddr <= endaddr);

#ifdef VERBOSE
    zprintf(TEXTPEN_CLIOUTPUT, "Saving %s from $%X..$%X as AOF...\n", filename, startaddr, endaddr);
#endif

    if (!(AOFHandle = fopen(filename, "wb")))
    {   zprintf(TEXTPEN_CLIOUTPUT, "Can't open \"%s\" for writing!\n", filename);
        return FALSE;
    } // implied else

    tempstart = startaddr;
    do
    {   blocksize = endaddr - tempstart + 1;
        if (blocksize > preferredsize)
        {   blocksize = preferredsize;
        }
        tempend = tempstart + blocksize - 1;
        if ((tempstart & 0x6000) != (tempend & 0x6000)) // to avoid crossing an 8K page boundary
        {   tempend = (tempstart & 0x6000) | 0x1FFF;
            blocksize = tempend - tempstart + 1;
        }

        AOFBuffer[0] = ':';                                             //  0     colon
        write_aof_byte(&AOFBuffer[1], (UBYTE) (tempstart / 256));       //  1.. 2 start address high byte
        write_aof_byte(&AOFBuffer[3], (UBYTE) (tempstart % 256));       //  3.. 4 start address low  byte
        write_aof_byte(&AOFBuffer[5], (UBYTE)  blocksize);              //  5.. 6 length
        write_aof_byte(&AOFBuffer[7], aof_makebcc(1, 6, AOFBuffer));    //  7.. 8 BCC
        cursor = 9;
        for (i = tempstart; i <= tempend; i++)
        {   write_aof_byte(&AOFBuffer[cursor], memory[i]);              //  9..68
            cursor += 2;
        }
        write_aof_byte(&AOFBuffer[cursor], aof_makebcc(9, cursor - 1, AOFBuffer)); // 69..70
        cursor += 2;
        AOFBuffer[cursor++] = CR;                                       // 71
        AOFBuffer[cursor++] = LF;                                       // 72
        DISCARD fwrite(AOFBuffer, (size_t) cursor, 1, AOFHandle);
#ifdef VERBOSE
        AOFBuffer[cursor] = EOS;                                        // 73
        zprintf(TEXTPEN_CLIOUTPUT, "%s", AOFBuffer);
#endif

        tempstart += blocksize;
    } while (tempstart <= endaddr);

    // final block
    AOFBuffer[0] = ':';                                       // 0
    write_aof_byte(&AOFBuffer[1], (UBYTE) (progstart / 256)); // 1..2
    write_aof_byte(&AOFBuffer[3], (UBYTE) (progstart % 256)); // 3..4
    write_aof_byte(&AOFBuffer[5],          0               ); // 5..6
    AOFBuffer[7] = CR;                                        // 7
    AOFBuffer[8] = LF;                                        // 8
    DISCARD fwrite( AOFBuffer, 9, 1, AOFHandle);              // 0..8
#ifdef VERBOSE
    AOFBuffer[9] = EOS;
    zprintf(TEXTPEN_CLIOUTPUT, "%s\n", AOFBuffer);
#endif

    DISCARD fclose(AOFHandle);
    // AOFHandle = NULL;

#ifdef AMIGA
    writeicon(KIND_AOF, filename);
#endif

    return TRUE;
}

EXPORT FLAG save_iof(STRPTR filename, int startaddr, int endaddr)
{   FILE* AOFHandle;
    int   blocksize,
          cursor,
          i,
          tempstart,
          tempend;

    // assert(startaddr <= endaddr);

#ifdef VERBOSE
    zprintf(TEXTPEN_CLIOUTPUT, "Saving %s from $%X..$%X as Intel HEX...\n", filename, startaddr, endaddr);
#endif

    if (!(AOFHandle = fopen(filename, "wb")))
    {   zprintf(TEXTPEN_CLIOUTPUT, "Can't open \"%s\" for writing!\n", filename);
        return FALSE;
    } // implied else

    tempstart = startaddr;
    do
    {   blocksize = endaddr - tempstart + 1;
        if (blocksize > 16) // 255 is the maximum permitted by the standard
        {   blocksize = 16;
        }
        tempend = tempstart + blocksize - 1;

        AOFBuffer[0] = ':';                                             //  0     colon
        write_aof_byte(&AOFBuffer[1], (UBYTE)  blocksize);              //  1.. 2 length
        write_aof_byte(&AOFBuffer[3], (UBYTE) (tempstart / 256));       //  3.. 4 start address high byte
        write_aof_byte(&AOFBuffer[5], (UBYTE) (tempstart % 256));       //  5.. 6 start address low  byte
        write_aof_byte(&AOFBuffer[7],          0);                      //  7.. 8 record type
        cursor = 9;
        for (i = tempstart; i <= tempend; i++)
        {   write_aof_byte(&AOFBuffer[cursor], memory[i]);              //  9..68 payload
            cursor += 2;
        }
        write_aof_byte(&AOFBuffer[cursor], iof_makebcc(1, cursor - 1, AOFBuffer)); // 69..70
        cursor += 2;
        AOFBuffer[cursor++] = CR;                                       // 71
        AOFBuffer[cursor++] = LF;                                       // 72
        DISCARD fwrite(AOFBuffer, (size_t) cursor, 1, AOFHandle);
#ifdef VERBOSE
        AOFBuffer[cursor] = EOS;                                        // 73
        zprintf(TEXTPEN_CLIOUTPUT, "%s", AOFBuffer);
#endif

        tempstart += blocksize;
    } while (tempstart <= endaddr);

    // final block (":00000001FF")
    AOFBuffer[0]                                                                                            = ':'; //  0     colon
    AOFBuffer[1] = AOFBuffer[ 2] = AOFBuffer[3] = AOFBuffer[4] = AOFBuffer[5] = AOFBuffer[6] = AOFBuffer[7] = '0'; //  1.. 7 length, start address, record type
    AOFBuffer[8]                                                                                            = '1'; //  8     record type
    AOFBuffer[9] = AOFBuffer[10]                                                                            = 'F'; //  9..10 checksum
    AOFBuffer[11]                                                                                           = CR ; // 11     CR
    AOFBuffer[12]                                                                                           = LF ; // 12     LF
    DISCARD fwrite(AOFBuffer, 13, 1, AOFHandle);
#ifdef VERBOSE
    AOFBuffer[13] = EOS;                                                                                           // 13
    zprintf(TEXTPEN_CLIOUTPUT, "%s\n", AOFBuffer);
#endif

    DISCARD fclose(AOFHandle);
    // AOFHandle = NULL;

    return TRUE;
}

MODULE void write_aof_byte(UBYTE* output, UBYTE value)
{   if (value / 16 >= 10)
    {   *(output    ) = (UBYTE) ('A' + (value / 16) - 10);
    } else
    {   *(output    ) = (UBYTE) ('0' + (value / 16)     );
    }
    if (value % 16 >= 10)
    {   *(output + 1) = (UBYTE) ('A' + (value % 16) - 10);
    } else
    {   *(output + 1) = (UBYTE) ('0' + (value % 16)     );
}   }

EXPORT void handletab(void)
{   int    i,
           length,
           matches   = 0,
           wordstart = 0;
    STRPTR matchptr  = NULL; // initialized to avoid a spurious SAS/C warning

    length = (int) strlen((const char*) userinput);
    for (i = length - 1; i >= 0; i--)
    {   if (userinput[i] == ' ')
        {   wordstart = i + 1;
    }   }

    if (userlabels)
    {   for (i = 0; i < userlabels; i++)
        {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) symlabel[i].name, length - wordstart))
            {   matches++;
                matchptr = (STRPTR) &symlabel[i].name[length - wordstart];
    }   }   }
    for (i = FIRSTCPUEQUIV; i <= LASTCPUEQUIV; i++)
    {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
        {   matches++;
            matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
    }   }
    if (machines[machine].pvis)
    {   for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
        {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
            {   matches++;
                matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
    }   }   }
    if (machines[machine].firstequiv != -1)
    {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
        {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
            {   matches++;
                matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
    }   }   }
    if (machine == BINBUG)
    {   if (firstdosequiv != -1)
        {   for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
                {   matches++;
                    matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
        }   }   }
        for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
        {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
            {   matches++;
                matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
    }   }   }
    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   if (!strnicmp((const char*) &userinput[wordstart], (const char*) equivalents[i].name, length - wordstart))
            {   matches++;
                matchptr = (STRPTR) &equivalents[i].name[length - wordstart];
    }   }   }

    if (matches == 1)
    {   strcat((char*) userinput, matchptr);
}   }

EXPORT void clearruntos(void)
{   runtoframe     =
    runtointerrupt =
    runtoloopend   = FALSE;
    rastn          = INVALIDRASTER;
}

EXPORT void showfound(int startpoint, int endpoint)
{   int  i;
    TEXT t = EOS; // initialized to avoid compiler warning

    DISCARD number_to_friendly(startpoint, (STRPTR) friendly, TRUE, 0, 15, TRUE);
    zprintf(TEXTPEN_CLIOUTPUT, "%s: \"", friendly);
    for (i = startpoint; i <= endpoint; i++)
    {   switch (machine)
        {
        case ARCADIA:
            t = arcadia_chars[memory[i] & 0x3F];
        acase ELEKTOR:
            t = elektor_chars1[memory[i]];
        acase PIPBUG:
        case BINBUG:
        case TWIN:
        case SELBST:
        case PHUNSY:
            t = memory[i];
        acase MALZAK:
            t = memory[i] & 0x7F;
        acase CD2650:
            t = cd2650_chars[memory[i] & 0x7F];
        acase INSTRUCTOR:
            t = instructor_chars1[memory[i]];
        acase ZACCARIA:
            switch (memmap)
            {
            case MEMMAP_ASTROWARS:
                t = astrowars_chars[memory[i]];
            acase MEMMAP_GALAXIA:
                t = galaxia_chars[memory[i] & 0x7F];
            acase MEMMAP_LASERBATTLE:
            case MEMMAP_LAZARIAN:
                t = lb_chars[memory[i]];
        }   }
        // assert(t != EOS);
        zprintf(TEXTPEN_CLIOUTPUT, "%c", t);
    }
    zprintf(TEXTPEN_CLIOUTPUT, "\"\n");
}

EXPORT void view_imagery(int address1, int address2, FILE* filehandle)
{   FAST int  i, j;
    FAST TEXT bits[8 + 1],
              outputstring[37 + 1];

    // assert(address1 <= address2);

    bits[8] = EOS;

    for (i = address1; i <= address2; i++)
    {   for (j = 0; j < 8; j++)
        {   if (memory[i] & (0x80 >> j))
            {   bits[j] = '#';
            } else
            {   bits[j] = '.';
        }   }

        sprintf
        (   (char*) outputstring,
            "        DB      $%02X ;%s $%04X\n",
          // 01234567890123456  789015901234 5
            memory[i],           // 26
            bits,                // 37
            i                    // 48
        );
        zprintf
        (   TEXTPEN_CLIOUTPUT,
            outputstring
        );
        if (filehandle)
        {   DISCARD fwrite(outputstring, 36, 1, filehandle);
    }   }

    zprintf(TEXTPEN_CLIOUTPUT, "\n");
    // We could add an END directive to the end of the file.
}

EXPORT void view_coverage(int reporttype)
{   int   i, j, k,
          localregionstart;
    FLAG  ok;
    ULONG flags,
          stackdepth;

    /* Possible enhancements:
    keep a count of how many times they were each accessed.
    does coverage work properly with mirroring, especially for the "A"
     flag?
    read/writes by the UVI/PVI don't set any coverage bits; perhaps they
     should?
    make some distinction between relative/absolute/zero page accesses
     (rather pointless). */

    if (machine == PONG || machine == TYPERIGHT)
    {   return;
    }

/* reporttypes are:
   0 = all
   1 = accessed bytes
   2 = I/O port accesses
   3 = branches and subroutine calls
   4 = loops
   5 = UVI/PVI accesses */

    if (reporttype <= 1)
    {   zprintf(TEXTPEN_CLIOUTPUT, "Accessed bytes:\n");
        i = 0;
        do
        {   localregionstart = i;
            flags = (coverage[i] & COVERAGE_BITS);
            do
            {   i++;
            } while
            (   (coverage[i] & COVERAGE_BITS) == flags
             && i < 32 * KILOBYTE
            );
            if (flags != 0) // to show all areas (including uncovered), change this line to "if (1)"
            {   if (localregionstart != i - 1)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s: $%04X..$%04X\n", coveragename[flags], (unsigned int) localregionstart, (unsigned int) (i - 1));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s: $%04X\n"       , coveragename[flags], (unsigned int) localregionstart);
        }   }   }
        while (i < 32 * KILOBYTE);
        zprintf(TEXTPEN_CLIOUTPUT, "\n");
    }

    if (reporttype == 0 || reporttype == 2)
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_IOPORTACCESSES, "I/O port accesses:\n"));
        ok = FALSE;

        flags = (coverage_io[PORTC] & COVERAGE_BITS);
        if (flags != 0) // to show all areas (including uncovered), change this line to "if (1)"
        {   ok = TRUE;
            zprintf(TEXTPEN_CLIOUTPUT,         "%s: Control\n"       , coveragename[flags]);
        }

        flags = (coverage_io[PORTD] & COVERAGE_BITS);
        if (flags != 0) // to show all areas (including uncovered), change this line to "if (1)"
        {   ok = TRUE;
            zprintf(TEXTPEN_CLIOUTPUT,         "%s: Data\n"          , coveragename[flags]);
        }

        i = 0;
        do
        {   localregionstart = i;
            flags = (coverage_io[i] & COVERAGE_BITS);
            do
            {   i++;
            } while
            (   ((coverage_io[i] & COVERAGE_BITS) == (UBYTE) flags)
             && i < 256
            );
            if (flags != 0) // to show all areas (including uncovered), change this line to "if (1)"
            {   ok = TRUE;
                if (localregionstart != i - 1)
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s:  $%03X.. $%03X\n", coveragename[flags], (unsigned int) localregionstart, (unsigned int) (i - 1));
                } else
                {   zprintf(TEXTPEN_CLIOUTPUT, "%s:  $%03X\n"        , coveragename[flags], (unsigned int) localregionstart);
        }   }   }
        while (i < 256);

        if (!ok)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_NONE, "None"));
        }
        zprintf(TEXTPEN_CLIOUTPUT, "\n");
    }

    if (reporttype == 0 || reporttype == 3)
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_BRANCHESANDSUBS, "Branches and subroutine calls:\n"));
        j = FALSE;
        for (i = 0; i <= 0x7FFF; i++)
        {   if (coverage[i] & ROUTINE_BITS)
            {   j = TRUE;
                stackdepth = (coverage[i] & COVERAGE_DEPTH) >> COVERAGE_BITSHIFT;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%c%c%c%c: ",
                    (coverage[i] & COVERAGE_JUMPS   ) ? 'C' : '-', // mainline code section
                    (coverage[i] & COVERAGE_CALLS   ) ? 'S' : '-', // mainline subroutine
                    (coverage[i] & COVERAGE_JUMPSINT) ? 'c' : '-', // interrupt code section
                    (coverage[i] & COVERAGE_CALLSINT) ? 's' : '-'  // interrupt subroutine
                );
                if (stackdepth)
                {   for (k = 0; k < (int) stackdepth; k++)
                    {   zprintf(TEXTPEN_CLIOUTPUT, " ");
                }   }
                DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                zprintf(TEXTPEN_CLIOUTPUT, "%s\n", friendly);
        }   }
        if (!j)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_NONE, "None"));
        }
        zprintf(TEXTPEN_CLIOUTPUT, "\n");
    }

    if (reporttype == 0 || reporttype == 4)
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_LOOPS, "Loops:\n"));
        j = FALSE;
        for (i = 0; i <= 0x7FFF; i++)
        {   if (coverage[i] & LOOP_BITS)
            {   j = TRUE;
                zprintf
                (   TEXTPEN_CLIOUTPUT,
                    "%c%c: ",
                    (coverage[i] & COVERAGE_LOOPSTART) ? 'S' : '-',
                    (coverage[i] & COVERAGE_LOOPEND  ) ? 'E' : '-'
                );
                DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
                zprintf(TEXTPEN_CLIOUTPUT, "%s\n", friendly);
        }   }
        if (!j)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s.\n", LLL(MSG_NONE, "None"));
        }
        zprintf(TEXTPEN_CLIOUTPUT, "\n");
    }

    if (reporttype == 0 || reporttype == 5)
    {   if (machine == ARCADIA)
        {   zprintf(TEXTPEN_CLIOUTPUT, "UVI accesses:\n");
            j = 0;
            j += showasic(A_SPRITE0Y       , ASIC_UVI_SPRITE0Y     );
            j += showasic(A_SPRITE0X       , ASIC_UVI_SPRITE0X     );
            j += showasic(A_SPRITE1Y       , ASIC_UVI_SPRITE1Y     );
            j += showasic(A_SPRITE1X       , ASIC_UVI_SPRITE1X     );
            j += showasic(A_SPRITE2Y       , ASIC_UVI_SPRITE2Y     );
            j += showasic(A_SPRITE2X       , ASIC_UVI_SPRITE2X     );
            j += showasic(A_SPRITE3Y       , ASIC_UVI_SPRITE3Y     );
            j += showasic(A_SPRITE3X       , ASIC_UVI_SPRITE3X     );
            j += showasic(A_VSCROLL        , ASIC_UVI_VSCROLL      );
            j += showasic(A_PITCH          , ASIC_UVI_PITCH        );
            j += showasic(A_VOLUME         , ASIC_UVI_VOLUME       );
            j += showasic(A_CHARLINE       , ASIC_UVI_CHARLINE     );
            j += showasic(A_P1LEFTKEYS     , ASIC_UVI_P1LEFTKEYS   );
            j += showasic(A_P1MIDDLEKEYS   , ASIC_UVI_P1MIDDLEKEYS );
            j += showasic(A_P1RIGHTKEYS    , ASIC_UVI_P1RIGHTKEYS  );
            j += showasic(A_P1PALLADIUM    , ASIC_UVI_P1PALLADIUM  );
            j += showasic(A_P2LEFTKEYS     , ASIC_UVI_P2LEFTKEYS   );
            j += showasic(A_P2MIDDLEKEYS   , ASIC_UVI_P2MIDDLEKEYS );
            j += showasic(A_P2RIGHTKEYS    , ASIC_UVI_P2RIGHTKEYS  );
            j += showasic(A_P2PALLADIUM    , ASIC_UVI_P2PALLADIUM  );
            j += showasic(A_CONSOLE        , ASIC_UVI_CONSOLE      );
            j += showasic(A_GFXMODE        , ASIC_UVI_GFXMODE      );
            j += showasic(A_BGCOLOUR       , ASIC_UVI_BGCOLOUR     );
            j += showasic(A_SPRITES23CTRL  , ASIC_UVI_SPRITES23CTRL);
            j += showasic(A_SPRITES01CTRL  , ASIC_UVI_SPRITES01CTRL);
            j += showasic(A_BGCOLLIDE      , ASIC_UVI_BGCOLLIDE    );
            j += showasic(A_SPRITECOLLIDE  , ASIC_UVI_SPRITECOLLIDE);
            j += showasic(A_P2PADDLE       , ASIC_UVI_P2PADDLE     );
            j += showasic(A_P1PADDLE       , ASIC_UVI_P1PADDLE     );
            if (!j)
            {   zprintf(TEXTPEN_CLIOUTPUT, "None\n");
            }
            zprintf(TEXTPEN_CLIOUTPUT, "\n");
        } elif (machines[machine].pvis)
        {   zprintf(TEXTPEN_CLIOUTPUT, "PVI accesses:\n");
            j = 0;
            if (machine == INTERTON || machine == ELEKTOR)
            {   j += showasic(      IE_NOISE         , ASIC_IE_NOISE         );
                j += showasic(      IE_P1MIDDLEKEYS  , ASIC_IE_P1KEYS        );
                j += showasic(      IE_CONSOLE       , ASIC_IE_CONSOLE       );
                j += showasic(      IE_P2MIDDLEKEYS  , ASIC_IE_P2KEYS        );
            }
            j += showasic(pvibase + PVI_SPRITE0AX    , ASIC_PVI_SPRITE0AX    );
            j += showasic(pvibase + PVI_SPRITE0BX    , ASIC_PVI_SPRITE0BX    );
            j += showasic(pvibase + PVI_SPRITE0AY    , ASIC_PVI_SPRITE0AY    );
            j += showasic(pvibase + PVI_SPRITE0BY    , ASIC_PVI_SPRITE0BY    );
            j += showasic(pvibase + PVI_SPRITE1AX    , ASIC_PVI_SPRITE1AX    );
            j += showasic(pvibase + PVI_SPRITE1BX    , ASIC_PVI_SPRITE1BX    );
            j += showasic(pvibase + PVI_SPRITE1AY    , ASIC_PVI_SPRITE1AY    );
            j += showasic(pvibase + PVI_SPRITE1BY    , ASIC_PVI_SPRITE1BY    );
            j += showasic(pvibase + PVI_SPRITE2AX    , ASIC_PVI_SPRITE2AX    );
            j += showasic(pvibase + PVI_SPRITE2BX    , ASIC_PVI_SPRITE2BX    );
            j += showasic(pvibase + PVI_SPRITE2AY    , ASIC_PVI_SPRITE2AY    );
            j += showasic(pvibase + PVI_SPRITE2BY    , ASIC_PVI_SPRITE2BY    );
            j += showasic(pvibase + PVI_SPRITE3AX    , ASIC_PVI_SPRITE3AX    );
            j += showasic(pvibase + PVI_SPRITE3BX    , ASIC_PVI_SPRITE3BX    );
            j += showasic(pvibase + PVI_SPRITE3AY    , ASIC_PVI_SPRITE3AY    );
            j += showasic(pvibase + PVI_SPRITE3BY    , ASIC_PVI_SPRITE3BY    );
            j += showasic(pvibase + PVI_SIZES        , ASIC_PVI_SIZES        );
            j += showasic(pvibase + PVI_SPR01COLOURS , ASIC_PVI_SPR01COLOURS );
            j += showasic(pvibase + PVI_SPR23COLOURS , ASIC_PVI_SPR23COLOURS );
            j += showasic(pvibase + PVI_SCORECTRL    , ASIC_PVI_SCORECTRL    );
            j += showasic(pvibase + PVI_BGCOLOUR     , ASIC_PVI_BGCOLOUR     );
            j += showasic(pvibase + PVI_PITCH        , ASIC_PVI_PITCH        );
            j += showasic(pvibase + PVI_SCORELT      , ASIC_PVI_SCORELT      );
            j += showasic(pvibase + PVI_SCORERT      , ASIC_PVI_SCORERT      );
            j += showasic(pvibase + PVI_BGCOLLIDE    , ASIC_PVI_BGCOLLIDE    );
            j += showasic(pvibase + PVI_SPRITECOLLIDE, ASIC_PVI_SPRITECOLLIDE);
            j += showasic(pvibase + PVI_P1PADDLE     , ASIC_PVI_P1PADDLE     );
            j += showasic(pvibase + PVI_P2PADDLE     , ASIC_PVI_P2PADDLE     );
            if (!j)
            {   zprintf(TEXTPEN_CLIOUTPUT, "None\n");
            }
            zprintf(TEXTPEN_CLIOUTPUT, "\n");
        } elif (reporttype == 5)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
}   }   }

MODULE int showasic(int whichmem, ULONG whichflag)
{   FLAG ok = FALSE;
    int  i,
         reads, writes;

    for (i = 0; i < 32768; i++)
    {   if ((asicreads[i] & whichflag) || (asicwrites[i] & whichflag))
        {   ok = TRUE;
            break; // for speed
    }   }
    if (!ok)
    {   return 0;
    }

    DISCARD number_to_friendly(whichmem, (STRPTR) friendly, TRUE, 0, 15, TRUE);
    zprintf(TEXTPEN_CLIOUTPUT, "%21s: ", friendly); // none of the ASIC labels are longer than this

    reads = 0;
    for (i = 0; i < 32768; i++)
    {   if (asicreads[i] & whichflag)
        {   if (reads == 0)
            {   zprintf(TEXTPEN_CLIOUTPUT, "Read    by ");
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, ", ");
            }
            DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
            zprintf(TEXTPEN_CLIOUTPUT, "%s", friendly);
            reads++;
    }   }
    if (reads)
    {   if (memflags[whichmem] & NOREAD)
        {   zprintf(TEXTPEN_CLIOUTPUT, "!\n");
        } else
        {   zprintf(TEXTPEN_CLIOUTPUT, ".\n");
    }   }

    writes = 0;
    for (i = 0; i < 32768; i++)
    {   if (asicwrites[i] & whichflag)
        {   if (writes == 0)
            {   if (reads)
                {   zprintf(TEXTPEN_CLIOUTPUT, "                       ");
                }
                zprintf(TEXTPEN_CLIOUTPUT, "Written by ");
            } else
            {   zprintf(TEXTPEN_CLIOUTPUT, ", ");
            }
            DISCARD number_to_friendly(i, (STRPTR) friendly, TRUE, 0, 15, TRUE);
            zprintf(TEXTPEN_CLIOUTPUT, "%s", friendly);
            writes++;
    }   }
    if (writes)
    {   if (memflags[whichmem] & NOWRITE)
        {   zprintf(TEXTPEN_CLIOUTPUT, "!\n");
        } else
        {   zprintf(TEXTPEN_CLIOUTPUT, ".\n");
    }   }

    return 1;
}

EXPORT FLAG wp_clear(int address)
{   if (address < 0 || address > MAX_ADDR)
    {   zprintf
        (   TEXTPEN_DEBUG,
            LLL(
                MSG_INVALIDRANGE,
                "Valid range is $%X..$%X!\n\n"
            ),
            0,
            MAX_ADDR
        );
        return FALSE;
    }

    DISCARD number_to_friendly(address, (STRPTR) friendly, TRUE, 0, 15, TRUE);
    if (memflags[address] & WATCHPOINT)
    {   memflags[address] &= ~(WATCHPOINT);
        zprintf
        (   TEXTPEN_DEBUG,
            LLL
            (   MSG_ENGINE_CLEAREDWP,
                "Cleared data watchpoint at %s.\n\n"
            ),
            friendly
        );
        update_memory(TRUE);
        update_monitor(TRUE); // to update button colours
        return TRUE;
    } // implied else

    zprintf
    (   TEXTPEN_CLIOUTPUT,
        LLL
        (   MSG_ENGINE_WPNOTFOUND,
            "Watchpoint not found at %s!\n\n"
        ),
        friendly
    );
    return FALSE;
}

EXPORT UBYTE aof_makebcc(int start, int end, UBYTE* BufferPtr)
{   UBYTE ourbcc = 0;
    int   i;

    for (i = start; i <= end; i += 2)
    {   ourbcc ^= ( (getdigit(BufferPtr[i    ]) * 16)
                  +  getdigit(BufferPtr[i + 1])
                  );
        if (ourbcc >= 128)
        {   ourbcc = ((ourbcc & 127) * 2) + 1;
        } else ourbcc <<= 1;
    }
    return ourbcc;
}

EXPORT UBYTE iof_makebcc(int start, int end, UBYTE* BufferPtr)
{   UBYTE ourbcc = 0;
    int   i;

    for (i = start; i <= end; i += 2)
    {   ourbcc += ( (getdigit(BufferPtr[i    ]) * 16)
                  +  getdigit(BufferPtr[i + 1])
                  ); // overflow is OK
    }
    ourbcc ^= 0xFF;
    ourbcc++;
    return ourbcc;
}

EXPORT void cd_configs(void)
{
#ifdef AMIGA
    BPTR ConfigsLock,
         OldLock;

    ConfigsLock = Lock((const char*) "PROGDIR:Configs", ACCESS_READ);
    OldLock = CurrentDir(ConfigsLock);
    if (OldLock != ProgLock)
    {   UnLock(OldLock);
    }
#endif
#ifdef WIN32
    DISCARD SetCurrentDirectory("Configs"); // should check return code of this in all these cd_foo() functions
#endif
}

EXPORT void cd_projects(void)
{
#ifdef AMIGA
    BPTR ProjectsLock,
         OldLock;

    ProjectsLock = Lock((const char*) paths[PATHS_PROJECTS].path, ACCESS_READ);
    OldLock = CurrentDir(ProjectsLock);
    if (OldLock != ProgLock)
    {   UnLock(OldLock);
    }
#endif
#ifdef WIN32
    DISCARD SetCurrentDirectory(paths[PATHS_PROJECTS].path);
#endif
}

EXPORT void cd_screenshots(void)
{
#ifdef AMIGA
    BPTR ScreenshotsLock,
         OldLock;

    ScreenshotsLock = Lock((const char*) paths[PATHS_SCREENSHOTS].path, ACCESS_READ);
    OldLock = CurrentDir(ScreenshotsLock);
    if (OldLock != ProgLock)
    {   UnLock(OldLock);
    }
#endif
#ifdef WIN32
    DISCARD SetCurrentDirectory(paths[PATHS_SCREENSHOTS].path);
#endif
}

EXPORT void cd_progdir(void)
{
#ifdef WIN32
    DISCARD SetCurrentDirectory(ProgDir);
#endif
#ifdef AMIGA
    BPTR OldLock;

    OldLock = CurrentDir(ProgLock);
    if (OldLock != ProgLock)
    {   UnLock(OldLock);
    }
#endif
}

EXPORT FLAG check_range(int address1, int address2)
{   if
    (   (address1 >= 0 && address1 <= 0x7FFF) // don't just check against OUTOFRANGE because...
     && (address2 >= 0 && address2 <= 0x7FFF) // ...we want to handle cases such as $8001 too
     &&  address1 <= address2                 // perhaps we might want a different error message for this case
    )
    {   return TRUE;
    } // implied else

    zprintf
    (   TEXTPEN_CLIOUTPUT,
        LLL(
            MSG_INVALIDRANGE,
            "Valid range is $%X..$%X!\n\n"
           ),
        0,
        MAX_ADDR
    );
    return FALSE;
}

EXPORT ULONG scale_time(ULONG inputclocks)
{   switch (timeunit)
    {
    case  TIMEUNIT_CYCLES: return inputclocks / 3;
    acase TIMEUNIT_CLOCKS: return inputclocks;
    acase TIMEUNIT_PIXELS: return inputclocks * ppc;
    adefault:              return 0; // should never happen
}   }

EXPORT void changetimeunitnames(void)
{   switch (timeunit)
    {
    case  TIMEUNIT_CYCLES: timeunitstr1 = LLL(MSG_CPUCYCLE,   "CPU Cycle:"); timeunitstr2 = LLL(MSG_CPUCYCLES,    "CPU cycles"   );
    acase TIMEUNIT_CLOCKS: timeunitstr1 = LLL(MSG_CLOCK_LONG, "Clock:"    ); timeunitstr2 = LLL(MSG_CLOCKPERIODS, "clock periods");
    acase TIMEUNIT_PIXELS: timeunitstr1 = LLL(MSG_PIXEL,      "Pixel:"    ); timeunitstr2 = LLL(MSG_PIXELS,       "pixels"       );
}   }

EXPORT UBYTE readnum_ebcdic(TEXT code)
{   lastparse = BASE_EBCDIC;

    switch (code)
    {
    case ' ': return 0x40;
    case '.': return 0x4B;
    case '<': return 0x4C;
    case '(': return 0x4D;
    case '+': return 0x4E;
    case '|': return 0x4F;
    case '&': return 0x50;
    case '!': return 0x5A;
    case '$': return 0x5B;
    case '*': return 0x5C;
    case ')': return 0x5D;
    case ';': return 0x5E;
    case '~': return 0x5F;
    case '-': return 0x60;
    case '/': return 0x61;
    case ',': return 0x6B;
    case '%': return 0x6C;
    case '_': return 0x6D;
    case '>': return 0x6E;
    case '?': return 0x6F;
    case ':': return 0x7A;
    case '#': return 0x7B;
    case '@': return 0x7C;
    case QUOTE: return 0x7D;
    case '=': return 0x7E;
    case '"': return 0x7F;
    default:
        if (code >= '0' && code <= '9')
        {   return (UBYTE) (code - '0' + 0xF0); // $F0..$F9
        }
        code = toupper(code);
        if (code >= 'A' && code <= 'I')
        {   return (UBYTE) (code - 'A' + 0xC1); // $C1..$C9
        }
        if (code >= 'J' && code <= 'R')
        {   return (UBYTE) (code - 'J' + 0xD1); // $D1..$D9
        }
        if (code >= 'S' && code <= 'Z')
        {   return (UBYTE) (code - 'S' + 0xE2); // $E2..$E9
        }
        return 0; // unsupported character
}   }

EXPORT FLAG conditional(struct ConditionalStruct* cond, UBYTE data, FLAG writing, int pointkind)
{   UWORD value;

    if (pointkind == 0) // BP/WP
    {   switch (cond->the1st)
        {
        case  TOKEN_PSU:  value = psu;
        acase TOKEN_PSL:  value = psl;
        acase TOKEN_SP:   value = (psu & 7);
        acase TOKEN_CC:   value = (psl & 0xC0) >> 6;
        acase TOKEN_IAR:  value = iar;
        acase TOKEN_RAS0: value = ras[0];
        acase TOKEN_RAS1: value = ras[1];
        acase TOKEN_RAS2: value = ras[2];
        acase TOKEN_RAS3: value = ras[3];
        acase TOKEN_RAS4: value = ras[4];
        acase TOKEN_RAS5: value = ras[5];
        acase TOKEN_RAS6: value = ras[6];
        acase TOKEN_RAS7: value = ras[7];
        acase TOKEN_R0:   value = r[0];
        acase TOKEN_R1:   value = r[1];
        acase TOKEN_R2:   value = r[2];
        acase TOKEN_R3:   value = r[3];
        acase TOKEN_R4:   value = r[4];
        acase TOKEN_R5:   value = r[5];
        acase TOKEN_R6:   value = r[6];
        adefault:         value = memory[cond->the1st];
    }   }
    else
    {   // assert(pointkind == 1); // IP
        value = ioport[cond->the1st].contents;
    }

    switch (cond->the2nd)
    {
    case COND_UN: return TRUE;
    case COND_LT: return (FLAG) (value <  cond->the3rd);
    case COND_LE: return (FLAG) (value <= cond->the3rd);
    case COND_EQ: return (FLAG) (value == cond->the3rd);
    case COND_NE: return (FLAG) (value != cond->the3rd);
    case COND_GE: return (FLAG) (value >= cond->the3rd);
    case COND_GT: return (FLAG) (value >  cond->the3rd);
    case COND_MASK:
        // assert(kind == WATCHPOINT);
        if (writing)
        {   if ((value & cond->the3rd) != (data & cond->the3rd))
            {   return TRUE;
            } else
            {   return FALSE;
        }   }
        else
        {   return TRUE;
        }
    default:
        // assert(0);
        return FALSE;
}   }

EXPORT int readbase(STRPTR input, FLAG maskable)
{   TRANSIENT SLONG number;
    TRANSIENT int   i,
                    length;
    FAST      TEXT  thenewstring[80 + 1];

    length = (int) strlen(input);
    if (length == 0) return OUTOFRANGE;

    strcpy((char*) thenewstring, input);
    strupr((char*) thenewstring);

    if (maskable)
    {   watchmask = 0xFF;
    }
    for (i = 0; i < length; i++)
    {   if (thenewstring[i] == ':')
        {   thenewstring[i] = EOS;
            if (i + 1 < length)
            {   stch_l((const char*) &thenewstring[i + 1], (SLONG*) &number);
                if (number < 0 || number > 255)
                {   zprintf(TEXTPEN_CLIOUTPUT, "Mask is out of range!\n");
                } elif (!maskable)
                {   zprintf(TEXTPEN_CLIOUTPUT, "Ignoring :%02X mask specifier.\n", number);
                } else
                {   watchmask = (UBYTE) number;
                }
            }
            length = i;
            break;
    }   }

    i = parse_opcode(thenewstring, length);
    if (i != OUTOFRANGE)
    {   return i;
    }
    i = parse_literal(thenewstring, length);
    if (i < 0)
    {   i += 256;
    }
    return i;
}

EXPORT int parse_expression(STRPTR thestring, int max, FLAG maskable)
{   int  i,
         length;
    LONG number;

    if (machine == PONG || machine == TYPERIGHT)
    {   thestring[0] = EOS;
        return OUTOFRANGE;
    }
    length = (int) strlen(thestring);
    if (length < 1 || length > 80)
    {   thestring[0] = EOS;
        return OUTOFRANGE;
    }

    if (maskable)
    {   watchmask = 0xFF;
    }
    for (i = 0; i < length; i++)
    {   if (thestring[i] == ':')
        {   thestring[i] = EOS;
            if (i + 1 < length)
            {   stch_l((const char*) &thestring[i + 1], (SLONG*) &number);
                if (number < 0 || number > 255)
                {   zprintf(TEXTPEN_CLIOUTPUT, "Mask is out of range!\n");
                } elif (!maskable)
                {   zprintf(TEXTPEN_CLIOUTPUT, "Ignoring :%02X mask specifier.\n", number);
                } else
                {   watchmask = (UBYTE) number;
            }   }
            // length = i;
            break;
    }   }

    // registers, etc.
    for (i = FIRSTTOKEN; i <= LASTTOKEN; i++)
    {   if (!stricmp(tokenname[i - FIRSTTOKEN][style], (const char*) thestring))
        {   if (i > max)
            {   return OUTOFRANGE;
            } else
            {   return i;
    }   }   }

    i = parsenumber(thestring);
    return ((i > max) ? OUTOFRANGE: i);
}

MODULE void multifunc(int number, TEXT labelkind, int multimode)
{   if (multimode == 1)
    {   switch (labelkind)
        {
        case  'C': zprintf(friendlycolour, "%s (code)"    , friendly);
        acase 'D': zprintf(friendlycolour, "%s (data)"    , friendly);
        acase 'P': zprintf(friendlycolour, "%s (pointer)" , friendly);
        acase 'U': zprintf(friendlycolour, "%s (unknown)" , friendly);
        acase 'R': zprintf(friendlycolour, "%s (register)", friendly);
        }
        zprintf(friendlycolour, "\n");
    } else
    {   // assert(multimode == 2);
        if (strlen(friendly) > 30)
        {   if (tabpos % 2 == 1)
            {   zprintf(friendlycolour, "\n");
                tabpos++;
            }
            zprintf(friendlycolour, "%69s %c $%04X\n", friendly, labelkind, number);
            tabpos += 2;
        } else
        {   if (tabpos % 2 == 1)
            {   zprintf(friendlycolour, " %30s %c $%04X\n", friendly, labelkind, number);
            } else
            {   zprintf(friendlycolour, "%30s %c $%04X", friendly, labelkind, number);
            }
            tabpos++;
}   }   }

EXPORT TEXT number_to_friendly(int number, STRPTR thestring, FLAG both, int multimode, int bits, FLAG forcedollar)
{   int i;

/*  number:    input number
    thestring: pointer to output string buffer
    both:      do we want friendly and hex names (TRUE) (eg. "BGCOLOUR
               ($19FD)") or just friendly names (eg. "BGCOLOUR")? */

    if (!allowable(FALSE))
    {   return EOS;
    }

    if (number >= FIRSTTOKEN && number <= LASTTOKEN)
    {   strcpy(thestring, tokenname[number - FIRSTTOKEN][style]);
        foundequiv = OUTOFRANGE;
        friendlycolour = TEXTPEN_YELLOW; // means register
        if (multimode)
        {   multifunc(number, 'R', multimode);
        } else
        {   return 'R';
    }   }

    if (userlabels)
    {   for (i = 0; i < userlabels; i++)
        {   if (checkagainst_sym(number, (int) symlabel[i].address, thestring, both, i))
            {   foundequiv = ONE_MILLION + i;
                friendlycolour = TEXTPEN_RED; // means user label
                if (multimode)
                {   multifunc(number, symlabel[i].kind, multimode);
                } else
                {   return symlabel[i].kind;
    }   }   }   }

    if (bits == 0 || bits == 8)
    {   for (i = FIRSTCPUEQUIV; i <= LASTCPUEQUIV; i++)
        {   if (checkagainst(number, (int) equivalents[i].address, thestring, both, i))
            {   foundequiv = i;
                friendlycolour = TEXTPEN_PURPLE; // means CPU
                if (multimode)
                {   multifunc(number, equivalents[i].kind, multimode);
                } else
                {   return equivalents[i].kind;
    }   }   }   }

    if (bits == 0 || bits == 15)
    {   if (machines[machine].pvis)
        {   for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
            {   if (checkagainst(number, (int) (pvibase + equivalents[i].address), thestring, both, i))
                {   foundequiv = i;
                    friendlycolour = TEXTPEN_BLUE; // means machine
                    if (multimode)
                    {   multifunc(number, equivalents[i].kind, multimode);
                    } else
                    {   return equivalents[i].kind;
        }   }   }   }
        if (machines[machine].firstequiv != -1)
        {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
            {   if (checkagainst(number, (int) equivalents[i].address, thestring, both, i))
                {   foundequiv = i;
                    friendlycolour = TEXTPEN_BLUE; // means machine
                    if (multimode)
                    {   multifunc(number, equivalents[i].kind, multimode);
                    } else
                    {   return equivalents[i].kind;
        }   }   }   }
        if (machine == BINBUG)
        {   if (firstdosequiv != -1)
            {   for (i = firstdosequiv; i <= lastdosequiv; i++)
                {   if (checkagainst(number, (int) equivalents[i].address, thestring, both, i))
                    {   foundequiv = i;
                        friendlycolour = TEXTPEN_BLUE; // means machine
                        if (multimode)
                        {   multifunc(number, equivalents[i].kind, multimode);
                        } else
                        {   return equivalents[i].kind;
            }   }   }   }
            for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
            {   if (checkagainst(number, (int) equivalents[i].address, thestring, both, i))
                {   foundequiv = i;
                    friendlycolour = TEXTPEN_BLUE; // means machine
                    if (multimode)
                    {   multifunc(number, equivalents[i].kind, multimode);
                    } else
                    {   return equivalents[i].kind;
        }   }   }   }
        if (whichgame != -1 && known[whichgame].firstequiv != -1)
        {   for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
            {   if (checkagainst(number, (int) equivalents[i].address, thestring, both, i))
                {   foundequiv = i;
                    friendlycolour = TEXTPEN_GREEN; // means game
                    if (multimode)
                    {   multifunc(number, equivalents[i].kind, multimode);
                    } else
                    {   return equivalents[i].kind;
    }   }   }   }   }

    if (bits == 0 || bits == 8)
    {   if (ISQWERTY && number <= 31)
        {   strcpy(friendly, asciiname_short[number]);
            foundequiv = -1;
            friendlycolour = TEXTPEN_ORANGE; // means guestchar
            if (multimode)
            {   multifunc(number, 'D', multimode);
            } else
            {   return 'D';
    }   }   }

    if (forcedollar)
    {   sprintf(thestring, "$%X", (unsigned int) number);
    } else
    {   sprintf(thestring, "%s%X", hexchars[style], (unsigned int) number);
    }
    foundequiv = -1;
    return EOS;
}

MODULE FLAG checkagainst(int number1, int number2, STRPTR thestring, FLAG both, int which)
{   if (number1 == number2)
    {   strcpy(thestring, (const char*) equivalents[which].name);
        if (both)
        {   sprintf(ENDOF(thestring), " ($%X)", (unsigned int) number1);
        }
        return TRUE;
    } // implied else
    return FALSE;
}

MODULE FLAG checkagainst_sym(int number1, int number2, STRPTR thestring, FLAG both, int which)
{   if (number1 == number2)
    {   strcpy(thestring, (const char*) symlabel[which].name);
        if (both)
        {   sprintf(ENDOF(thestring), " ($%X)", (unsigned int) number1);
        }
        return TRUE;
    } // implied else
    return FALSE;
}

EXPORT void check_labels(void)
{   int    i, j,
           thevalue;
    STRPTR thestring;
#ifdef CHECKLITERALS
    int    thelength;
    FLAG   ok;
#endif

    if
    (   machine == PONG
     || machine == TYPERIGHT
    )
    {   return;
    }

    // ASCII names
    if (ISQWERTY) // ISASCII is what we really mean in this case
    {   for (i = 0; i <= 258; i++)
        {   thestring = asciiname_short[i];
            thevalue = i;
            for (j = FIRSTTOKEN; j <= LASTTOKEN; j++)
            {   if (!stricmp(thestring, tokenname[j - FIRSTTOKEN][style]))
                {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches built-in token %s!\n", thestring, thevalue, thestring);
            }   }
            if (userlabels)
            {   for (j = 0; j < userlabels; j++)
                {   if (!stricmp(thestring, symlabel[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches user-defined label %s ($%X)!\n", thestring, thevalue, thestring, symlabel[j].address);
            }   }   }
            if (machines[machine].pvis)
            {   for (j = FIRSTPVIEQUIV; j < FIRSTPVIEQUIV + (33 * machines[machine].pvis); j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches PVI label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address + pvibase);
            }   }   }
            if (machines[machine].firstequiv != -1)
            {   for (j = machines[machine].firstequiv; j <= machines[machine].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches machine label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (machine == BINBUG)
            {   if (firstdosequiv != -1)
                {   for (j = firstdosequiv; j <= lastdosequiv; j++)
                    {   if (!stricmp(thestring, equivalents[j].name))
                        {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches DOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }   }
                for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches ACOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (whichgame != -1 && known[whichgame].firstequiv != -1)
            {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
#ifdef CHECKLITERALS
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "ASCII name %s ($%X) is a hex literal!\n", thestring);
            }   }
#endif
    }   }

    // built-in tokens (registers, etc.)
    for (i = FIRSTTOKEN; i <= LASTTOKEN; i++)
    {   thestring = tokenname[i - FIRSTTOKEN][style];
        if (userlabels)
        {   for (j = 0; j < userlabels; j++)
            {   if (!stricmp(thestring, symlabel[i].name))
                {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches user-defined label!\n", thestring);
        }   }   }
        if (machines[machine].pvis)
        {   for (j = FIRSTPVIEQUIV; j < FIRSTPVIEQUIV + (33 * machines[machine].pvis); j++)
            {   if (!stricmp(thestring, equivalents[j].name))
                {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches PVI label!\n", thestring);
        }   }   }
        if (machines[machine].firstequiv != -1)
        {   for (j = machines[machine].firstequiv; j <= machines[machine].lastequiv; j++)
            {   if (!stricmp(thestring, equivalents[j].name))
                {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches machine label!\n", thestring);
        }   }   }
        if (machine == BINBUG)
        {   if (firstdosequiv != -1)
            {   for (j = firstdosequiv; j <= lastdosequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches DOS label!\n", thestring);
            }   }   }
            for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
            {   if (!stricmp(thestring, equivalents[j].name))
                {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches ACOS label!\n", thestring);
        }   }   }
        if (whichgame != -1 && known[whichgame].firstequiv != -1)
        {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
            {   if (!stricmp(thestring, equivalents[j].name))
                {   zprintf(TEXTPEN_ERROR, "Built-in token %s matches game label!\n", thestring);
        }   }   }
#ifdef CHECKLITERALS
        thelength = strlen(thestring);
        if (thelength >= 1 && thelength <= 4)
        {   ok = FALSE;
            for (j = 0; j < thelength; j++)
            {   if
                (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                 || (thestring[j] >= '0' && thestring[j] <= '9')
                )
                {   ;
                } else
                {   ok = TRUE;
                    break;
            }   }
            if (!ok)
            {   zprintf(TEXTPEN_ERROR, "Built-in token %s is a hex literal!\n", thestring);
        }   }
#endif
    }

    if (userlabels)
    {   for (i = 0; i < userlabels; i++)
        {   thestring = symlabel[i].name;
            thevalue = symlabel[i].address;
            if (machines[machine].pvis)
            {   for (j = FIRSTPVIEQUIV; j < FIRSTPVIEQUIV + (33 * machines[machine].pvis); j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "User-defined label %s ($%X) matches PVI label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address + pvibase);
                    }   }   }
            if (machines[machine].firstequiv != -1)
            {   for (j = machines[machine].firstequiv; j <= machines[machine].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "User-defined label %s ($%X) matches machine label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (machine == BINBUG)
            {   if (firstdosequiv != -1)
                {   for (j = firstdosequiv; j <= lastdosequiv; j++)
                    {   if (!stricmp(thestring, equivalents[j].name))
                        {   zprintf(TEXTPEN_ERROR, "User-defined label %s ($%X) matches DOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }   }
                for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "User-defined label %s ($%X) matches ACOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (whichgame != -1 && known[whichgame].firstequiv != -1)
            {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "User-defined label %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
#ifdef CHECKLITERALS
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "User-defined label %s is a hex literal!\n", thestring);
            }   }
#endif
    }   }

    if (machines[machine].pvis)
    {   for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
        {   thestring = equivalents[i].name;
            thevalue = equivalents[i].address + pvibase;
            if (machines[machine].firstequiv != -1)
            {   for (j = machines[machine].firstequiv; j <= machines[machine].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "PVI label %s ($%X) matches machine label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (machine == BINBUG)
            {   if (firstdosequiv != -1)
                {   for (j = firstdosequiv; j <= lastdosequiv; j++)
                    {   if (!stricmp(thestring, equivalents[j].name))
                        {   zprintf(TEXTPEN_ERROR, "PVI label %s ($%X) matches DOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }   }
                for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "PVI label %s ($%X) matches ACOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (whichgame != -1 && known[whichgame].firstequiv != -1)
            {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "PVI label %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
#ifdef CHECKLITERALS
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "PVI label %s is a hex literal!\n", thestring);
            }   }
#endif
    }   }

    if (machines[machine].firstequiv != -1)
    {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
        {   thestring = equivalents[i].name;
            thevalue = equivalents[i].address;
            if (machine == BINBUG)
            {   if (firstdosequiv != -1)
                {   for (j = firstdosequiv; j <= lastdosequiv; j++)
                    {   if (!stricmp(thestring, equivalents[j].name))
                        {   zprintf(TEXTPEN_ERROR, "Machine label %s ($%X) matches DOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }   }
                for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "Machine label %s ($%X) matches ACOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
            if (whichgame != -1 && known[whichgame].firstequiv != -1)
            {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "Machine label %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
#ifdef CHECKLITERALS
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "Machine label %s is a hex literal!\n", thestring);
            }   }
#endif
    }   }

    if (machine == BINBUG)
    {   if (firstdosequiv != -1)
        {   for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   thestring = equivalents[i].name;
                thevalue = equivalents[i].address;
                for (j = FIRSTACOSEQUIV; j <= LASTACOSEQUIV; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "DOS label %s ($%X) matches ACOS label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }
                if (whichgame != -1 && known[whichgame].firstequiv != -1)
                {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                    {   if (!stricmp(thestring, equivalents[j].name))
                        {   zprintf(TEXTPEN_ERROR, "DOS label %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
                }   }   }
#ifdef CHECKLITERALS
                thelength = strlen(thestring);
                if (thelength >= 1 && thelength <= 4)
                {   ok = FALSE;
                    for (j = 0; j < thelength; j++)
                    {   if
                        (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                         || (thestring[j] >= '0' && thestring[j] <= '9')
                        )
                        {   ;
                        } else
                        {   ok = TRUE;
                            break;
                    }   }
                    if (!ok)
                    {   zprintf(TEXTPEN_ERROR, "DOS label %s is a hex literal!\n", thestring);
                }   }
#endif
        }   }

        for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
        {   thestring = equivalents[i].name;
            thevalue = equivalents[i].address;
            if (whichgame != -1 && known[whichgame].firstequiv != -1)
            {   for (j = FIRSTGAMEEQUIV + known[whichgame].firstequiv; j <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; j++)
                {   if (!stricmp(thestring, equivalents[j].name))
                    {   zprintf(TEXTPEN_ERROR, "ACOS label %s ($%X) matches game label %s ($%X)!\n", thestring, thevalue, thestring, equivalents[j].address);
            }   }   }
#ifdef CHECKLITERALS
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "ACOS label %s is a hex literal!\n", thestring);
            }   }
#endif
    }   }

#ifdef CHECKLITERALS
    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   thestring = equivalents[i].name;
            thelength = strlen(thestring);
            if (thelength >= 1 && thelength <= 4)
            {   ok = FALSE;
                for (j = 0; j < thelength; j++)
                {   if
                    (   (thestring[j] >= 'A' && thestring[j] <= 'F') // all labels are uppercase
                     || (thestring[j] >= '0' && thestring[j] <= '9')
                    )
                    {   ;
                    } else
                    {   ok = TRUE;
                        break;
                }   }
                if (!ok)
                {   zprintf(TEXTPEN_ERROR, "Game label %s is a hex literal!\n", thestring);
    }   }   }   }
#endif
}

EXPORT void logport(int port, UBYTE data, FLAG write)
{   PERSIST TEXT  asciival[3 + 1],
                  portstr[80 + 1];
    FAST    UBYTE oldval;

    if (write)
    {   coverage_io[port] |= COVERAGE_WRITE;
        if
        (   ioport[port].ip == FALSE
         || watchwrites == WATCH_NONE
         || (watchwrites == WATCH_SOME && ioport[port].contents == data)
         || !conditional(&ioport[port].cond, data, write, 1)
        )
        {   ioport[port].contents = data;
            return;
        } else
        {   oldval = ioport[port].contents;
            ioport[port].contents = data;
    }   }
    else
    {   coverage_io[port] |= COVERAGE_READ;
        if
        (   ioport[port].ip == FALSE
         || !watchreads
         || !conditional(&ioport[port].cond, data, write, 1)
        )
        {   return;
    }   }

    switch (port)
    {
    case PORTC:
        strcpy
        (   (char*) portstr,
            LLL(
                MSG_IOCONTROLPORT,
                "I/O control port"
        )   );
    acase PORTD:
        strcpy
        (   (char*) portstr,
            LLL(
                MSG_IODATAPORT,
                "I/O data port"
        )   );
    adefault:
        sprintf
        (   (char*) portstr,
            LLL(
                MSG_IOEXTENDEDPORT,
                "extended I/O port $%02X"
            ),
            (unsigned int) port
        );
    }
    DISCARD number_to_friendly(iar, (STRPTR) friendly, TRUE, 0, 15, TRUE);

    if (machine == INSTRUCTOR)
    {   asciival[0] =
        asciival[2] = QUOTE;
        asciival[1] = led_chars[data & 0x7F];
        asciival[3] = EOS;
    } else
    {   strcpy((char*) asciival, (const char*) asciiname_short[data]);
    }

    if (write)
    {   zprintf
        (   TEXTPEN_LOG,
            LLL
            (   MSG_HANDLEDWRITE,
                "Handled write of $%02X (%s) to %s at address %s. Previous value was $%02X.\n"
            ),
            data,
            asciival,
            portstr,
            friendly,
            oldval
        );
        set_pause(TYPE_BP);
    } else
    {   zprintf
        (   TEXTPEN_LOG,
            LLL
            (   MSG_HANDLEDREAD,
                "Handled read of $%02X (%s) from %s at address %s.\n"
            ),
            data,
            asciival,
            portstr,
            friendly
        );
        set_pause(TYPE_BP);
    }

    if (verbosity && machine == TWIN)
    {   twin_logport(port, data, write);
    }

    zprintf(TEXTPEN_LOG, "\n");
}

EXPORT void breakrastline(void)
{   if (cpuy == rastn)
    {
#ifdef WIN32
        if (subwin[SUBWINDOW_OUTPUT].hwnd)
#endif
            zprintf
            (   TEXTPEN_DEBUG,
                LLL(MSG_XVI_REACHEDRASTLINEN, "Reached raster line %ld.\n\n"),
                (long int) cpuy
            );
        set_pause(TYPE_RUNTO);
}   }

EXPORT TEXT guestchar(UBYTE input)
{   FAST TEXT thechar;

    switch (machine)
    {
    case ARCADIA:
        thechar = arcadia_chars[input & 0x3F];
    acase ELEKTOR:
        thechar = elektor_chars1[input];
    acase PIPBUG:
    case BINBUG:
    case PHUNSY:
    case SELBST:
    case TWIN:
        if
        (    input <=  31
         || (input >= 0x80 && input <= 0x9F)
#ifdef WIN32
         ||  input >= 128
#endif
        )
        {   if (machine == TWIN && input >= 128 + 'A' && input <= 128 + 'Z')
            {   thechar = input & 0x7F; // for easier viewing of strings where the high bit is set
            } else
            {   thechar = (TEXT) '·';
        }   }
        else
        {   thechar = input;
        }
    acase INSTRUCTOR:
        thechar = instructor_chars1[input];
    acase CD2650:
        thechar = cd2650_chars[input & 0x7F];
    acase ZACCARIA:
        switch (memmap)
        {
        case MEMMAP_ASTROWARS:
            thechar = astrowars_chars[input];
        acase MEMMAP_GALAXIA:
            thechar = galaxia_chars[input & 0x7F];
        acase MEMMAP_LASERBATTLE:
        case MEMMAP_LAZARIAN:
            thechar = lb_chars[input];
        }
    acase MALZAK:
        if ((input & 0x7F) <= 31)
        {   thechar = (TEXT) ' ';
        } else
        {   thechar = (TEXT) (input & 0x7F);
        }
    adefault: // eg. INTERTON, PONG, MIKIT
        thechar = (TEXT) '·';
    }

#ifdef WIN32
    if (thechar == (TEXT) '·')
    {   thechar = '.';
    }
#endif

    return thechar;
}

EXPORT FLAG allowable(FLAG loud)
{   if (machine != PONG && machine != TYPERIGHT)
    {   return TRUE;
    } // implied else

    if (loud)
    {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
    }
    return FALSE;
}

EXPORT void dumprow(int i)
{   PERSIST int  x;
    PERSIST TEXT rowchars[16 + 1];

    if (machine == INTERTON)
    {   rowchars[0] = EOS;
    } else
    {   for (x = 0; x < 16; x++)
        {   rowchars[x] = guestchar(memory[mirror_r[i + x]]);
        }
        rowchars[16] = EOS;
    }
    zprintf
    (   TEXTPEN_VIEW,
        "$%04X: %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X %02X %02X %02X %02X %02X %02X %s\n",
        i,
        memory[mirror_r[i     ]],
        memory[mirror_r[i +  1]],
        memory[mirror_r[i +  2]],
        memory[mirror_r[i +  3]],
        memory[mirror_r[i +  4]],
        memory[mirror_r[i +  5]],
        memory[mirror_r[i +  6]],
        memory[mirror_r[i +  7]],
        memory[mirror_r[i +  8]],
        memory[mirror_r[i +  9]],
        memory[mirror_r[i + 10]],
        memory[mirror_r[i + 11]],
        memory[mirror_r[i + 12]],
        memory[mirror_r[i + 13]],
        memory[mirror_r[i + 14]],
        memory[mirror_r[i + 15]],
        rowchars
    );
}

EXPORT void addhistory(void)
{   int i, j;

    if (userinput[0] != EOS)
    {   for (i = HISTORYLINES - 1; i >= 1; i--)
        {   strcpy((char*) olduserinput[i], (const char*) olduserinput[i - 1]);
        }
        strcpy((char*) olduserinput[0], (const char*) userinput);

        // now remove all duplicates
        for (i = 1; i < HISTORYLINES; i++)
        {   if (olduserinput[i][0] == EOS)
            {   break; // done
            }
            while (!strcmp((const char*) olduserinput[0], (const char*) olduserinput[i]))
            {   if (i < HISTORYLINES - 1)
                {   for (j = i; j < HISTORYLINES - 1; j++)
                    {   strcpy((char*) olduserinput[j], (const char*) olduserinput[j + 1]);
                }   }
                olduserinput[HISTORYLINES - 1][0] = EOS;
}   }   }   }

EXPORT void view_ram(void)
{   int  i, j, k,
         limit;
    TEXT asciiversion[16 + 1];

    if (machine == PONG || machine == TYPERIGHT)
    {   return;
    }

    zprintf(TEXTPEN_VIEW, LLL(MSG_MOTHERBOARDRAM, "Motherboard RAM:\n"));

    switch (machine)
    {
    case ARCADIA:
        // Only non-display RAM is shown by this.

        if (memmap == MEMMAP_H)
        {   for (i = 0x1000; i <= 0x10FF; i += 16) dumprow(i);
            for (i = 0x1200; i <= 0x12FF; i += 16) dumprow(i);
            zprintf(TEXTPEN_VIEW, "\n");
        }

        dumprow(0x18D0);
        dumprow(0x18E0);
        zprintf
        (   TEXTPEN_VIEW,
            "$18F8:                          %02X %02X %02X %02X\n",
            memory[0x18F8],
            memory[0x18F9],
            memory[0x18FA],
            memory[0x18FB]
        );

        dumprow(0x1AD0);
        dumprow(0x1AE0);
        dumprow(0x1AF0);
    acase INTERTON:
    case ELEKTOR:
        if (machine == ELEKTOR)
        {   // monitor RAM
            for (i = 0x800; i <= 0x8BF; i += 16)
            {   dumprow(i);
            }
            zprintf(TEXTPEN_VIEW, "\n");

            if (memmap == MEMMAP_E)
            {   limit = 0x0FFF;
            } else
            {   // assert(memmap == MEMMAP_F);
                limit = 0x15FF;
            }

            // user RAM
            for (i = 0x8C0; i <= limit; i += 16)
            {   dumprow(i);
            }
            zprintf(TEXTPEN_VIEW, "\n");

            if (memmap == MEMMAP_F)
            {   // user RAM
                // 8 bytes in this range can be actually obscured RAM, so
                // shouldn't really be shown (if old monitor ROM is in
                // use).
                for (i = 0x1800; i <= 0x1BFF; i += 16)
                {   dumprow(i);
                }
                zprintf(TEXTPEN_VIEW, "\n");
        }   }
        view_ram_pvi();

        if (memmap == MEMMAP_C || memmap == MEMMAP_D)
        {   zprintf(TEXTPEN_VIEW, LLL(MSG_CARTRIDGERAM, "Cartridge RAM:\n"));
            if (memmap == MEMMAP_C)
            {   limit = 0x1000; // 1K ($1000..$13FF)
            } else
            {   // assert(memmap == MEMMAP_D);
                limit = 0x1800; // 1K ($1800..$1BFF)
            }
            for (i = limit; i <= limit + 1023; i += 16)
            {   dumprow(i);
        }   }
    acase PIPBUG:
        switch (memmap)
        {
        case  MEMMAP_PIPBUG1: for (i = 0x400; i <= 0x7FFF; i += 16) dumprow(i); // 31K
        acase MEMMAP_PIPBUG2: for (i = 0x800; i <=  0x87F; i += 16) dumprow(i); // 128 bytes
                              for (i = 0xC00; i <=  0xFFF; i += 16) dumprow(i); // 1K
        }
    acase BINBUG:
        for (i =  0x400; i <= 0x1FFF; i += 16) dumprow(i);
    acase INSTRUCTOR:
        for (i =    0x0; i <=  0x1FF; i += 16) dumprow(i);
        for (i = 0x1780; i <= 0x17FF; i += 16) dumprow(i);
    acase CD2650:
        for (i =  0x400; i <= 0x17FF; i += 16) dumprow(i);
        for (i = 0x2000; i <= 0x7FFF; i += 16) dumprow(i);
    acase MALZAK:
        for (i = 0x1000; i <= 0x13FF; i += 16) dumprow(i);
        view_ram_pvi();
        pvibase = 0x1500;
        view_ram_pvi();
        pvibase = 0x1400;
        for (i = 0x1600; i <= 0x1FFF; i += 16) dumprow(i);
        if (memmap == MEMMAP_MALZAK2)
        {   zprintf(TEXTPEN_VIEW, "Potentiometer ($14CC): $%02X\n\n", memory[0x14CC]);
        }
    acase ZACCARIA:
        if (memmap == MEMMAP_ASTROWARS)
        {   for (i = 0x1400; i <= 0x14FF; i += 16) dumprow(i);
            view_ram_pvi();
        } else
        {   // assert(memmap == MEMMAP_GALAXIA || memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN);
            for (i = 0x1400; i <= 0x14FF; i += 16) dumprow(i);
            view_ram_pvi();
            pvibase = 0x1600;
            view_ram_pvi();
            pvibase = 0x1700;
            view_ram_pvi();
            pvibase = 0x1500;
            if (memmap == MEMMAP_GALAXIA)
            {   for (i = 0x1C00; i <= 0x1FFF; i += 16) dumprow(i);
            } else
            {   // assert(memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN);
                for (i = 0x1C00; i <= 0x73FF; i += 16) dumprow(i);
        }   }
    acase PHUNSY:
        // Only non-display RAM is shown by this.

        for (i =  0x800; i <=  0xFFF; i += 16) dumprow(i);

        asciiversion[16] = EOS;
        for (i = 0; i <= 15; i++)
        {   zprintf(TEXTPEN_VIEW, "\nBank U%X ($1800..$1FFF) (currently using U%X):\n", i, (banked & 0xF0) >> 4);
            for (j = 0; j < 0x800; j += 16)
            {   for (k = 0; k < 16; k++)
                {   if (u_bank[i][j + k] <= 31) asciiversion[k] = '.'; else asciiversion[k] = u_bank[i][j + k];
                }
                zprintf
                (   TEXTPEN_VIEW,
                    "$%04X: %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X %02X %02X %02X %02X %02X %02X %s\n",
                    0x1800 + j,
                    u_bank[i][j     ],
                    u_bank[i][j +  1],
                    u_bank[i][j +  2],
                    u_bank[i][j +  3],
                    u_bank[i][j +  4],
                    u_bank[i][j +  5],
                    u_bank[i][j +  6],
                    u_bank[i][j +  7],
                    u_bank[i][j +  8],
                    u_bank[i][j +  9],
                    u_bank[i][j + 10],
                    u_bank[i][j + 11],
                    u_bank[i][j + 12],
                    u_bank[i][j + 13],
                    u_bank[i][j + 14],
                    u_bank[i][j + 15],
                    asciiversion
                );
        }   }

        for (i = 0x2000; i <= 0x3FFF; i += 16) dumprow(i);

        for (i = 0; i <= 15; i++)
        {   zprintf(TEXTPEN_VIEW, "\nBank Q%X ($4000..$7FFF) (currently using Q%X):\n", i, banked & 0x0F);
            for (j = 0; j < 0x4000; j += 16)
            {   for (k = 0; k < 16; k++)
                {   if (q_bank[i][j + k] <= 31) asciiversion[k] = '.'; else asciiversion[k] = q_bank[i][j + k];
                }
                zprintf
                (   TEXTPEN_VIEW,
                    "$%04X: %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X %02X %02X %02X %02X %02X %02X %s\n",
                    0x4000 + j,
                    q_bank[i][j     ],
                    q_bank[i][j +  1],
                    q_bank[i][j +  2],
                    q_bank[i][j +  3],
                    q_bank[i][j +  4],
                    q_bank[i][j +  5],
                    q_bank[i][j +  6],
                    q_bank[i][j +  7],
                    q_bank[i][j +  8],
                    q_bank[i][j +  9],
                    q_bank[i][j + 10],
                    q_bank[i][j + 11],
                    q_bank[i][j + 12],
                    q_bank[i][j + 13],
                    q_bank[i][j + 14],
                    q_bank[i][j + 15],
                    asciiversion
                );
        }   }
    acase SELBST:
        for (i = 0x800; i <= 0x1FFF; i += 16) dumprow(i);
    }

    zprintf(TEXTPEN_VIEW, "\n");
}

EXPORT void view_xvi(void)
{   TRANSIENT       int    whichpvi;
    FAST            FLAG   flagging;
    PERSIST   const STRPTR spritesizes[4] = { "single", "double", "quadruple", "octuple" };

    if (machines[machine].pvis == 0 && machine != ARCADIA) // eg. PIPBUG, BINBUG, INSTRUCTOR, CD2650, PHUNSY
    {   return;
    }

    switch (machine)
    {
    case ARCADIA:
        flagging = (flagline && (psu & PSU_F)) ? 1 : 0;
        zprintf
        (   TEXTPEN_VIEW,
            "CONSOLE:        %02X PITCH:          %02X VOLUME:         %02X\n",
            memory[A_CONSOLE],
            memory[A_PITCH],
            memory[A_VOLUME]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "GFXMODE:        %02X BGCOLOUR:       %02X VSCROLL:        %02X CHARLINE:       %02X\n",
            memory[A_GFXMODE],
            memory[A_BGCOLOUR],
            memory[A_VSCROLL],
            memory[A_CHARLINE]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "BGCOLLIDE:      %02X SPRITECOLLIDE:  %02X SPRITES01CTRL:  %02X SPRITES23CTRL:  %02X\n",
            memory[A_BGCOLLIDE    ],
            memory[A_SPRITECOLLIDE],
            memory[A_SPRITES01CTRL],
            memory[A_SPRITES23CTRL]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "SPRITE0X,Y:  %02X,%02X SPRITE1X,Y:  %02X,%02X SPRITE2X,Y:  %02X,%02X SPRITE3X,Y:  %02X,%02X\n",
            memory[A_SPRITE0X],
            memory[A_SPRITE0Y],
            memory[A_SPRITE1X],
            memory[A_SPRITE1Y],
            memory[A_SPRITE2X],
            memory[A_SPRITE2Y],
            memory[A_SPRITE3X],
            memory[A_SPRITE3Y]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "P1PADDLE:       %02X P1LEFTKEYS:     %02X P1MIDDLEKEYS:   %02X P1RIGHTKEYS:    %02X\n",
            memory[A_P1PADDLE],
            memory[A_P1LEFTKEYS],
            memory[A_P1MIDDLEKEYS],
            memory[A_P1RIGHTKEYS]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "P2PADDLE:       %02X P2LEFTKEYS:     %02X P2MIDDLEKEYS:   %02X P2RIGHTKEYS:    %02X\n",
            memory[A_P2PADDLE],
            memory[A_P2LEFTKEYS],
            memory[A_P2MIDDLEKEYS],
            memory[A_P2RIGHTKEYS]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "P1PALLADIUM:    %02X P2PALLADIUM:    %02X\n",
            memory[A_P1PALLADIUM],
            memory[A_P2PALLADIUM]
        );

        if (verbosity)
        {   zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_BOARDMODE, "Board mode:"),
                (memory[A_PITCH     ] & 0x80) ? LLL(MSG_ENGINE_YES2, "yes")
                                              : LLL(MSG_ENGINE_NO2,  "no")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_BLOCKMODE, "Block mode:"),
                (memory[A_GFXMODE   ] & 0x80) ? LLL(MSG_ENGINE_YES2, "yes")
                                              : LLL(MSG_ENGINE_NO2,  "no")
            );

            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %4.3f %s (note %s)\n",
                LLL(MSG_PITCH, "Pitch:"),
                (float) (dividend / ((memory[A_PITCH] & 0x7F) + 1)),
                LLL(MSG_HERTZ, "Hz"),
                (region == REGION_NTSC) ? (notes[idealfreq_ntsc[memory[A_PITCH] & 0x7F].whichnote].name) : (notes[idealfreq_pal[memory[A_PITCH] & 0x7F].whichnote].name)
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %d %s\n",
                LLL(MSG_HORIZSCROLLING, "Horizontal scrolling:"),
                (memory[A_VOLUME] & 0xE0) >> 5,
                LLL(MSG_PIXELS, "pixels")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_TONE, "Tone:"),
                (memory[A_VOLUME] & 0x08) ? LLL(MSG_ENGINE_ON, "on")
                                          : LLL(MSG_ENGINE_OFF, "off")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_NOISE, "Noise:"),
                (memory[A_VOLUME] & 0x10) ? LLL(MSG_ENGINE_ON, "on")
                                          : LLL(MSG_ENGINE_OFF, "off")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %d %s 7\n",
                LLL(MSG_VOLUME, "Volume:"),
                memory[A_VOLUME] & 0x07,
                LLL(MSG_OF, "of")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %d\n",
                LLL(MSG_CHARROWS, "Character rows:"),
                (memory[A_GFXMODE] & 0x40) ? 26 : 13
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_VERTRES, "Vertical resolution:"),
                (memory[A_BGCOLOUR] & 0x80) ? LLL(MSG_ENGINE_HIGH, "high")
                                            : LLL(MSG_ENGINE_LOW,  "low")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s\n",
                LLL(MSG_PADDLEINT, "Paddle interpolation:"),
                (memory[A_BGCOLOUR] & 0x40) ? LLL(MSG_XAXIS, "X-axis")
                                            : LLL(MSG_YAXIS, "Y-axis")
            );
            zprintf
            (   TEXTPEN_VIEW,
                "%s\n %-26s %s, %s, %s, %s\n",
                LLL(MSG_COLOURS, "Colours:"),
                LLL(MSG_FOREGROUND, "Foreground:"),
                colourname[flagging][  (memory[A_BGCOLOUR] & 0x38) >> 3          ],
                colourname[flagging][(((memory[A_BGCOLOUR] & 0x38) >> 3) + 2) % 8],
                colourname[flagging][(((memory[A_BGCOLOUR] & 0x38) >> 3) + 4) % 8],
                colourname[flagging][(((memory[A_BGCOLOUR] & 0x38) >> 3) + 6) % 8]
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s\n",
                LLL(MSG_BOARDMODE, "Board mode:"),
                colourname[from_a[flagging][(memory[A_GFXMODE] & 0x38) >> 3]]
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s\n",
                LLL(MSG_INNERBG, "Inner background:"),
                colourname[from_a[flagging][memory[A_BGCOLOUR  ] & 0x07]]
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s\n",
                LLL(MSG_OUTERBG, "Outer background:"),
                colourname[from_a[flagging][memory[A_GFXMODE] & 0x07]]
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-25s: %s, %s, %s, %s\n",
                LLL(MSG_SPRITES_MENU, "Sprites"),
                colourname[from_a[flagging][(memory[A_SPRITES01CTRL] & 0x38) >> 3]],
                colourname[from_a[flagging][(memory[A_SPRITES01CTRL] & 0x07)     ]],
                colourname[from_a[flagging][(memory[A_SPRITES23CTRL] & 0x38) >> 3]],
                colourname[from_a[flagging][(memory[A_SPRITES23CTRL] & 0x07)     ]]
            );

            zprintf
            (   TEXTPEN_VIEW,
                "%-27s %s, %s, %s, %s\n",
                "Sprite heights:",
                (memory[A_SPRITES01CTRL] & 0x80) ? "double" : "normal",
                (memory[A_SPRITES01CTRL] & 0x40) ? "double" : "normal",
                (memory[A_SPRITES23CTRL] & 0x80) ? "double" : "normal",
                (memory[A_SPRITES23CTRL] & 0x40) ? "double" : "normal"
            );

            zprintf
            (   TEXTPEN_VIEW,
                "%s\n %-26s %s, %s, %s, %s\n",
                LLL(MSG_COLLISIONS, "Collisions:"),
                LLL(MSG_SPRVSBG, "Sprites vs. background:"),
                (memory[A_BGCOLLIDE] & 0x01) ? LLL(MSG_ENGINE_NO2,  "no")
                                             : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_BGCOLLIDE] & 0x02) ? LLL(MSG_ENGINE_NO2,  "no")
                                             : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_BGCOLLIDE] & 0x04) ? LLL(MSG_ENGINE_NO2,  "no")
                                             : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_BGCOLLIDE] & 0x08) ? LLL(MSG_ENGINE_NO2,  "no")
                                             : LLL(MSG_ENGINE_YES2, "yes")
            );
            sprintf
            (   (char*) gtempstring,
                "%s #0 %s #1/#2/#3:",
                LLL(MSG_SPRITE2, "Sprite"),
                LLL(MSG_VERSUS, "vs.")
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s, %s, %s\n",
                gtempstring,
                (memory[A_SPRITECOLLIDE] & 0x01) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x02) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x04) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes")
            );
            sprintf
            (   (char*) gtempstring,
                "%s #1 %s #0/#2/#3:",
                LLL(MSG_SPRITE2, "Sprite"),
                LLL(MSG_VERSUS, "vs.")
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s, %s, %s\n",
                gtempstring,
                (memory[A_SPRITECOLLIDE] & 0x01) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x08) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x10) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes")
            );
            sprintf
            (   (char*) gtempstring,
                "%s #2 %s #0/#1/#3:",
                LLL(MSG_SPRITE2, "Sprite"),
                LLL(MSG_VERSUS, "vs.")
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s, %s, %s\n",
                gtempstring,
                (memory[A_SPRITECOLLIDE] & 0x02) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x08) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x20) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes")
            );
            sprintf
            (   (char*) gtempstring,
                "%s #3 %s #0/#1/#2:",
                LLL(MSG_SPRITE2, "Sprite"),
                LLL(MSG_VERSUS, "vs.")
            );
            zprintf
            (   TEXTPEN_VIEW,
                " %-26s %s, %s, %s\n",
                gtempstring,
                (memory[A_SPRITECOLLIDE] & 0x04) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x10) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes"),
                (memory[A_SPRITECOLLIDE] & 0x20) ? LLL(MSG_ENGINE_NO2,  "no")
                                                 : LLL(MSG_ENGINE_YES2, "yes")
            );
        }
    adefault:
        if (machine == INTERTON || machine == ELEKTOR)
        {   zprintf
            (   TEXTPEN_VIEW,
                "CONSOLE:        %02X NOISE:          %02X\n",
                memory[IE_CONSOLE],
                memory[IE_NOISE]
            );
        }

        if (machines[machine].pvis >= 2)
        {   zprintf(TEXTPEN_VIEW, "---1st PVI---\n");
        } elif (machine == INTERTON || machine == ELEKTOR)
        {   zprintf
            (   TEXTPEN_VIEW,
                "P1LEFTKEYS:     %02X P1MIDDLEKEYS:   %02X P1RIGHTKEYS:    %02X\n",
                memory[IE_P1LEFTKEYS],
                memory[IE_P1MIDDLEKEYS],
                memory[IE_P1RIGHTKEYS]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "P2LEFTKEYS:     %02X P2MIDDLEKEYS:   %02X P2RIGHTKEYS:    %02X\n",
                memory[IE_P2LEFTKEYS],
                memory[IE_P2MIDDLEKEYS],
                memory[IE_P2RIGHTKEYS]
            );
        }

        for (whichpvi = 0; whichpvi <= 2; whichpvi++)
        {   // don't adjust pvibase!
            if (whichpvi >= machines[machine].pvis)
            {   break;
            }
            if (whichpvi == 1)
            {   zprintf(TEXTPEN_VIEW, "---2nd PVI---\n");
            } elif (whichpvi == 2)
            {   zprintf(TEXTPEN_VIEW, "---3rd PVI---\n");
            }

            zprintf
            (   TEXTPEN_VIEW,
                "PITCH:          %02X SIZES:          %02X P1PADDLE:       %02X P2PADDLE:       %02X\n",
                memory[pvibase + (0x100 * whichpvi) + PVI_PITCH],
                memory[pvibase + (0x100 * whichpvi) + PVI_SIZES],
                memory[pvibase + (0x100 * whichpvi) + PVI_P1PADDLE],
                memory[pvibase + (0x100 * whichpvi) + PVI_P2PADDLE]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "SCORECTRL:      %02X SCORELT:        %02X SCORERT:        %02X BGCOLOUR:       %02X\n",
                memory[pvibase + (0x100 * whichpvi) + PVI_SCORECTRL],
                memory[pvibase + (0x100 * whichpvi) + PVI_SCORELT],
                memory[pvibase + (0x100 * whichpvi) + PVI_SCORERT],
                memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLOUR]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "BGCOLLIDE:      %02X SPRITECOLLIDE:  %02X SPR01COLOURS:   %02X SPR23COLOURS:   %02X\n",
                memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPR01COLOURS],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPR23COLOURS]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "SPRITE0AX,Y: %02X,%02X SPRITE1AX,Y: %02X,%02X SPRITE2AX,Y: %02X,%02X SPRITE3AX,Y: %02X,%02X\n",
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE0AX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE0AY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE1AX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE1AY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE2AX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE2AY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE3AX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE3AY]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "SPRITE0BX,Y: %02X,%02X SPRITE1BX,Y: %02X,%02X SPRITE2BX,Y: %02X,%02X SPRITE3BX,Y: %02X,%02X\n",
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE0BX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE0BY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE1BX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE1BY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE2BX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE2BY],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE3BX],
                memory[pvibase + (0x100 * whichpvi) + PVI_SPRITE3BY]
            );

            if (verbosity)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "%-27s %4.3f %s (note %s)\n",
                    LLL(MSG_PITCH, "Pitch:"),
                    (float) (dividend / (memory[pvibase + (0x100 * whichpvi) + PVI_PITCH] + 1)),
                    LLL(MSG_HERTZ, "Hz"),
                    (region == REGION_NTSC) ? (notes[idealfreq_ntsc[memory[pvibase + (0x100 * whichpvi) + PVI_PITCH]].whichnote].name) : (notes[idealfreq_pal[memory[pvibase + (0x100 * whichpvi) + PVI_PITCH]].whichnote].name)
                );

                if (memory[pvibase + (0x100 * whichpvi) + PVI_SCORECTRL] & 0x02)
                {   zprintf
                    (   TEXTPEN_VIEW,
                        "%-27s 1 %s 4 %s\n",
                        LLL(MSG_SCOREFORMAT, "Score format:"),
                        LLL(MSG_GROUPSOF, "group(s) of"),
                        LLL(MSG_DIGITS, "digits")
                    );
                } else
                {   zprintf
                    (   TEXTPEN_VIEW,
                        "%-27s 2 %s 2 %s\n",
                        LLL(MSG_SCOREFORMAT, "Score format:"),
                        LLL(MSG_GROUPSOF, "group(s) of"),
                        LLL(MSG_DIGITS, "digits")
                    );
                }

                if (memory[pvibase + (0x100 * whichpvi) + PVI_SCORECTRL] & 0x01)
                {   zprintf
                    (   TEXTPEN_VIEW,
                        "%-27s %s\n",
                        LLL(MSG_SCOREPOS, "Score position:"),
                        LLL(MSG_BOTTOMPOS, "bottom of screen")
                    );
                } else
                {   zprintf
                    (   TEXTPEN_VIEW,
                        "%-27s %s\n",
                        LLL(MSG_SCOREPOS, "Score position:"),
                        LLL(MSG_TOPPOS, "top of screen")
                    );
                }

                zprintf
                (   TEXTPEN_VIEW,
                    "%-27s %s\n",
                    LLL(MSG_GRIDBG, "Grid/background:"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLOUR] & 0x08) ? LLL(MSG_ENABLED, "enabled") : LLL(MSG_DISABLED, "disabled")
                );
                // grid and background colours are probably wrong for coin-ops
                // (unimportant as they don't make use of this anyway)
                zprintf
                (   TEXTPEN_VIEW,
                    "%s\n" \
                    " %-26s %s\n",
                    " %-26s %s\n",
                    LLL(MSG_COLOURS, "Colours:"),
                    LLL(MSG_BGCOLOUR, "Background:"),
                    colourname[memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLOUR] & 0x07],
                    LLL(MSG_GRIDCOLOUR, "Grid:"),
                    colourname[(memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLOUR] & 0x70) >> 4]
                );
                zprintf
                (   TEXTPEN_VIEW,
                    " %-25s: %s, %s, %s, %s\n",
                    LLL(MSG_SPRITES_MENU, "Sprites"),
                    colourname[calcspritecolour((whichpvi * 4)    )],
                    colourname[calcspritecolour((whichpvi * 4) + 1)],
                    colourname[calcspritecolour((whichpvi * 4) + 2)],
                    colourname[calcspritecolour((whichpvi * 4) + 3)]
                );

                zprintf
                (   TEXTPEN_VIEW,
                    "%-27s %s, %s, %s, %s\n",
                    LLL(MSG_SPRITESIZES, "Sprite sizes:"),
                    spritesizes[ memory[pvibase + (0x100 * whichpvi) + PVI_SIZES] & 0x03      ],
                    spritesizes[(memory[pvibase + (0x100 * whichpvi) + PVI_SIZES] & 0x0C) >> 2],
                    spritesizes[(memory[pvibase + (0x100 * whichpvi) + PVI_SIZES] & 0x30) >> 4],
                    spritesizes[(memory[pvibase + (0x100 * whichpvi) + PVI_SIZES] & 0xC0) >> 6]
                );

                zprintf
                (   TEXTPEN_VIEW,
                    "%-27s %s, %s, %s, %s\n",
                    LLL(MSG_SPRITESDRAWN, "Sprites drawn?"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x08) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x04) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x02) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x01) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );

                zprintf
                (   TEXTPEN_VIEW,
                    "%s\n %-26s %s, %s, %s, %s\n",
                    LLL(MSG_COLLISIONS, "Collisions:"),
                    LLL(MSG_SPRVSBG, "Sprites vs. background:"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x80) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x40) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x20) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_BGCOLLIDE] & 0x10) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );
                sprintf
                (   (char*) gtempstring,
                    "%s #0 %s #1/#2/#3:",
                    LLL(MSG_SPRITE2, "Sprite"),
                    LLL(MSG_VERSUS, "vs.")
                );
                zprintf
                (   TEXTPEN_VIEW,
                    " %-26s %s, %s, %s\n",
                    gtempstring,
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x20) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x10) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x08) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );
                sprintf
                (   (char*) gtempstring,
                    "%s #1 %s #0/#2/#3:",
                    LLL(MSG_SPRITE2, "Sprite"),
                    LLL(MSG_VERSUS, "vs.")
                );
                zprintf
                (   TEXTPEN_VIEW,
                    " %-26s %s, %s, %s\n",
                    gtempstring,
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x20) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x04) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x02) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );
                sprintf
                (   (char*) gtempstring,
                    "%s #2 %s #0/#1/#3:",
                    LLL(MSG_SPRITE2, "Sprite"),
                    LLL(MSG_VERSUS, "vs.")
                );
                zprintf
                (   TEXTPEN_VIEW,
                    " %-26s %s, %s, %s\n",
                    gtempstring,
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x10) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x04) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x01) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );
                sprintf
                (   (char*) gtempstring,
                    "%s #3 %s #0/#1/#2:",
                    LLL(MSG_SPRITE2, "Sprite"),
                    LLL(MSG_VERSUS, "vs.")
                );
                zprintf
                (   TEXTPEN_VIEW,
                    " %-26s %s, %s, %s\n",
                    gtempstring,
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x08) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x02) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no"),
                    (memory[pvibase + (0x100 * whichpvi) + PVI_SPRITECOLLIDE] & 0x01) ? LLL(MSG_ENGINE_YES2, "yes") : LLL(MSG_ENGINE_NO2, "no")
                );
    }   }   }

    zprintf(TEXTPEN_VIEW, "\n");
}

EXPORT void view_udgs(void)
{   if (machine == ARCADIA)
    {   arcadia_view_udgs();
    } elif (machines[machine].pvis)
    {   pvi_view_udgs();
    } elif (machine == BINBUG)
    {   binbug_view_udgs();
}   }

EXPORT void view_bios_ram(void)
{   int  i, y;

    switch (machine)
    {
    case ELEKTOR:
        if (memory[0x8B4] & PSU_S  ) psubits[0] = pswbit[style][0]; else psubits[0] = pswbit[style][0] + 32;
        if (memory[0x8B4] & PSU_F  ) psubits[1] = pswbit[style][1]; else psubits[1] = pswbit[style][1] + 32;
        if (memory[0x8B4] & PSU_II ) psubits[2] = pswbit[style][2]; else psubits[2] = pswbit[style][2] + 32;
        // no need to bother about UF1 & UF2 bits
        psubits[3] = EOS;
        if (memory[0x8B3] & PSL_IDC) pslbits[0] = pswbit[style][3]; else pslbits[0] = pswbit[style][3] + 32;
        if (memory[0x8B3] & PSL_RS ) pslbits[1] = pswbit[style][4]; else pslbits[1] = pswbit[style][4] + 32;
        if (memory[0x8B3] & PSL_WC ) pslbits[2] = pswbit[style][5]; else pslbits[2] = pswbit[style][5] + 32;
        if (memory[0x8B3] & PSL_OVF) pslbits[3] = pswbit[style][6]; else pslbits[3] = pswbit[style][6] + 32;
        if (memory[0x8B3] & PSL_COM) pslbits[4] = pswbit[style][7]; else pslbits[4] = pswbit[style][7] + 32;
        if (memory[0x8B3] & PSL_C  ) pslbits[5] = pswbit[style][8]; else pslbits[5] = pswbit[style][8] + 32;
        pslbits[6] = EOS;

        for (y = 0; y < 6; y++) // 6 character rows
        {   if (y == 0)
            {   zprintf(TEXTPEN_VIEW, "MONOB:  \"");
            } else
            {   zprintf(TEXTPEN_VIEW, "        \"");
            }

            monob(y);
            zprintf(TEXTPEN_VIEW, "%s", letters);

            if (y == 0)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "\" $8A0..$8AB: $%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
                    memory[0x8A0],
                    memory[0x8A1],
                    memory[0x8A2],
                    memory[0x8A3],
                    memory[0x8A4],
                    memory[0x8A5],
                    memory[0x8A6],
                    memory[0x8A7],
                    memory[0x8A8],
                    memory[0x8A9],
                    memory[0x8AA],
                    memory[0x8AB]
                );
            } elif (y == 1)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "\" $8B9..$8BD:                            $%02X %02X %02X %02X %02X\n",
                    memory[0x8B9],
                    memory[0x8BA],
                    memory[0x8BB],
                    memory[0x8BC],
                    memory[0x8BD]
                ); // this area would be better shown as code rather than data
            } elif (y == 3)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "\" LKBST:         $%02X RKBST:         $%02X MKBST:         $%02X\n",
                    memory[E_LKBST],
                    memory[E_RKBST],
                    memory[E_MKBST]
                );
            } elif (y == 4)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "\" BK1:         $%04X BK2:         $%04X PC:          $%04X\n",
                    (256 * memory[E_BK1]) + memory[E_BK1 + 1],
                    (256 * memory[E_BK2]) + memory[E_BK2 + 1],
                    (256 * memory[E_ZPC]) + memory[E_ZPC + 1]
                );
            } elif (y == 5)
            {   zprintf
                (   TEXTPEN_VIEW,
                    "\" R0:            $%02X PSU:           %s PSL:        %s\n",
                    memory[0x8AC],
                    psubits,
                    pslbits
                );
            } else
            {   zprintf(TEXTPEN_VIEW, "\"\n");
        }   }

        zprintf(TEXTPEN_VIEW, "MLINE:  \"");
        for (i = 0; i < 8; i++)
        {   zprintf(TEXTPEN_VIEW, "%c", elektor_chars1[memory[0x890 + i]]);
        }
        zprintf
        (   TEXTPEN_VIEW,
            "\" R1:            $%02X R2:            $%02X R3:            $%02X\n",
            memory[0x8AD],
            memory[0x8AE],
            memory[0x8AF]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "                   R4:            $%02X R5:            $%02X R6:            $%02X\n",
            memory[0x8B0],
            memory[0x8B1],
            memory[0x8B2]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "FSEQ:          $%02X ENTM:          $%02X MFUNC:         $%02X MSCR:        $%04X\n\n",
            memory[E_FSEQ], // FSEQ is aka SILENCE
            memory[E_ENTM],
            memory[E_MFUNC],
            (256 * memory[E_MSCR]) + memory[E_MSCR + 1]
        );
    acase PIPBUG:
        zprintf
        (   TEXTPEN_VIEW,
            "COM  ($400..$408):  $%02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
            memory[0x400],
            memory[0x401],
            memory[0x402],
            memory[0x403],
            memory[0x404],
            memory[0x405],
            memory[0x406],
            memory[0x407],
            memory[0x408]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "XGOT ($409..$40C):  $%02X %02X %02X %02X\n", // better to show this as code
            memory[0x409],
            memory[0x40A],
            memory[0x40B],
            memory[0x40C]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "BUFF ($413..$426):  $%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
            memory[0x413],
            memory[0x414],
            memory[0x415],
            memory[0x416],
            memory[0x417],
            memory[0x418],
            memory[0x419],
            memory[0x41A],
            memory[0x41B],
            memory[0x41C]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "                    $%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
            memory[0x41D],
            memory[0x41E],
            memory[0x41F],
            memory[0x420],
            memory[0x421],
            memory[0x422],
            memory[0x423],
            memory[0x424],
            memory[0x425],
            memory[0x426]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "TEMP: $%04X TEMQ: $%04X TEMR:   $%02X TEMS:   $%02X\n",
            (memory[0x40D] * 256) + memory[0x40E],
            (memory[0x40F] * 256) + memory[0x410],
            memory[T_TEMR],
            memory[T_TEMS]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "MARK: $%04X HDAT: $%04X LDAT: $%04X HADR: $%04X LADR: $%04X\n",
            (memory[T_MARK] * 256) + memory[T_MARK + 1],
            (memory[T_HDAT] * 256) + memory[T_HDAT + 1],
            (memory[T_LDAT] * 256) + memory[T_LDAT + 1],
            (memory[T_HADR] * 256) + memory[T_HADR + 1],
            (memory[T_LADR] * 256) + memory[T_LADR + 1]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "BPTR:   $%02X MCNT:   $%02X CNT:    $%02X CODE:   $%02X OKGO:   $%02X BCC:   $%02X\n\n",
            memory[T_BPTR],
            memory[T_MCNT],
            memory[T_CNT ],
            memory[T_CODE],
            memory[T_OKGO],
            memory[T_BCC ]
        );
    acase INSTRUCTOR:
        for (i = 0x17C0; i < 0x1800; i += 16)
        {   dumprow(i);
        }
        zprintf(TEXTPEN_VIEW, "\n");
    acase TWIN:
        if (twin_dosver != TWIN_NODOS)
        {   twin_view_dos();
        } else
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!")); // wrong DOS really
        }
    acase CD2650:
        zprintf(TEXTPEN_VIEW, "BIOS RAM: \n");
        zprintf
        (   TEXTPEN_VIEW,
            "ADD:  $%04X BKP:  $%04X BPD:  $%04X CUR:  $%04X\n",
            (256 * memory[C_ADD1]) + memory[C_ADD2],
            (256 * memory[C_BKP1]) + memory[C_BKP2],
            (256 * memory[C_BPD1]) + memory[C_BPD2],
            (256 * memory[C_CUR1]) + memory[C_CUR2]
        );
        zprintf
        (   TEXTPEN_VIEW,
            "LENT:   $%02X SUMC:   $%02X\n\n",
            memory[C_LENT],
            memory[C_SUMC]
        );
        if (cd2650_dosver == DOS_P1DOS)
        {   zprintf(TEXTPEN_VIEW, "P1 DOS RAM:\n");
            zprintf(TEXTPEN_VIEW, "VersionCode:    %d.%d\n"        , (memory[0x6003] & 0xF0) >> 4, (memory[0x6003] & 0x0F));
            zstrncpy(gtempstring, (const char*) &memory[0x6050], 8);
            zprintf(TEXTPEN_VIEW, "ParsedFilename: \"%s\"\n"       , gtempstring);
            zstrncpy(gtempstring, (const char*)  &memory[0x6058], 4);
            zprintf(TEXTPEN_VIEW, "ParsedType:     \"%s\"\n"       , gtempstring);
            zstrncpy(gtempstring, (const char*)  &memory[0x605C], 8);
            zprintf(TEXTPEN_VIEW, "PFName2:        \"%s\"\n"       , gtempstring);
            zstrncpy(gtempstring, (const char*)  &memory[0x6064], 4);
            zprintf(TEXTPEN_VIEW, "PFTyp2:         \"%s\"\n"       , gtempstring);
            zprintf(TEXTPEN_VIEW, "FileUnit        %d\n"           , memory[0x6068]);
            zprintf(TEXTPEN_VIEW, "OpenFilePtr:    $%02X%02X\n"    , memory[0x6069], memory[0x606A]);
            zstrncpy(gtempstring, (const char*)  &memory[0x606B], 8);
            zprintf(TEXTPEN_VIEW, "Codeword:       \"%s\"\n",        gtempstring);
            zstrncpy(gtempstring, (const char*)  &memory[0x6073], 8);
            zprintf(TEXTPEN_VIEW, "EntrCodeWord:   \"%s\"\n",        gtempstring);
            zstrncpy(gtempstring, (const char*)  &memory[0x607B], 64);
            zprintf(TEXTPEN_VIEW, "CmdLine:        \"%s\"\n",        gtempstring);
            zprintf(TEXTPEN_VIEW, "CursorAddr:     $%02X%02X\n"    , memory[0x60BC], memory[0x60BD]);
            zprintf(TEXTPEN_VIEW, "NumUnits:       %d\n"           , memory[0x60BE]);
            zprintf(TEXTPEN_VIEW, "LastUnit:       %d\n"           , memory[0x60BF]);
            zprintf(TEXTPEN_VIEW, "DefaultUnit:    %d\n"           , memory[0x60C0]);
            if (yank)
            {   zstrncpy(gtempstring, (const char*) &memory[0x60C1], 8);
                zprintf(TEXTPEN_VIEW, "CurrDate:       \"%s\" (MM-DD-YY)\n", gtempstring);
            } else
            {   zprintf(TEXTPEN_VIEW, "CurrDate:       \"%c%c/%c%c/%c%c\" (DD/MM/YY)\n",
                memory[0x60C4], memory[0x60C5],
                memory[0x60C1], memory[0x60C2],
                memory[0x60C7], memory[0x60C8]);
            }
            zstrncpy(gtempstring, (const char*)  &memory[0x60C9], 8);
            zprintf(TEXTPEN_VIEW, "CurrSignon:     \"%s\"\n",        gtempstring);
            zprintf(TEXTPEN_VIEW, "CmdLinePtr:     %d\n"           , memory[0x60D1]);
            if (memory[0x60D2])
            {   zprintf(TEXTPEN_VIEW, "PrivilegedMode: %d (supervisor)\n", memory[0x60D2]);
            } else
            {   zprintf(TEXTPEN_VIEW, "PrivilegedMode: 0 (normal user)\n");
            }
            zprintf(TEXTPEN_VIEW, "TargetAddr:     $%02X%02X\n"    , memory[0x60D3], memory[0x60D4]);
        }
    acase PHUNSY:
        zprintf(TEXTPEN_VIEW, "MDCR RAM ($C00..$E40): \n");
        for (i = 0xC00; i <= 0xE40; i += 16) // it would be better to omit $E41..$E4F but dumprow() doesn't allow this
        {   dumprow(i);
        }
        zprintf
        (   TEXTPEN_VIEW,
            "\n%s (%s) ($EE0..$F00):\n",
            LLL(MSG_VIEW_BRAM,  "BIOS RAM"  ),
            LLL(MSG_SCRATCHPAD, "scratchpad")
        );
        zprintf
        (   TEXTPEN_VIEW,
            "ZB1A:   $%04X ZB2A:   $%04X CMAD:   $%04X ERET:   $%04X\n",
            (256 * memory[0xEE0]) + memory[0xEE1], // ZB1A
            (256 * memory[0xEE2]) + memory[0xEE3], // ZB2A
            (256 * memory[0xEE4]) + memory[0xEE5], // CMAD
            (256 * memory[0xEE6]) + memory[0xEE7]  // ERET
        );
        zprintf
        (   TEXTPEN_VIEW,
            "IOAD:   $%04X IIAD:   $%04X ICAD:   $%04X\n",
            (256 * memory[0xEE8]) + memory[0xEE9], // IOAD
            (256 * memory[0xEEA]) + memory[0xEEB], // IIAD
            (256 * memory[0xEEC]) + memory[0xEED]  // ICAD
        );
        zprintf
        (   TEXTPEN_VIEW,
            "CURS:   $%04X TBSR:   $%04X\n",
            (256 * memory[0xEF4]) + memory[0xEF5], // CURS (cursor position)
            (256 * memory[0xEFE]) + memory[0xEFF]  // TBSR (two bytes register)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "STAD:   $%04X ENAD:   $%04X TOAD:   $%04X\n",
            (256 * memory[0xEF8]) + memory[0xEF9], // STAD (start address)
            (256 * memory[0xEFA]) + memory[0xEFB], // ENAD (end address)
            (256 * memory[0xEFC]) + memory[0xEFD]  // TOAD (target address)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "BRTRES:   $%02X CURRES:   $%02X COMRES:   $%02X CPORES:   $%02X\n",
            memory[0xEEE], // BRTRES (baud rate)
            memory[0xEEF], // CURRES (cursor position)
            memory[0xEF6], // COMRES (command compare)
            memory[0xEF7]  // CPORES (control port out storage)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "LESTRE:   $%02X RIENRE:   $%02X UPSTRE:   $%02X LOENRE:   $%02X\n",
            memory[0xEF1], // LESTRE (screen border left)
            memory[0xEF3], // RIENRE (screen border right)
            memory[0xEF0], // UPSTRE (screen border upper)
            memory[0xEF2]  // LESTRE (screen border lower)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "INPRAM:   $%02X\n",
            memory[0xF00]  // INPRAM (index)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "\n%s (%s) ($F01..$FFF):\n",
            LLL(MSG_VIEW_BRAM, "BIOS RAM"            ),
            LLL(MSG_BUFFER,    "command input buffer")
        );
        for (i = 0xF01; i < 0x1000; i += 16) // $F01..$1000 (it would be better to omit $1000 but dumprow() doesn't allow this
        {   dumprow(i);
        }
        zprintf(TEXTPEN_VIEW, "\n");
    acase SELBST:
        for (i = 0x800; i <= 0x8FF; i += 16)
        {   dumprow(i);
        }

        if (selbst_biosver == SELBST_BIOS09)
        {   if (memory[0x80C] & PSU_S  ) psubits[0] = pswbit[style][0]; else psubits[0] = pswbit[style][0] + 32;
            if (memory[0x80C] & PSU_F  ) psubits[1] = pswbit[style][1]; else psubits[1] = pswbit[style][1] + 32;
            if (memory[0x80C] & PSU_II ) psubits[2] = pswbit[style][2]; else psubits[2] = pswbit[style][2] + 32;
            psubits[3] = EOS;
            if (memory[0x80B] & PSL_IDC) pslbits[0] = pswbit[style][3]; else pslbits[0] = pswbit[style][3] + 32;
            if (memory[0x80B] & PSL_RS ) pslbits[1] = pswbit[style][4]; else pslbits[1] = pswbit[style][4] + 32;
            if (memory[0x80B] & PSL_WC ) pslbits[2] = pswbit[style][5]; else pslbits[2] = pswbit[style][5] + 32;
            if (memory[0x80B] & PSL_OVF) pslbits[3] = pswbit[style][6]; else pslbits[3] = pswbit[style][6] + 32;
            if (memory[0x80B] & PSL_COM) pslbits[4] = pswbit[style][7]; else pslbits[4] = pswbit[style][7] + 32;
            if (memory[0x80B] & PSL_C  ) pslbits[5] = pswbit[style][8]; else pslbits[5] = pswbit[style][8] + 32;
            pslbits[6] = EOS;

            zprintf
            (   TEXTPEN_VIEW,
                "\nSVR0:          $%02X SVR1:          $%02X PSUS:          %s PSLS:       %s\n",
                memory[0x804],
                memory[0x801],
                psubits,
                pslbits
            );
            zprintf
            (   TEXTPEN_VIEW,
                "                   SR10:          $%02X SR20:          $%02X SR30:          $%02X\n",
                memory[0x805],
                memory[0x806],
                memory[0x807]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "                   SR11:          $%02X SR21:          $%02X SR31:          $%02X\n",
                memory[0x808],
                memory[0x809],
                memory[0x80A]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "SR0:           $%02X SR1:           $%02X SR2:           $%02X SR3:           $%02X\n",
                memory[0x80D],
                memory[0x80E],
                memory[0x80F],
                memory[0x810]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "TC:          $%04X TR:          $%04X BKP:         $%04X BPD:         $%04X\n",
                (256 * memory[0x815]) + memory[0x816],
                (256 * memory[0x817]) + memory[0x818],
                (256 * memory[0x823]) + memory[0x824],
                (256 * memory[0x825]) + memory[0x826]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "SVDT:          $%02X TDAS:          $%02X HPOS:          $%02X\n",
                memory[0x802],
                memory[0x803],
                memory[0x814]
            );
            zprintf
            (   TEXTPEN_VIEW,
                "ADD1:          $%02X ADD2:          $%02X LENT:          $%02X SUMC:          $%02X\n",
                memory[0x81F],
                memory[0x820],
                memory[0x821],
                memory[0x822]
            );
        }
    adefault: // eg. ARCADIA, INTERTON, BINBUG, coin-ops, MIKIT, PONG, TYPERIGHT
        zprintf(TEXTPEN_CLIOUTPUT, "%s\n\n", LLL(MSG_WRONGGUEST, "Wrong guest machine!"));
}   }

EXPORT void clearcoverage(void)
{   int i;

    for (i = 0; i < 258; i++)
    {   coverage_io[i] = 0;
    }
    for (i = 0; i < 32 * KILOBYTE; i++)
    {   coverage[i]   = 0;
        asicreads[i]  =
        asicwrites[i] = 0;
}   }

EXPORT void view_cpu_2650(FLAG newline)
{   FAST TEXT ClockStr[13 + 1];

    if (machine == PONG || machine == TYPERIGHT)
    {   return;
    }

    if (psu & PSU_S  ) psubits[0] = pswbit[style][0]; else psubits[0] = pswbit[style][0] + 32;
    if (psu & PSU_F  ) psubits[1] = pswbit[style][1]; else psubits[1] = pswbit[style][1] + 32;
    if (psu & PSU_II ) psubits[2] = pswbit[style][2]; else psubits[2] = pswbit[style][2] + 32;
    if (psu & PSU_UF1) psubits[3] = '1';              else psubits[3] = '.';
    if (psu & PSU_UF2) psubits[4] = '2';              else psubits[4] = '.';
    psubits[5] = EOS;
    if (psl & PSL_IDC) pslbits[0] = pswbit[style][3]; else pslbits[0] = pswbit[style][3] + 32;
    if (psl & PSL_RS ) pslbits[1] = pswbit[style][4]; else pslbits[1] = pswbit[style][4] + 32;
    if (psl & PSL_WC ) pslbits[2] = pswbit[style][5]; else pslbits[2] = pswbit[style][5] + 32;
    if (psl & PSL_OVF) pslbits[3] = pswbit[style][6]; else pslbits[3] = pswbit[style][6] + 32;
    if (psl & PSL_COM) pslbits[4] = pswbit[style][7]; else pslbits[4] = pswbit[style][7] + 32;
    if (psl & PSL_C  ) pslbits[5] = pswbit[style][8]; else pslbits[5] = pswbit[style][8] + 32;
    pslbits[6] = EOS;

    ClockStr[13] = EOS;
    longcomma(scale_time(cycles_2650), (STRPTR) ClockStr);
    DISCARD stcl_d((char*) XStr, (long) cpux);
    DISCARD stcl_d((char*) YStr, (long) cpuy);

    switch (style)
    {
    case STYLE_OLDCALM:
        zprintf
        (   TEXTPEN_VIEW,
            "%-11s %s  A: $%02X  B: $%02X  C: $%02X  D: $%02X   U: %s  SP: %d\n",
            timeunitstr1,
            ClockStr,
            r[0],
            r[1],
            r[2],
            r[3],
            psubits,
            (int) (psu & PSU_SP)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "    X: %3s         Y: %3s         B': $%02X C': $%02X D': $%02X   L: %s CC: %s\n",
            (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) XStr) : "-",
            (machine == ARCADIA || machines[machine].pvis                    || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) YStr) : "-",
            r[4],
            r[5],
            r[6],
            pslbits,
            ccstring[style][(psl & 0xC0) >> 6] // %11000000 -> %00000011
        );
        zprintf
        (   TEXTPEN_VIEW,
            "    RAS: $%04X $%04X $%04X $%04X $%04X $%04X $%04X $%04X   PC: $%04X\n",
            ras[0],
            ras[1],
            ras[2],
            ras[3],
            ras[4],
            ras[5],
            ras[6],
            ras[7],
            iar
        );
    acase STYLE_IEEE:
        zprintf
        (   TEXTPEN_VIEW,
            "%-11s %s .0: $%02X .1: $%02X .2: $%02X .3: $%02X  .U: %s  .SP: %d\n",
            timeunitstr1,
            ClockStr,
            r[0],
            r[1],
            r[2],
            r[3],
            psubits,
            (int) (psu & PSU_SP)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "    X: %3s         Y: %3s         .4: $%02X .5: $%02X .6: $%02X  .L: %s .CC: %s\n",
            (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) XStr) : "-",
            (machine == ARCADIA || machines[machine].pvis                    || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) YStr) : "-",
            r[4],
            r[5],
            r[6],
            pslbits,
            ccstring[style][(psl & 0xC0) >> 6] // %11000000 -> %00000011
        );
        zprintf
        (   TEXTPEN_VIEW,
            "   .RAS: $%04X $%04X $%04X $%04X $%04X $%04X $%04X $%04X  .PC: $%04X\n",
            ras[0],
            ras[1],
            ras[2],
            ras[3],
            ras[4],
            ras[5],
            ras[6],
            ras[7],
            iar
        );
    adefault:
        zprintf
        (   TEXTPEN_VIEW,
            "%-11s %s R0: $%02X R1: $%02X R2: $%02X R3: $%02X PSU: %s  SP: %d\n",
            timeunitstr1,
            ClockStr,
            r[0],
            r[1],
            r[2],
            r[3],
            psubits,
            (int) (psu & PSU_SP)
        );
        zprintf
        (   TEXTPEN_VIEW,
            "    X: %3s         Y: %3s         R4: $%02X R5: $%02X R6: $%02X PSL: %s CC: %s\n",
            (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) XStr) : "-",
            (machine == ARCADIA || machines[machine].pvis                    || machine == BINBUG || machine == CD2650 || machine == PHUNSY) ? ((char*) YStr) : "-",
            r[4],
            r[5],
            r[6],
            pslbits,
            ccstring[style][(psl & 0xC0) >> 6] // %11000000 -> %00000011
        );
        if (style == STYLE_NEWCALM)
        {   zprintf
            (   TEXTPEN_VIEW,
                "    RAS: $%04X $%04X $%04X $%04X $%04X $%04X $%04X $%04X  PC:  $%04X\n",
                ras[0],
                ras[1],
                ras[2],
                ras[3],
                ras[4],
                ras[5],
                ras[6],
                ras[7],
                iar
            );
        } else
        {   zprintf
            (   TEXTPEN_VIEW,
                "    RAS: $%04X $%04X $%04X $%04X $%04X $%04X $%04X $%04X  IAR: $%04X\n",
                ras[0],
                ras[1],
                ras[2],
                ras[3],
                ras[4],
                ras[5],
                ras[6],
                ras[7],
                iar
            );
    }   }

    if (newline)
    {   zprintf(TEXTPEN_VIEW, "\n");
}   }

EXPORT void loadsym_full(STRPTR symfilename)
{   FILE* TheLocalHandle;

    cd_projects();
    if (getsize((STRPTR) symfilename) == 0)
    {   fixextension(filekind[KIND_SYM].extension[0], (STRPTR) symfilename, FALSE, "");
    }
    symsize = (int) getsize((STRPTR) symfilename);
    if ((TheLocalHandle = fopen((const char*) symfilename, "rb")))
    {   SymBuffer = malloc(symsize);
        if (fread(SymBuffer, (size_t) symsize, 1, TheLocalHandle) == 1)
        {   loadsym((TEXT*) SymBuffer);
            free(SymBuffer);
            SymBuffer = NULL;
            zprintf(TEXTPEN_CLIOUTPUT, "%s.\n\n", LLL(MSG_OK, "OK"));
        } else
        {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
        }
        fclose(TheLocalHandle);
        // TheLocalHandle = NULL;
    } else
    {   zprintf(TEXTPEN_CLIOUTPUT, LLL(MSG_FAILED, "Failed!\n\n"));
    }
    cd_progdir();
}

EXPORT FLAG hasrastlines(void)
{   if
    (   machine == ARCADIA
     || machines[machine].pvis
     || machine == BINBUG
     || machine == CD2650
     || machine == PHUNSY
    )
    {   return TRUE;
    }

    // PIPBUG, INSTRUCTOR, TWIN, SELBST, MIKIT, PONG, TYPERIGHT
    return FALSE;
}

EXPORT void commandusage(int command)
{   switch (command)
    {
    case MENUFAKE_BASE:
        zprintf(TEXTPEN_CLIOUTPUT, "BASE 2|%%: %s\n" \
                                   "BASE 8|@: %s\n" \
                                   "BASE 10|!: %s\n" \
                                   "BASE 16|$: %s\n",
                                   LLL(menuinfo2[MENUOPT_BASE_BINARY ].desc_id, menuinfo2[MENUOPT_BASE_BINARY ].desc_str),
                                   LLL(menuinfo2[MENUOPT_BASE_OCTAL  ].desc_id, menuinfo2[MENUOPT_BASE_OCTAL  ].desc_str),
                                   LLL(menuinfo2[MENUOPT_BASE_DECIMAL].desc_id, menuinfo2[MENUOPT_BASE_DECIMAL].desc_str),
                                   LLL(menuinfo2[MENUOPT_BASE_HEX    ].desc_id, menuinfo2[MENUOPT_BASE_HEX    ].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: BASE [2|8|10|16|%%|@|!|$]\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_CPU:
        zprintf(TEXTPEN_CLIOUTPUT, "CPU 0: %s\n" \
                                   "CPU 1: %s\n",
                                   LLL(menuinfo2[MENUOPT_CPU_0].desc_id, menuinfo2[MENUOPT_CPU_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_CPU_1].desc_id, menuinfo2[MENUOPT_CPU_1].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: CPU 0|1\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_DRAW:
        zprintf(TEXTPEN_CLIOUTPUT, "DRAW 0: %s\n" \
                                   "DRAW 1: %s\n" \
                                   "DRAW 2: %s\n" \
                                   "DRAW 3: %s\n" \
                                   "DRAW 4: %s\n",
                                   LLL(menuinfo2[MENUOPT_DRAW_0].desc_id, menuinfo2[MENUOPT_DRAW_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRAW_1].desc_id, menuinfo2[MENUOPT_DRAW_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRAW_2].desc_id, menuinfo2[MENUOPT_DRAW_2].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRAW_3].desc_id, menuinfo2[MENUOPT_DRAW_3].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRAW_4].desc_id, menuinfo2[MENUOPT_DRAW_4].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: DRAW 0|1|2|3|4\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_DRIVE:
        zprintf(TEXTPEN_CLIOUTPUT, "DRIVE 0: %s\n" \
                                   "DRIVE 1: %s\n" \
                                   "DRIVE 2: %s\n" \
                                   "DRIVE 3: %s\n",
                                   LLL(menuinfo2[MENUOPT_DRIVE_0].desc_id, menuinfo2[MENUOPT_DRIVE_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRIVE_1].desc_id, menuinfo2[MENUOPT_DRIVE_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRIVE_2].desc_id, menuinfo2[MENUOPT_DRIVE_2].desc_str),
                                   LLL(menuinfo2[MENUOPT_DRIVE_3].desc_id, menuinfo2[MENUOPT_DRIVE_3].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: %s\n\n", LLL(MSG_USAGE, "Usage"), LLL(MSG_USAGE_DRIVE, "DRIVE [<drive>]"));
    acase MENUITEM_L_A:
    case MENUITEM_L_B:
    case MENUITEM_L_C:
    case MENUITEM_L_I:
    case MENUITEM_L_N:
    case MENUITEM_L_P:
    case MENUITEM_L_S:
        zprintf(TEXTPEN_CLIOUTPUT, "%s: L A|B|C|I|N|P|S\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_N:
        zprintf(TEXTPEN_CLIOUTPUT, "N 0: %s\n" \
                                   "N 1: %s\n" \
                                   "N 2: %s\n" \
                                   "N 3: %s\n" \
                                   "N 4: %s\n",
                                   LLL(menuinfo2[MENUOPT_N_0].desc_id, menuinfo2[MENUOPT_N_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_N_1].desc_id, menuinfo2[MENUOPT_N_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_N_2].desc_id, menuinfo2[MENUOPT_N_2].desc_str),
                                   LLL(menuinfo2[MENUOPT_N_3].desc_id, menuinfo2[MENUOPT_N_3].desc_str),
                                   LLL(menuinfo2[MENUOPT_N_4].desc_id, menuinfo2[MENUOPT_N_4].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: N 0|1|2|3|4\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_SPR:
        zprintf(TEXTPEN_CLIOUTPUT, "SPR 0: %s\n" \
                                   "SPR 1: %s\n" \
                                   "SPR 2: %s\n",
                                   LLL(menuinfo2[MENUOPT_SPR_0].desc_id, menuinfo2[MENUOPT_SPR_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_SPR_1].desc_id, menuinfo2[MENUOPT_SPR_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_SPR_2].desc_id, menuinfo2[MENUOPT_SPR_2].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: SPR 0|1|2\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUITEM_TRAIN:
        zprintf(TEXTPEN_CLIOUTPUT, "%s\n", LLL(menuinfo1[MENUITEM_TRAIN].desc_id, menuinfo1[MENUITEM_TRAIN].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: TRAIN [<value>]\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_TU:
        zprintf(TEXTPEN_CLIOUTPUT, "TU 0: %s\n" \
                                   "TU 1: %s\n" \
                                   "TU 2: %s\n",
                                   LLL(menuinfo2[MENUOPT_TU_0].desc_id, menuinfo2[MENUOPT_TU_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_TU_1].desc_id, menuinfo2[MENUOPT_TU_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_TU_2].desc_id, menuinfo2[MENUOPT_TU_2].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: TU 0|1|2\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_VERBOSITY:
        zprintf(TEXTPEN_CLIOUTPUT, "VB|VERBOSE 0: %s\n" \
                                   "VB|VERBOSE 1: %s\n" \
                                   "VB|VERBOSE 2: %s\n",
                                   LLL(menuinfo2[MENUOPT_VB_0].desc_id, menuinfo2[MENUOPT_VB_0].desc_str),
                                   LLL(menuinfo2[MENUOPT_VB_1].desc_id, menuinfo2[MENUOPT_VB_1].desc_str),
                                   LLL(menuinfo2[MENUOPT_VB_2].desc_id, menuinfo2[MENUOPT_VB_2].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: VB|VERBOSE 0|1|2\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUITEM_VIEW_BASIC:
    case MENUITEM_VIEW_BIOS:
    case MENUITEM_VIEW_CPU:
    case MENUITEM_VIEW_PSG:
    case MENUITEM_VIEW_RAM:
    case MENUITEM_VIEW_SCRN:
    case MENUITEM_VIEW_UDG:
    case MENUITEM_VIEW_XVI:
        zprintf(TEXTPEN_CLIOUTPUT, "%s: V|VIEW BASIC|BIOS|CPU|PSG|RAM|SCRN|UDG|XVI\n\n", LLL(MSG_USAGE, "Usage"));
    acase MENUFAKE_WW:
        zprintf(TEXTPEN_CLIOUTPUT, "WW NONE: %s\n" \
                                   "WW SOME: %s\n" \
                                   "WW ALL:  %s\n",
                                   LLL(menuinfo2[MENUOPT_WW_NONE].desc_id, menuinfo2[MENUOPT_WW_NONE].desc_str),
                                   LLL(menuinfo2[MENUOPT_WW_SOME].desc_id, menuinfo2[MENUOPT_WW_SOME].desc_str),
                                   LLL(menuinfo2[MENUOPT_WW_ALL ].desc_id, menuinfo2[MENUOPT_WW_ALL ].desc_str));
        zprintf(TEXTPEN_CLIOUTPUT, "%s: WW NONE|SOME|ALL\n", LLL(MSG_USAGE, "Usage"));
    adefault:
        if (menuinfo1[command].usage_id == (ULONG) -1)
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n", menuinfo1[command].desc_str);
            zprintf(TEXTPEN_CLIOUTPUT, "%s: %s\n\n", LLL(MSG_USAGE, "Usage"),                                  menuinfo1[command].usage_str );
        } else
        {   zprintf(TEXTPEN_CLIOUTPUT, "%s\n", LLL(menuinfo1[command].desc_id, menuinfo1[command].desc_str));
            zprintf(TEXTPEN_CLIOUTPUT, "%s: %s\n\n", LLL(MSG_USAGE, "Usage"), LLL(menuinfo1[command].usage_id, menuinfo1[command].usage_str));
}   }   }
