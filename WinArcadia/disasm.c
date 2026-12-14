// 1. INCLUDES------------------------------------------------------------

#ifdef AMIGA
    #include "amiga.h"
    #include <proto/locale.h>  // GetCatalogStr()
    #include <proto/dos.h>     // Write()
#endif
#ifdef WIN32
    #include "ibm.h"
    #define EXEC_TYPES_H
    #include "resource.h"
#endif

#include <stdio.h>             // zprintf()
#include <stdlib.h>            // for malloc(), calloc(), free(), rand()
#include <string.h>            // strcpy()

#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"

#include "disasm.h"

// 2. DEFINES-------------------------------------------------------------

#define CCMODE_UNDEFINED  0
#define CCMODE_COMPARE    1
#define CCMODE_ARITHMETIC 2
#define CCMODE_TEST       3

// 3. EXPORTED VARIABLES--------------------------------------------------

EXPORT char  mn[1024 + 1],
             v[3 + 8 + 1], // enough for "'B'01010101"
             v_pse[9 + 1]; // enough for "%01010101"
EXPORT int   disassembling = 0,
             nextdis       = 0;
EXPORT FILE* DisHandle     = NULL;

/* (See also disasm.h)

4. IMPORTED VARIABLES-------------------------------------------------- */

IMPORT       TEXT  asciiname_short[259][3 + 1],
                   datetimestring[40 + 1],
                   friendly[FRIENDLYLENGTH + 1];
IMPORT       UBYTE memory[32768],
                   opcode,
                   psl,
                   psu,
                   startaddr_h, startaddr_l,
                   rr, // register (0..6)
                   r[7]; // register is a reserved word
IMPORT       UWORD iar,
                   mirror_r[32768],
                   mirror_w[32768];
IMPORT       ULONG cycles_2650;
IMPORT       int   addr,
                   firstdoscodecomment, lastdoscodecomment,
                   firstdosdatacomment, lastdosdatacomment,
                   firstdosequiv,       lastdosequiv,
                   foundequiv,
                   machine,
                   memmap,
                   phunsy_biosver,
                   ppc,
                   pvibase,
                   selbst_biosver,
                   style,
                   supercpu,
                   table_size_2650[256],
                   timeunit,
                   userlabels,
                   verbosity,
                   whichgame;
IMPORT       MEMFLAG                  memflags[ALLTOKENS];
IMPORT       struct EquivalentStruct  equivalents[],
                                      symlabel[SYMLABELS_MAX + 1];
IMPORT       struct HostMachineStruct hostmachines[MACHINES];
IMPORT       struct KindStruct        filekind[KINDS];
IMPORT       struct MachineStruct     machines[MACHINES];
IMPORT       struct MemMapInfoStruct  memmapinfo[MEMMAPS];
IMPORT const int                      relative_2650[128];
IMPORT const STRPTR                   ccstring[STYLES][4];
IMPORT const struct CodeCommentStruct codecomment[];
IMPORT const struct DataCommentStruct datacomment[];
IMPORT const struct KnownStruct       known[KNOWNGAMES];

#ifdef AMIGA
    IMPORT   struct Catalog*          CatalogPtr;
#endif
#ifdef WIN32
    IMPORT   int                      CatalogPtr;
#endif

// 5. MODULE VARIABLES----------------------------------------------------

MODULE FLAG  indexed;
MODULE UWORD disflag[32768],           // seems to cause a crash on WinArcadia...
             threadlist[32768];        // ...if these are PERSISTent to disassemble_2650()
MODULE ULONG tea         = OUTOFRANGE; // trace effective address
MODULE char  addressstring[80 + 1],    // "*SPRITECOLLIDE,r3+ [SPRITECOLLIDE]" is no longer the largest possible
             an[128 + 1],              // [80 + 1] is probably still enough
             byte1[2 + 1],
             byte2[2 + 1],
             byte3[2 + 1],
             en[1024 + 1],
             pseudostring[80 + 1],
             reg[2 + 1],
             tn[80 + 1];
MODULE int   ccmode      = CCMODE_UNDEFINED,
             duration;

MODULE const STRPTR cctrue[STYLES][4] = {
{ "if CC == EQ then ", // was "if == then "
  "if CC == GT then ", // was "if > then "
  "if CC == LT then ", // was "if < then "
  ""
},
{ "if CC == EQ then ", // was "if == then "
  "if CC == GT then ", // was "if > then "
  "if CC == LT then ", // was "if < then "
  ""
},
{ "if CC == EQ then ", // was "if == then "
  "if CC == GT then ", // was "if > then "
  "if CC == LT then ", // was "if < then "
  ""
},
{ "if CC == EQ then ",
  "if CC == GT then ",
  "if CC == LT then ",
  ""
},
{ "if .CC == EQ then ", // was "if == then "
  "if .CC == GT then ", // was "if > then "
  "if .CC == LT then ", // was "if < then "
  ""
} }, ccfalse[STYLES][4] = {
{ "if CC != EQ then ", // was "if != then "
  "if CC != GT then ", // was "if <= then "
  "if CC != LT then ", // was "if >= then "
  "if 0 then "
},
{ "if CC != EQ then ", // was "if != then "
  "if CC != GT then ", // was "if <= then "
  "if CC != LT then ", // was "if >= then "
  "if 0 then "
},
{ "if CC != EQ then ", // was "if != then "
  "if CC != GT then ", // was "if <= then "
  "if CC != LT then ", // was "if >= then "
  "if 0 then "
},
{ "if CC != EQ then ",
  "if CC != GT then ",
  "if CC != LT then ",
  "if 0 then "
},
{ "if .CC != EQ then ", // was "if != then "
  "if .CC != GT then ", // was "if <= then "
  "if .CC != LT then ", // was "if >= then "
  "if 0 then "
} };

/* 6. STRUCTURES----------------------------------------------------------

(None)

7. MODULE FUNCTIONS---------------------------------------------------- */

MODULE FLAG do_data_comment(int whichcomment, int whichaddr, int mode, FLAG first, STRPTR stringptr);
MODULE void extracomment(int whichcomment, int address, STRPTR stringptr);
MODULE void show_code_comment(int whichaddr);
MODULE void show_comments(int whichaddr);
MODULE void ABS_EA_TRACE(void);
MODULE void REL_EA_TRACE(void);
MODULE void BRA_EA_TRACE(FLAG full);
MODULE void ZERO_EA_TRACE(FLAG full);

// 8. CODE----------------------------------------------------------------

EXPORT void tracecpu_2650(FLAG full, FLAG quiet)
{   FAST FLAG maybe,
              started;
    FAST int  i,
              length;

    if (full) // opcode will have already been set by caller
    {   if (verbosity != VERBOSITY_MINIMUM && !quiet && number_to_friendly(iar, (STRPTR) friendly, FALSE, 0, 15, TRUE) != EOS)
        {   zprintf(TEXTPEN_LABEL, "%s: ;$%X\n", friendly, iar);
    }   }
    else
    {   opcode = memory[iar]; // needed!
    }
    GET_RR;

    switch (style)
    {
    case STYLE_OLDCALM:
        if (rr >= 4)
        {   reg[0] = 'B' + rr - 4;
            reg[1] = QUOTE;
            reg[2] = EOS;
        } else
        {   reg[0] = 'A' + rr;
            reg[1] = EOS;
        }
    acase STYLE_IEEE:
        reg[0] = '.';
        reg[1] = '0' + rr;
        reg[2] = EOS;
    adefault:
        reg[0] = 'r';
        reg[1] = '0' + rr;
        reg[2] = EOS;
    }

    en[0] = EOS;

    if (verbosity == VERBOSITY_TABLE)
    {   sprintf(tn, "%04X %02X", iar, opcode);

        if (table_size_2650[opcode] == 3)
        {   sprintf(ENDOF(tn), "%02X%02X ", OPERAND, memory[WRAPIAR(2)]);
        } elif (table_size_2650[opcode] == 2)
        {   sprintf(ENDOF(tn), "%02X   ", OPERAND); // or "%02X.. "
        } else
        {   // assert(table_size_2650[opcode] == 1);
            strcat(tn, "     "); // or ".... "
        }

        if ((opcode & 0x1F) >= 0x0C && (opcode & 0x1F) <= 0x0F && (OPERAND & 0x60)) // indexed absolute non-branch
        {   if   (opcode <= 0x0F) strcat(tn, "LOD");
            elif (opcode <= 0x2F) strcat(tn, "EOR");
            elif (opcode <= 0x4F) strcat(tn, "AND");
            elif (opcode <= 0x6F) strcat(tn, "IOR");
            elif (opcode <= 0x8F) strcat(tn, "ADD");
            elif (opcode <= 0xAF) strcat(tn, "SUB");
            elif (opcode <= 0xCF) strcat(tn, "STR");
            else                  strcat(tn, "COM"); // $EC..$EF
            sprintf(ENDOF(tn), "A,r0 r%d", opcode & 3);
            switch (OPERAND & 0x60)
            {
            case  0x20: strcat(tn, "+");
            acase 0x40: strcat(tn, "-");
            adefault:   strcat(tn, ".");
            }
        } else
        {   sprintf(ENDOF(tn), "%-7s    ", opcodes[style][opcode].name); // or "%-7s ..."
        }

        if     ((opcode & 0x1F) >= 0x1C) // absolute branch
        {   BRA_EA_TRACE(TRUE);
        } elif ((opcode & 0x0F) >= 0x0C) // absolute non-branch
        {   ABS_EA_TRACE();
        } elif ((opcode & 0x0F) >= 0x08) // relative
        {   REL_EA_TRACE();
        }

        if ((opcode & 0x0F) >= 8 && (OPERAND & 0x80)) // indirect
        {   sprintf(ENDOF(tn), " *%04X", addr);
        } elif ((opcode & 0x1F) >= 0x1C) // absolute branch
        {   sprintf(ENDOF(tn), "  %04X", (unsigned int) tea);
        } elif ((opcode & 0x0F) >= 0x0C) // absolute non-branch
        {   sprintf(ENDOF(tn), "  %04X", addr);
        } elif ((opcode & 0x0F) >= 0x08) // relative
        {   sprintf(ENDOF(tn), "  %04X", (unsigned int) tea);
        } else
        {   strcat(tn, "      "); // or " ....."
        }

        if ((opcode & 0x1F) >= 0x0C && (opcode & 0x1F) <= 0x0F && (OPERAND & 0x60)) // indexed absolute (non-branch)
        {   sprintf(ENDOF(tn), "+%02X", r[rr]);
        } else
        {   strcat(tn, "   "); // or " .."
        }

        if ((opcode & 0x0F) >= 0x08)
        {   sprintf(ENDOF(tn), "=%04X", (unsigned int) tea);
        } else
        {   strcat(tn, "     "); // or " ...."
    }   }

    switch (opcode)
    {
    case 0x0:
    case 0x1:
    case 0x2:
    case 0x3:
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     A,%s"  , reg   );               sprintf(an, "A = %s;" , reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,r0" , reg   );               sprintf(an, "r0 = %s;", reg);
        acase STYLE_IEEE:     sprintf(mn, "MOV    .0,%s"   , reg   );               sprintf(an, ".0 = %s;", reg);
        adefault:             sprintf(mn, "LODZ    %s"     , reg   );               sprintf(an, "r0 = %s;", reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x4:
    case 0x5:
    case 0x6:
    case 0x7:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,#%s", reg, v);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     #%s,%s", v, reg);
        acase STYLE_IEEE:     sprintf(mn, "LD     %s,#%s"  , reg, v);
        adefault:             sprintf(mn, "LODI,%s %s"     , reg, v);
        }
                                                                                           sprintf(an, "%s = %s", reg, v_pse);
                                                                                           if (ISQWERTY)
                                                                                           {   sprintf(ENDOF(an), " [%s];", asciiname_short[OPERAND]);
                                                                                           } elif (machine == INTERTON)
                                                                                           {   strcat(an, ";");
                                                                                           } else
                                                                                           {   sprintf(ENDOF(an), " ['%c'];", guestchar(OPERAND));
                                                                                           }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x08:
    case 0x09:
    case 0x0A:
    case 0x0B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,%s", addressstring, reg);
        acase STYLE_IEEE:     sprintf(mn, "LD     %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "LODR,%s %s"    , reg, addressstring);
        }
                                                                                           sprintf(an, "%s = *(%s);", reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x0C:
    case 0x0D:
    case 0x0E:
    case 0x0F:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,%s", addressstring, reg);
        acase STYLE_IEEE:     sprintf(mn, "LD     %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "LODA,%s %s"    , reg, addressstring);
        }
                                                                                           sprintf(an, "%s = *(%s);", reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x10:
        if (supercpu)
        {   BRA_EA_TRACE(TRUE);
            switch (style)
            {
            case  STYLE_OLDCALM: sprintf(mn, "LOAD     L,%s", addressstring);       sprintf(an, "L = *(%s);"  , pseudostring);
            acase STYLE_NEWCALM: sprintf(mn, "MOVE     %s,PSL", addressstring);     sprintf(an, "PSL = *(%s);", pseudostring);
            acase STYLE_IEEE:    sprintf(mn, "LD     .L,%s" , addressstring);       sprintf(an, ".L = *(%s);" , pseudostring);
            adefault:            sprintf(mn, "LDPL    %s"   , addressstring);       sprintf(an, "PSL = *(%s);", pseudostring);
            }

            if (!disassembling)
            {   switch (memory[tea] & 0xC0)
                {
                case  0xC0: strcat(en, ";CC (Condition Code) is now UN (%11)!\n");
                acase 0x80: strcat(en, ";CC (Condition Code) is now LT (%10)\n");
                acase 0x40: strcat(en, ";CC (Condition Code) is now GT (%01)\n");
                acase 0x00: strcat(en, ";CC (Condition Code) is now EQ (%00)\n");
                }
                sprintf(ENDOF(en), ";%s %s (%s) bit\n",                   (memory[tea] & 0x20) ? "Set" : "Clear", flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style]);
                sprintf(ENDOF(en), ";%s %s (%s) bit (now %s..%s)",        (memory[tea] & 0x10) ? "Set" : "Clear", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style],
                                                                          (memory[tea] & 0x10) ?                  flagname[NAME_R4 ].shorter[style] : flagname[NAME_R1].shorter[style],
                                                                          (memory[tea] & 0x10) ?                  flagname[NAME_R6 ].shorter[style] : flagname[NAME_R3].shorter[style]);
                sprintf(ENDOF(en), ";%s %s (%s) bit\n",                   (memory[tea] &  0x8) ? "Set" : "Clear", flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style]);
                sprintf(ENDOF(en), ";%s %s (%s) bit\n",                   (memory[tea] &  0x4) ? "Set" : "Clear", flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style]);
                sprintf(ENDOF(en), ";%s %s (%s) bit (now %ssigned)\n",    (memory[tea] &  0x2) ? "Set" : "Clear", flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style],
                                                                          (memory[tea] &  0x2) ? "un"  : "");
                sprintf(ENDOF(en), ";%s %s (%s) bit\n",                   (memory[tea] &  0x1) ? "Set" : "Clear", flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style]);
        }   }
        else
        {   switch (style)
            {
            case  STYLE_OLDCALM:
            case  STYLE_NEWCALM: sprintf(mn, "DB       16'%02X", opcode);
            acase STYLE_IEEE:    sprintf(mn, "DATA   $%02X"    , opcode);
            adefault:            sprintf(mn, "DB      $%02X"   , opcode);
            }                                                                              strcpy( an, "?");
        }
        ccmode = CCMODE_UNDEFINED;
    acase 0x11:
        if (supercpu)
        {   BRA_EA_TRACE(TRUE);
            switch (style)
            {
            case  STYLE_OLDCALM: sprintf(mn, "LOAD     %s,L", addressstring);       sprintf(an, "*(%s) = L;"  , pseudostring);
            acase STYLE_NEWCALM: sprintf(mn, "MOVE     PSL,%s", addressstring);     sprintf(an, "*(%s) = PSL;", pseudostring);
            acase STYLE_IEEE:    sprintf(mn, "ST     .L,%s" , addressstring);       sprintf(an, "*(%s) = .L;" , pseudostring);
            adefault:            sprintf(mn, "STPL    %s"   , addressstring);       sprintf(an, "*(%s) = PSL;", pseudostring);
            }

            if (!disassembling)
            {   switch (psl & 0xC0)
                {
                case  0xC0: strcat(en, ";CC (Condition Code) is UN (%11)!\n");
                acase 0x80: strcat(en, ";CC (Condition Code) is LT\n");
                acase 0x40: strcat(en, ";CC (Condition Code) is GT\n");
                acase 0x00: strcat(en, ";CC (Condition Code) is EQ\n");
                }
                sprintf(    ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style], (psl & 0x20) ? "set"            : "clear"         );
                sprintf(    ENDOF(en), ";%s (%s) bit is %s (%s..%s)\n", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style], (psl & 0x10) ? "set"            : "clear"         ,
                                                                        (psl & 0x10) ? flagname[NAME_R4].shorter[style] : flagname[NAME_R1].shorter[style],
                                                                        (psl & 0x10) ? flagname[NAME_R6].shorter[style] : flagname[NAME_R3].shorter[style]);
                sprintf(    ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style], (psl &  0x8) ? "set"            : "clear"         );
                sprintf(    ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style], (psl &  0x4) ? "set"            : "clear"         );
                sprintf(    ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style], (psl &  0x2) ? "set (unsigned)" : "clear (signed)");
                sprintf(    ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style], (psl &  0x1) ? "set"            : "clear"         );
        }   }
        else
        {   switch (style)
            {
            case  STYLE_OLDCALM:
            case  STYLE_NEWCALM: sprintf(mn, "DB       16'%02X", opcode);
            acase STYLE_IEEE:    sprintf(mn, "DATA   $%02X"    , opcode);
            adefault:            sprintf(mn, "DB      $%02X"   , opcode);
            }                                                                              strcpy( an, "?");
        }
        ccmode = CCMODE_UNDEFINED;
    acase 0x12:
        switch (style)
        {
        case  STYLE_OLDCALM: strcpy(mn, "LOAD     A,U");                                   strcpy(an, "A = U;");
        acase STYLE_NEWCALM: strcpy(mn, "MOVE     PSU,r0");                                strcpy(an, "r0 = PSU;");
        acase STYLE_IEEE:    strcpy(mn, "MOV    .0,.U");                                   strcpy(an, ".0 = .U;");
        adefault:            strcpy(mn, "SPSU"); /* or "SPSU    r0" */                     strcpy(an, "r0 = PSU;");
        }

        if (!disassembling)
        {   sprintf(    ENDOF(en), ";%s (%s) bit is %s\n", flagname[NAME_S ].shorter[style], flagname[NAME_S ].longer[style], (psu & 0x80) ? "set"             : "clear"              );
            sprintf(    ENDOF(en), ";%s (%s) bit is %s\n", flagname[NAME_F ].shorter[style], flagname[NAME_F ].longer[style], (psu & 0x40) ? "set"             : "clear"              );
            sprintf(    ENDOF(en), ";%s (%s) bit is %s\n", flagname[NAME_II].shorter[style], flagname[NAME_II].longer[style], (psu & 0x20) ? "set (inhibited)" : "clear (uninhibited)");
            if (supercpu)
            {   sprintf(ENDOF(en), ";User Flag #1 is %s\n", (psu & 0x10) ? "set" : "clear");
                sprintf(ENDOF(en), ";User Flag #2 is %s\n", (psu &  0x8) ? "set" : "clear");
            }
            sprintf(    ENDOF(en), ";%s (%s) is %d\n",     flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style], (int) (psu & 0x7));
        }
        ccmode = CCMODE_ARITHMETIC; // arguably
    acase 0x13:
        switch (style)
        {
        case  STYLE_OLDCALM: strcpy(mn, "LOAD     A,L");                                   strcpy(an, "A = L;");
        acase STYLE_NEWCALM: strcpy(mn, "MOVE     PSL,r0");                                strcpy(an, "r0 = PSL;");
        acase STYLE_IEEE:    strcpy(mn, "MOV    .0,.L");                                   strcpy(an, ".0 = .L;");
        adefault:            strcpy(mn, "SPSL"); /* or "SPSL    r0" */                     strcpy(an, "r0 = PSL;");
        }

        if (!disassembling)
        {   switch (psl & 0xC0)
            {
            case  0xC0: strcat(en, ";CC (Condition Code) is UN (%11)!\n");
            acase 0x80: strcat(en, ";CC (Condition Code) is LT\n");
            acase 0x40: strcat(en, ";CC (Condition Code) is GT\n");
            acase 0x00: strcat(en, ";CC (Condition Code) is EQ\n");
            }
            sprintf(ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style], (psl & 0x20) ? "set"             : "clear"         );
            sprintf(ENDOF(en), ";%s (%s) bit is %s (%s..%s)\n", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style], (psl & 0x10) ? "set"             : "clear"         ,
                                                                (psl & 0x10) ? flagname[NAME_R4].shorter[style] : flagname[NAME_R1].shorter[style],
                                                                (psl & 0x10) ? flagname[NAME_R6].shorter[style] : flagname[NAME_R3].shorter[style]);
            sprintf(ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style], (psl &  0x8) ? "set"             : "clear"         );
            sprintf(ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style], (psl &  0x4) ? "set"             : "clear"         );
            sprintf(ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style], (psl &  0x2) ? "set (unsigned)"  : "clear (signed)");
            sprintf(ENDOF(en), ";%s (%s) bit is %s\n",          flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style], (psl &  0x1) ? "set"             : "clear"         );
        }
        ccmode = CCMODE_ARITHMETIC; // arguably
    acase 0x14:
        switch (style)
        {
        case STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn, "RET,AO");
            } else
            {   sprintf(mn, "RET%s", ccstring[style][BRANCHCODE]);
            }
        acase STYLE_NEWCALM:
        case STYLE_IEEE:
            sprintf(mn, "RET%s"  , ccstring[style][BRANCHCODE]);
        adefault:
            sprintf(mn, "RETC,%s", ccstring[style][BRANCHCODE]);
        }
                                                                                       sprintf(an, "%sreturn;", cctrue[style][BRANCHCODE]);
    acase 0x15:
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
        case STYLE_IEEE:
            sprintf(mn, "RET%s"  , ccstring[style][BRANCHCODE]);
        adefault:
            sprintf(mn, "RETC,%s", ccstring[style][BRANCHCODE]);
        }
                                                                                       sprintf(an, "%sreturn;", cctrue[style][BRANCHCODE]);
    acase 0x16:
        switch (style)
        {
        case STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn, "RET,NO");
            } else
            {   sprintf(mn, "RET%s"  , ccstring[style][BRANCHCODE]);
            }
        acase STYLE_NEWCALM:
        case STYLE_IEEE:
            sprintf(mn, "RET%s"  , ccstring[style][BRANCHCODE]);
        adefault:
            sprintf(mn, "RETC,%s", ccstring[style][BRANCHCODE]);
        }
                                                                                       sprintf(an, "%sreturn;", cctrue[style][BRANCHCODE]);
    acase 0x17:
        if (style == STYLE_SIGNETICS1)
        {   strcpy(mn, "RETC,un");
        } else
        {   strcpy(mn, "RET");
        }
                                                                                       strcpy(an, "return;");
    acase 0x18:
        REL_EA_TRACE();
        switch (style)
        {
        acase STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTR,eq ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTR,eq ");
            acase CCMODE_COMPARE:    strcpy(mn, "BER     "); // Branch if Equal, Relative
            acase CCMODE_ARITHMETIC: strcpy(mn, "BZR     "); // Branch if Zero, Relative
            acase CCMODE_TEST:       strcpy(mn, "BOR     "); // Branch if Ones, Relative
            }
        acase STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn,                      "JUMP,AO  ");
            } else
            {   strcpy(mn,                      "JUMP,EQ  ");
            }
        acase STYLE_NEWCALM:
            strcpy(mn,                          "JUMP,EQ  ");
        acase STYLE_IEEE:
            strcpy(mn,                          "BEQ    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x19:
        REL_EA_TRACE();
        switch (style)
        {
        acase STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTR,gt ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTR,gt ");
            acase CCMODE_COMPARE:    strcpy(mn, "BHR     "); // Branch if Higher, Relative
            acase CCMODE_ARITHMETIC: strcpy(mn, "BPR     "); // Branch if Positive, Relative
            acase CCMODE_TEST:       strcpy(mn, "BCTR,gt "); // we should warn the user about this!
            }
        acase STYLE_OLDCALM:
        case STYLE_NEWCALM:
            strcpy(mn,                          "JUMP,GT  ");
        acase STYLE_IEEE:
            strcpy(mn,                          "BGT    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x1A:
        REL_EA_TRACE();
        switch (style)
        {
        acase STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTR,lt ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTR,lt ");
            acase CCMODE_COMPARE:    strcpy(mn, "BLR     "); // Branch if Lower, Relative
            acase CCMODE_ARITHMETIC: strcpy(mn, "BMR     "); // Branch if Minus, Relative
            acase CCMODE_TEST:       strcpy(mn, "BMR     "); // Branch if Mixed, Relative
            }
        acase STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn,                      "JUMP,NO  ");
            } else
            {   strcpy(mn,                      "JUMP,LT  ");
            }
        acase STYLE_NEWCALM:
            {   strcpy(mn,                      "JUMP,LT  ");
            }
        acase STYLE_IEEE:
            strcpy(mn,                          "BLT    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x1B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_SIGNETICS1:      strcpy(mn, "BCTR,un ");
        acase STYLE_SIGNETICS2:      strcpy(mn, "BR      ");
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         strcpy(mn, "JUMP     ");
        acase STYLE_IEEE:            strcpy(mn, "BR     ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "goto %s;", pseudostring);
    acase 0x1C:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTA,eq ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTA,eq ");
            acase CCMODE_COMPARE:    strcpy(mn, "BEA     "); // Branch if Equal, Absolute
            acase CCMODE_ARITHMETIC: strcpy(mn, "BZA     "); // Branch if Zero, Absolute
            acase CCMODE_TEST:       strcpy(mn, "BOA     "); // Branch if Ones, Absolute
            }
        acase STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn,                      "JUMP,AO  ");
            } else
            {   strcpy(mn,                      "JUMP,EQ  ");
            }
        acase STYLE_NEWCALM:
            strcpy(mn,                          "JUMP,EQ  ");
        acase STYLE_IEEE:
            strcpy(mn,                          "BEQ    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x1D:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTA,gt ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTA,gt ");
            acase CCMODE_COMPARE:    strcpy(mn, "BHA     "); // Branch if Higher, Absolute
            acase CCMODE_ARITHMETIC: strcpy(mn, "BPA     "); // Branch if Positive, Absolute
            acase CCMODE_TEST:       strcpy(mn, "BCTA,gt "); // we should warn the user about this!
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:
            strcpy(mn,                          "JUMP,GT  ");
        acase STYLE_IEEE:
            strcpy(mn,                          "BGT    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x1E:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case STYLE_SIGNETICS1:
            strcpy(mn,                          "BCTA,lt ");
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  strcpy(mn, "BCTA,lt ");
            acase CCMODE_COMPARE:    strcpy(mn, "BLA     "); // Branch if Lower, Absolute
            acase CCMODE_ARITHMETIC: strcpy(mn, "BMA     "); // Branch if Minus, Absolute
            acase CCMODE_TEST:       strcpy(mn, "BMA     "); // Branch if Mixed, Absolute
            }
        acase STYLE_OLDCALM:
            if (ccmode == CCMODE_TEST)
            {   strcpy(mn,                      "JUMP,NO  ");
            } else
            {   strcpy(mn,                      "JUMP,LT  ");
            }
        acase STYLE_NEWCALM:
            strcpy(mn,                          "JUMP,LT  ");
        acase STYLE_IEEE:
            strcpy(mn,                          "BLT    ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "%sgoto %s;", cctrue[style][BRANCHCODE], pseudostring);
    acase 0x1F:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_SIGNETICS1:      strcpy(mn, "BCTA,un ");
        acase STYLE_SIGNETICS2:      strcpy(mn, "BA      ");
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         strcpy(mn, "JUMP     ");
        acase STYLE_IEEE:            strcpy(mn, "BR     ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "goto %s;", pseudostring);
    acase 0x20:
        switch (style)
        {
        case  STYLE_OLDCALM: strcpy( mn, "CLR      A"          );               strcpy( an, "A = 0;" );
        acase STYLE_NEWCALM: strcpy( mn, "CLR      r0"         );               strcpy( an, "r0 = 0;");
        acase STYLE_IEEE:    strcpy( mn, "CLR    .0"           );               strcpy( an, ".0 = 0;");
        adefault:            strcpy( mn, "EORZ    r0"          );               strcpy( an, "r0 = 0;");
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x21:
    case 0x22:
    case 0x23:
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "XOR      A,%s"  , reg);               sprintf(an, "A ^= %s;" , reg);
        acase STYLE_NEWCALM: sprintf(mn, "XOR      %s,r0" , reg);               sprintf(an, "r0 ^= %s;", reg);
        acase STYLE_IEEE:    sprintf(mn, "XOR    .0,%s"   , reg);               sprintf(an, ".0 ^= %s;", reg);
        adefault:            sprintf(mn, "EORZ    %s"     , reg);               sprintf(an, "r0 ^= %s;", reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:
                      if (OPERAND == 0xFF)
                          sprintf(mn, "NOT      %s"    , reg);
                      else
                          sprintf(mn, "XOR      %s,#%s", reg, v);
        acase STYLE_NEWCALM:
                      if (OPERAND == 0xFF)
                          sprintf(mn, "NOT      %s"    , reg);
                      else
                          sprintf(mn, "XOR      #%s,%s", v, reg);
        acase STYLE_IEEE:
                      if (OPERAND == 0xFF)
                          sprintf(mn, "NOT    %s"      , reg);
                      else
                          sprintf(mn, "XOR    %s,#%s"  , reg, v);
        adefault:         sprintf(mn, "EORI,%s %s"     , reg, v);
        }                                                                              sprintf(an, "%s ^= %s;"   , reg, v_pse);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "XOR      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "XOR      %s,%s", addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "XOR    %s,#%s" , reg, addressstring);
        adefault:            sprintf(mn, "EORR,%s %s"    , reg, addressstring);
        }                                                                              sprintf(an, "%s ^= *(%s);", reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "XOR      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "XOR      %s,%s", addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "XOR    %s,%s"  , reg, addressstring);
        adefault:            sprintf(mn, "EORA,%s %s"    , reg, addressstring);
        }                                                                              sprintf(an, "%s ^= *(%s);", reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "LOAD     %s,$CTRL", reg);
        acase STYLE_NEWCALM: sprintf(mn, "MOVE     $CTRL,%s", reg);
        acase STYLE_IEEE:    sprintf(mn, "IN     %s,CTRL"   , reg);
        adefault:            sprintf(mn, "REDC,%s"          , reg);
        }
                                                                                       sprintf(an, "%s = IOPORT(CTRL);" , reg);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x34:
        switch (style)
        {
        case  STYLE_OLDCALM: if (ccmode == CCMODE_TEST)
                             {   strcpy(mn, "RETION,AO");
                             } else
                             {   sprintf(mn, "RETION%s", ccstring[style][BRANCHCODE]);
                             }                                                            sprintf(an, "%s{ U &= ~U_IOF; return; }"    , cctrue[style][BRANCHCODE]);
        acase STYLE_NEWCALM: sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_IOF; return; }", cctrue[style][BRANCHCODE]);
        acase STYLE_IEEE:    sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ .U &= ~.U_II; return; }"   , cctrue[style][BRANCHCODE]);
        adefault:            sprintf(mn, "RETE,%s" , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_II; return; }" , cctrue[style][BRANCHCODE]);
        }
    acase 0x35:
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "RETION%s", ccstring[style][BRANCHCODE]); sprintf(an, "%s{ U &= ~U_IOF; return; }"   ,  cctrue[style][BRANCHCODE]);
        acase STYLE_NEWCALM: sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_IOF; return; }", cctrue[style][BRANCHCODE]);
        acase STYLE_IEEE:    sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ .U &= ~.U_II; return; }"  ,  cctrue[style][BRANCHCODE]);
        adefault:            sprintf(mn, "RETE,%s" , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_II; return; }",  cctrue[style][BRANCHCODE]);
        }
    acase 0x36:
        switch (style)
        {
        case  STYLE_OLDCALM: if (ccmode == CCMODE_TEST)
                             {   strcpy(mn, "RETION,NO");
                             } else
                             {   sprintf(mn, "RETION%s", ccstring[style][BRANCHCODE]);
                             }                                                            sprintf(an, "%s{ U &= ~U_IOF; return; }"    , cctrue[style][BRANCHCODE]);
        acase STYLE_NEWCALM: sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_IOF; return; }", cctrue[style][BRANCHCODE]);
        acase STYLE_IEEE:    sprintf(mn, "RETI%s"  , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ .U &= ~.U_II; return; }"   , cctrue[style][BRANCHCODE]);
        adefault:            sprintf(mn, "RETE,%s" , ccstring[style][BRANCHCODE]); sprintf(an, "%s{ PSU &= ~PSU_II; return; }" , cctrue[style][BRANCHCODE]);
        }
    acase 0x37:
        switch (style)
        {
        case  STYLE_OLDCALM: strcpy( mn , "RETION"                );               strcpy( an, "U &= ~U_IOF; return;"    );
        acase STYLE_NEWCALM: strcpy( mn , "RETI"                  );               strcpy( an, "PSU &= ~PSU_IOF; return;");
        acase STYLE_IEEE:    strcpy( mn , "RETI"                  );               strcpy( an, ".U &= ~.U_II; return;"   );
        adefault:            strcpy( mn , "RETE,un"               );               strcpy( an, "PSU &= ~PSU_II; return;" );
        }
    acase 0x38:
    case 0x39:
    case 0x3A:
        REL_EA_TRACE();
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
        case STYLE_IEEE:  sprintf(mn, "CALL%s %s" , ccstring[style][BRANCHCODE], addressstring);
        adefault:         sprintf(mn, "BSTR,%s %s", ccstring[style][BRANCHCODE], addressstring);
        }
                                                                                       sprintf(an, "%sgosub %s;"    , cctrue[style][BRANCHCODE], pseudostring);
    acase 0x3B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_SIGNETICS1: strcpy( mn , "BSTR,un ");
        acase STYLE_SIGNETICS2: strcpy( mn , "BSR     ");
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:    strcpy( mn , "CALL     ");
        acase STYLE_IEEE:       strcpy( mn , "CALL   ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "gosub %s;"      , pseudostring);
    acase 0x3C:
    case 0x3D:
    case 0x3E:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
        case STYLE_IEEE:  sprintf(mn, "CALL%s %s" , ccstring[style][BRANCHCODE], addressstring);
        adefault:         sprintf(mn, "BSTA,%s %s", ccstring[style][BRANCHCODE], addressstring);
        }
                                                                                       sprintf(an, "%sgosub %s;"    , cctrue[style][BRANCHCODE], pseudostring);
    acase 0x3F:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_SIGNETICS1:  strcpy( mn, "BSTA,un ");
        acase STYLE_SIGNETICS2:  strcpy( mn, "BSA     ");
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:     strcpy( mn, "CALL     ");
        acase STYLE_IEEE:        strcpy( mn, "CALL   ");
        }
        strcat(mn, addressstring);
                                                                                       sprintf(an, "gosub %s;"      , pseudostring);
    acase 0x40:
        if (style == STYLE_OLDCALM || style == STYLE_NEWCALM)
                                 strcpy( mn, "WAIT");
        else                     strcpy( mn, "HALT");
                                                                                       strcpy( an, "for (;;);");
    acase 0x41:
    case 0x42:
    case 0x43:
        switch (style)
        {
        case  STYLE_OLDCALM:     sprintf(mn, "AND      A,%s", reg);                    sprintf(an, "A &= %s;"       , reg);
        acase STYLE_NEWCALM:     sprintf(mn, "AND      %s,r0", reg);                   sprintf(an, "r0 &= %s;"      , reg);
        acase STYLE_IEEE:        sprintf(mn, "AND    .0,%s" , reg);                    sprintf(an, ".0 &= %s;"      , reg);
        adefault:                sprintf(mn, "ANDZ    %s"   , reg);                    sprintf(an, "r0 &= %s;"      , reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:     sprintf(mn, "AND      %s,#%s", reg, v);
        acase STYLE_NEWCALM:     sprintf(mn, "AND      #%s,%s", v, reg);
        acase STYLE_IEEE:        sprintf(mn, "AND    %s,#%s"  , reg, v);
        adefault:                sprintf(mn, "ANDI,%s %s"     , reg, v);
        }
                                                                                       sprintf(an, "%s &= %s;"      , reg, v_pse);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "AND      %s,%s" , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "AND      %s,%s" , addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "AND    %s,%s"   , reg, addressstring);
        adefault:            sprintf(mn, "ANDR,%s %s"     , reg, addressstring);
        }
                                                                                       sprintf(an, "%s &= *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "AND      %s,%s" , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "AND      %s,%s" , addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "AND    %s,%s"   , reg, addressstring);
        adefault:            sprintf(mn, "ANDA,%s %s"     , reg, addressstring);
        }
                                                                                       sprintf(an, "%s &= *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x50:
    case 0x51:
    case 0x52:
    case 0x53:
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            if (psl & PSL_WC)
            {   if (psl & PSL_C)
                {         sprintf(mn, "RRC      %s", reg);
                } else
                {         sprintf(mn, "SR       %s", reg);
            }   }
            else
            {             sprintf(mn, "RR       %s", reg);
            }
        acase STYLE_IEEE:
            if (psl & PSL_WC)
            {   if (psl & PSL_C)
                {         sprintf(mn, "RORC   %s"  , reg);
                } else
                {         sprintf(mn, "SHR    %s"  , reg);
            }   }
            else
            {             sprintf(mn, "ROR    %s"  , reg);
            }
        adefault:
                          sprintf(mn, "RRR,%s"     , reg);
        }
                                                                                       sprintf(an, "%s >>= 1;"      , reg); // only an approximation
        ccmode = CCMODE_ARITHMETIC;
    acase 0x54:
    case 0x55:
    case 0x56:
    case 0x57:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "LOAD     %s,$%s", reg, v);
        acase STYLE_NEWCALM: sprintf(mn, "MOVE     $%s,%s", v, reg);
        acase STYLE_IEEE:    sprintf(mn, "IN     %s,%s"   , reg, v);
        adefault:            sprintf(mn, "REDE,%s %s"     , reg, v);
        }
                                                                                       sprintf(an, "%s = IOPORT(%s);", reg, v_pse);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x58:
    case 0x59:
    case 0x5A:
    case 0x5B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "JUMP,%sNE %s"  , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "JUMP,NE  %s,%s", reg, addressstring);
        acase STYLE_IEEE:    sprintf(mn, "BNZ    %s,%s"  , reg, addressstring);
        adefault:            sprintf(mn, "BRNR,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "if (%s != 0) goto %s;", reg, pseudostring);
    acase 0x5C:
    case 0x5D:
    case 0x5E:
    case 0x5F:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "JUMP,%sNE %s"  , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "JUMP,NE  %s,%s", reg, addressstring);
        acase STYLE_IEEE:    sprintf(mn, "BNZ    %s,%s"  , reg, addressstring);
        adefault:            sprintf(mn, "BRNA,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "if (%s != 0) goto %s;", reg, pseudostring);
    acase 0x60:
    case 0x61:
    case 0x62:
    case 0x63:
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "OR       A,%s" , reg);                       sprintf(an, "A |= %s;"       , reg);
        acase STYLE_NEWCALM: sprintf(mn, "OR       %s,r0", reg);                       sprintf(an, "r0 |= %s;"      , reg);
        acase STYLE_IEEE:    sprintf(mn, "OR     .0,%s"  , reg);                       sprintf(an, ".0 |= %s;"      , reg);
        adefault:            sprintf(mn, "IORZ    %s"    , reg);                       sprintf(an, "r0 |= %s;"      , reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x64:
    case 0x65:
    case 0x66:
    case 0x67:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "OR       %s,#%s", reg, v);
        acase STYLE_NEWCALM: sprintf(mn, "OR       #%s,%s", v, reg);
        acase STYLE_IEEE:    sprintf(mn, "OR     %s,#%s"  , reg, v);
        adefault:            sprintf(mn, "IORI,%s %s"     , reg, v);
        }                                                                              sprintf(an, "%s |= %s;"      , reg, v_pse);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x68:
    case 0x69:
    case 0x6A:
    case 0x6B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "OR       %s,%s" , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "OR       %s,%s" , addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "OR     %s,%s"   , reg, addressstring);
        adefault:            sprintf(mn, "IORR,%s %s"     , reg, addressstring);
        }                                                                              sprintf(an, "%s |= *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x6C:
    case 0x6D:
    case 0x6E:
    case 0x6F:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "OR       %s,%s" , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "OR       %s,%s" , addressstring, reg);
        acase STYLE_IEEE:    sprintf(mn, "OR     %s,%s"   , reg, addressstring);
        adefault:            sprintf(mn, "IORA,%s %s"     , reg, addressstring);
        }                                                                              sprintf(an, "%s |= *(%s);", reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x70:
    case 0x71:
    case 0x72:
    case 0x73:
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "LOAD     %s,$DATA", reg);
        acase STYLE_NEWCALM: sprintf(mn, "MOVE     $DATA,%s", reg);
        acase STYLE_IEEE:    sprintf(mn, "IN     %s,DATA"   , reg);
        adefault:            sprintf(mn, "REDD,%s"          , reg);
        }                                                                              sprintf(an, "%s = IOPORT(DATA);", reg);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x74:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case   STYLE_OLDCALM:
        case   STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x07:  strcpy(       mn , "CLR      STACK");
            acase 0x20:  strcpy(       mn , "CLR      IOF"); // or just ION
            acase 0x40:  strcpy(       mn , "CLR      OUTPUT");
            acase 0x80:  strcpy(       mn , "CLR      INPUT");
            adefault:    if (style == STYLE_OLDCALM)
                         {   sprintf(mn, "BIC      U,#%s", v);
                         } else
                         {   sprintf(mn, "BIC      #%s,PSU", v);
            }            }
            if (style == STYLE_OLDCALM)
            {   if (supercpu)                                                          sprintf(an, "U &= ~(%s & %%01111111);", v_pse);
                else                                                                   sprintf(an, "U &= ~(%s & %%01100111);", v_pse);
            } else
            {   if (supercpu)                                                          sprintf(an, "PSU &= ~(%s & %%01111111);", v_pse);
                else                                                                   sprintf(an, "PSU &= ~(%s & %%01100111);", v_pse);
            }
        acase STYLE_IEEE:
            switch (OPERAND)
            {
            case 0x20:   strcpy(       mn , "EI");
            adefault:    sprintf(mn, "AND    .U,#$FF-%s", v);
            }
            if (supercpu)                                                              sprintf(an, ".U &= ~(%s & %%01111111);", v_pse);
            else                                                                       sprintf(an, ".U &= ~(%s & %%01100111);", v_pse);
        adefault:
                         strcpy(       mn , "CPSU    ");
            if ((OPERAND & 0x1F) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x80) == 0x80) {                               strcat(mn, "S"  ); started = TRUE; }
                if ((OPERAND & 0x40) == 0x40) { if (started) strcat(mn, "+"); strcat(mn, "F"  ); started = TRUE; }
                if ((OPERAND & 0x20) == 0x20) { if (started) strcat(mn, "+"); strcat(mn, "II" );                 }
            } else
            {   strcat(mn, v);
            }
            if (supercpu)                                                              sprintf(an, "PSU &= ~(%s & %%01111111);", v_pse);
            else                                                                       sprintf(an, "PSU &= ~(%s & %%01100111);", v_pse);
        }

        if (OPERAND & 0x40) sprintf(ENDOF(en), ";Clear %s (%s) bit\n",                    flagname[NAME_F ].shorter[style], flagname[NAME_F ].longer[style]);
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Clear %s (%s) bit (now disinhibited)\n", flagname[NAME_II].shorter[style], flagname[NAME_II].longer[style]);
        if (supercpu)
        {   if (OPERAND & 0x10) strcat(en, ";Clear User Flag #1\n");
            if (OPERAND &  0x8) strcat(en, ";Clear User Flag #2\n");
        }
        if (OPERAND &  0x7)
        {   if ((OPERAND & 0x7) == 0x7)
            {   sprintf(    ENDOF(en), ";Clear %s (%s) to 0!\n",          flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
            } else
            {   if ((OPERAND & 0x4) == 0x4)
                {   sprintf(ENDOF(en), ";Clear high bit of %s (%s)!\n",   flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
                }
                if ((OPERAND & 0x2) == 0x2)
                {   sprintf(ENDOF(en), ";Clear middle bit of %s (%s)!\n", flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
                }
                if ((OPERAND & 0x1) == 0x1)
                {   sprintf(ENDOF(en), ";Clear low bit of %s (%s)!\n",    flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
        }   }   }
    acase 0x75:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x01: strcpy(       mn , "CLR      CARRY"); // or just CLRC
            acase 0x02: strcpy(       mn , "CLR      LOGICOMP");
            acase 0x04: strcpy(       mn , "CLR      OVERFLOW"); // or just CLRV
            acase 0x08: strcpy(       mn , "CLR      WITHCARRY");
            acase 0x10: strcpy(       mn , "CLR      BANK"); // BANK1 is acceptable as a synonym of BANK
            acase 0x20: strcpy(       mn , "CLR      HALFCARRY");
            adefault:
                if (style == STYLE_OLDCALM)
                {       sprintf(mn, "BIC      L,#%s", v);
                } else
                {       sprintf(mn, "BIC      #%s,PSL", v);
            }   }
            if (style == STYLE_OLDCALM)
            {   if (OPERAND == 0xFF)                                                   strcpy( an, "L = 0;");
                else                                                                   sprintf(an, "L &= ~(%s);", v_pse);
            } else
            {   if (OPERAND == 0xFF)                                                   strcpy( an, "PSL = 0;");
                else                                                                   sprintf(an, "PSL &= ~(%s);", v_pse);
            }
        acase STYLE_IEEE:
            switch (OPERAND)
            {
            case  0x01: strcpy(       mn , "CLRC");
            acase 0x04: strcpy(       mn , "CLRV");
            adefault:   sprintf(mn, "AND    .L,#$FF-%s", v);
            }
            if (OPERAND == 0xFF)                                                       strcpy( an, ".L = 0;");
            else                                                                       sprintf(an, ".L &= ~(%s);", v_pse);
        adefault:
            strcpy(mn, "CPSL    ");
            if ((OPERAND & 0xC0) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x20) == 0x20) {                               strcat(mn, "IDC"); started = TRUE; }
                if ((OPERAND & 0x10) == 0x10) { if (started) strcat(mn, "+"); strcat(mn, "RS" ); started = TRUE; }
                if ((OPERAND & 0x08) == 0x08) { if (started) strcat(mn, "+"); strcat(mn, "WC" ); started = TRUE; }
                if ((OPERAND & 0x04) == 0x04) { if (started) strcat(mn, "+"); strcat(mn, "OVF"); started = TRUE; }
                if ((OPERAND & 0x02) == 0x02) { if (started) strcat(mn, "+"); strcat(mn, "COM"); started = TRUE; }
                if ((OPERAND & 0x01) == 0x01) { if (started) strcat(mn, "+"); strcat(mn, "C"  );                 }
            } else
            {   strcat(mn, v);
            }
            if (OPERAND == 0xFF)                                                       strcpy( an, "PSL = 0;");
            else                                                                       sprintf(an, "PSL &= ~(%s);", v_pse);
        }

        if (OPERAND & 0xC0)
        {   switch (OPERAND & 0xC0)
            {
            case 0xC0:
                strcat(en, ";Set CC (Condition Code) to EQ\n");
            acase 0x80:
                strcat(en, ";Clear high bit of CC (Condition Code)\n");
            acase 0x40:
                strcat(en, ";Clear low bit of CC (Condition Code)\n");
        }   }
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Clear %s (%s) bit\n",              flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style]);
        if (OPERAND & 0x10) sprintf(ENDOF(en), ";Clear %s (%s) bit (now %s..%s)\n", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style],
                                                                                    flagname[NAME_R1 ].shorter[style], flagname[NAME_R3].shorter[style]);
        if (OPERAND &  0x8) sprintf(ENDOF(en), ";Clear %s (%s) bit\n",              flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style]);
        if (OPERAND &  0x4) sprintf(ENDOF(en), ";Clear %s (%s) bit\n",              flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style]);
        if (OPERAND &  0x2) sprintf(ENDOF(en), ";Clear %s (%s) bit (now signed/arithmetic)\n", flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style]);
        if (OPERAND &  0x1) sprintf(ENDOF(en), ";Clear %s (%s) bit\n",              flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style]);

        ccmode = CCMODE_UNDEFINED;
    acase 0x76:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x20:   strcpy(       mn , "SET      IOF"); // or just IOF
            acase 0x40:   strcpy(       mn , "SET      OUTPUT");
            acase 0x80:   strcpy(       mn , "SET      INPUT");
            adefault:     if (style == STYLE_OLDCALM)
                          {    sprintf(mn, "OR       U,#%s", v);
                          } else
                          {    sprintf(mn, "OR       #%s,PSU", v);
            }             }
            if (style == STYLE_OLDCALM)
            {   if (supercpu)                                                          sprintf(an, "U |= %s & %%01111111;", v_pse);
                else                                                                   sprintf(an, "U |= %s & %%01100111;", v_pse);
            } else
            {   if (supercpu)                                                          sprintf(an, "PSU |= %s & %%01111111;", v_pse);
                else                                                                   sprintf(an, "PSU |= %s & %%01100111;", v_pse);
            }
        acase STYLE_IEEE:
            switch (OPERAND)
            {
            case 0x20:    strcpy(       mn , "DI");
            adefault:     sprintf(mn, "OR     .U,#%s", v);
            }
            if (supercpu)                                                              sprintf(an, "PSU |= %s & %%01111111;", v_pse);
            else                                                                       sprintf(an, "PSU |= %s & %%01100111;", v_pse);
        adefault:
                          strcpy(       mn, "PPSU    ");
            if ((OPERAND & 0x1F) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x80) == 0x80) {                               strcat(mn, "S"  ); started = TRUE; }
                if ((OPERAND & 0x40) == 0x40) { if (started) strcat(mn, "+"); strcat(mn, "F"  ); started = TRUE; }
                if ((OPERAND & 0x20) == 0x20) { if (started) strcat(mn, "+"); strcat(mn, "II" );                 }
            } else
            {   strcat(mn, v);
            }
            if (supercpu)                                                              sprintf(an, "PSU |= %s & %%01111111;", v_pse);
            else                                                                       sprintf(an, "PSU |= %s & %%01100111;", v_pse);
        }

        if (OPERAND & 0x40) sprintf(ENDOF(en), ";Set %s (%s) bit\n",                 flagname[NAME_F ].shorter[style], flagname[NAME_F ].longer[style]);
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Set %s (%s) bit (now inhibited)\n", flagname[NAME_II].shorter[style], flagname[NAME_II].longer[style]);
        if (supercpu)
        {   if (OPERAND & 0x10) strcat(en, ";Set User Flag #1\n");
            if (OPERAND &  0x8) strcat(en, ";Set User Flag #2\n");
        }
        if (OPERAND &  0x7)
        {   if ((OPERAND & 0x7) == 0x7)
            {   sprintf(ENDOF(en), ";Set %s (%s) to 7!\n",              flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]); // SP
            } else
            {   if ((OPERAND & 0x4) == 0x4)
                {   sprintf(ENDOF(en), ";Set high bit of %s (%s)!\n",   flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]); // SP
                }
                if ((OPERAND & 0x2) == 0x2)
                {   sprintf(ENDOF(en), ";Set middle bit of %s (%s)!\n", flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]); // SP
                }
                if ((OPERAND & 0x1) == 0x1)
                {   sprintf(ENDOF(en), ";Set low bit of %s (%s)!\n",    flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]); // SP
        }   }   }
    acase 0x77:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:
            switch (OPERAND)
            {
            case  0x01:   strcpy(       mn , "SET      CARRY"); // or just SETC
            acase 0x02:   strcpy(       mn , "SET      LOGICOMP");
            acase 0x04:   strcpy(       mn , "SET      OVERFLOW"); // or just SETV
            acase 0x08:   strcpy(       mn , "SET      WITHCARRY");
            acase 0x10:   strcpy(       mn , "SET      BANK"); // BANK1 is acceptable as a synonym of BANK
            acase 0x20:   strcpy(       mn , "SET      HALFCARRY");
            adefault:     sprintf(mn, "OR       L,#%s", v);
            }
            if (OPERAND == 0xFF)                                          strcpy( an, "L = $FF;");
            else                                                          sprintf(an, "L |= %s;" , v_pse);
        acase STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x01:   strcpy(       mn , "SET      CARRY"); // or just SETC
            acase 0x02:   strcpy(       mn , "SET      LOGICOMP");
            acase 0x04:   strcpy(       mn , "SET      OVERFLOW"); // or just SETV
            acase 0x08:   strcpy(       mn , "SET      WITHCARRY");
            acase 0x10:   strcpy(       mn , "SET      BANK"); // BANK1 is acceptable as a synonym of BANK
            acase 0x20:   strcpy(       mn , "SET      HALFCARRY");
            adefault:     sprintf(mn, "OR       #%s,PSL", v);
            }
            if (OPERAND == 0xFF)                                          strcpy( an, "PSL = $FF;");
            else                                                          sprintf(an, "PSL |= %s;" , v_pse);
        acase STYLE_IEEE:
            switch (OPERAND)
            {
            case  0x01:   strcpy(       mn , "SETC");
            acase 0x04:   strcpy(       mn , "SETV");
            adefault:     sprintf(mn, "OR     .L,#%s", v);
            }
            if (OPERAND == 0xFF)                                          strcpy( an, ".L = $FF;");
            else                                                          sprintf(an, ".L |= %s;" , v_pse);
        adefault:
                          strcpy(       mn , "PPSL    ");
            if ((OPERAND & 0xC0) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x20) == 0x20) {                               strcat(mn, "IDC"); started = TRUE; }
                if ((OPERAND & 0x10) == 0x10) { if (started) strcat(mn, "+"); strcat(mn, "RS" ); started = TRUE; }
                if ((OPERAND & 0x08) == 0x08) { if (started) strcat(mn, "+"); strcat(mn, "WC" ); started = TRUE; }
                if ((OPERAND & 0x04) == 0x04) { if (started) strcat(mn, "+"); strcat(mn, "OVF"); started = TRUE; }
                if ((OPERAND & 0x02) == 0x02) { if (started) strcat(mn, "+"); strcat(mn, "COM"); started = TRUE; }
                if ((OPERAND & 0x01) == 0x01) { if (started) strcat(mn, "+"); strcat(mn, "C"  );                 }
            } else
            {   strcat(mn, v);
            }
            if (OPERAND == 0xFF)                                          strcpy( an, "PSL = $FF;");
            else                                                          sprintf(an, "PSL |= %s;" , v_pse);
        }

        if (OPERAND & 0xC0)
        {   switch (OPERAND & 0xC0)
            {
            case 0xC0:
                strcat(en, ";Set CC (Condition Code) to UN (%11)!\n");
            acase 0x80:
                strcat(en, ";Set high bit of CC (Condition Code)\n");
            acase 0x40:
                strcat(en, ";Set low bit of CC (Condition Code)\n");
        }   }
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Set %s (%s) bit\n",                flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style]);
        if (OPERAND & 0x10) sprintf(ENDOF(en), ";Set %s (%s) bit (now %s..%s)\n",   flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style],
                                                                                    flagname[NAME_R4 ].shorter[style], flagname[NAME_R6].shorter[style]);
        if (OPERAND &  0x8) sprintf(ENDOF(en), ";Set %s (%s) bit\n",                flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style]);
        if (OPERAND &  0x4) sprintf(ENDOF(en), ";Set %s (%s) bit\n",                flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style]);
        if (OPERAND &  0x2) sprintf(ENDOF(en), ";Set %s (%s) bit (now unsigned/logical)\n", flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style]);
        if (OPERAND &  0x1) sprintf(ENDOF(en), ";Set %s (%s) bit\n",                flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style]);

        ccmode = CCMODE_UNDEFINED;
    acase 0x78:
    case 0x79:
    case 0x7A:
    case 0x7B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "CALL,%sNE %s"  , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "CALL,NE  %s,%s", reg, addressstring);
        acase STYLE_IEEE:    sprintf(mn, "CALLNZ %s,%s"  , reg, addressstring);
        adefault:            sprintf(mn, "BSNR,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "if (%s != 0) gosub %s;", reg, pseudostring);
    acase 0x7C:
    case 0x7D:
    case 0x7E:
    case 0x7F:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM: sprintf(mn, "CALL,%sNE %s"  , reg, addressstring);
        acase STYLE_NEWCALM: sprintf(mn, "CALL,NE  %s,%s", reg, addressstring);
        acase STYLE_IEEE:    sprintf(mn, "CALLNZ %s,%s"  , reg, addressstring);
        adefault:            sprintf(mn, "BSNA,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "if (%s != 0) gosub %s;", reg, pseudostring);
    acase 0x80:
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC) { strcpy( mn , "ADDC     A,A");                          strcpy( an, "A += A;");   }
            else              { strcpy( mn , "ADD      A,A");                          strcpy( an, "A *= 2;");   }
        acase STYLE_NEWCALM:
            if (psl & PSL_WC) { strcpy( mn , "ADDC     r0,r0");                        strcpy( an, "r0 += r0;"); }
            else              { strcpy( mn , "ADD      r0,r0");                        strcpy( an, "r0 *= 2;");  }
        acase STYLE_IEEE:
            if (psl & PSL_WC) { strcpy( mn , "ADC    .0,.0");                          strcpy( an, ".0 += .0;"); }
            else              { strcpy( mn , "ADD    .0,.0");                          strcpy( an, ".0 *= 2;");  }
        adefault:
                                strcpy( mn , "ADDZ    r0"  );
            if (psl & PSL_WC)                                                          strcpy( an, "r0 += r0;");
            else                                                                       strcpy( an, "r0 *= 2;");
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x81:
    case 0x82:
    case 0x83:
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     A,%s", reg);
            else              sprintf(mn, "ADD      A,%s", reg);
                                                                                       sprintf(an, "A += %s;"       , reg);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,r0", reg);
            else              sprintf(mn, "ADD      %s,r0", reg);
                                                                                       sprintf(an, "r0 += %s;"      , reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC) sprintf(mn, "ADDC   .0,%s" , reg);
            else              sprintf(mn, "ADD    .0,%s" , reg);
                                                                                       sprintf(an, ".0 += %s;"      , reg);
        adefault:
                              sprintf(mn, "ADDZ    %s"   , reg);                       sprintf(an, "r0 += %s;"      , reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case STYLE_OLDCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,#%s", reg, v);
            else              sprintf(mn, "ADD      %s,#%s", reg, v);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     #%s,%s", v, reg);
            else              sprintf(mn, "ADD      #%s,%s", v, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC) sprintf(mn, "ADDC   %s,#%s"  , reg, v);
            else              sprintf(mn, "ADD    %s,#%s"  , reg, v);
        adefault:
                              sprintf(mn, "ADDI,%s %s"     , reg, v);
        }
        if (OPERAND == 1 && !(psl & PSL_WC))                                           sprintf(an, "%s++;"          , reg);
        else                                                                           sprintf(an, "%s += %s;"      , reg, v_pse); // only an approximation
        ccmode = CCMODE_ARITHMETIC;
    acase 0x88:
    case 0x89:
    case 0x8A:
    case 0x8B:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,%s", reg, addressstring);
            else              sprintf(mn, "ADD      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,%s", addressstring, reg);
            else              sprintf(mn, "ADD      %s,%s", addressstring, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC) sprintf(mn, "ADDC   %s,%s"  , reg, addressstring);
            else              sprintf(mn, "ADD    %s,%s"  , reg, addressstring);
        adefault:
                              sprintf(mn, "ADDR,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "%s += *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x8C:
    case 0x8D:
    case 0x8E:
    case 0x8F:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,%s", reg, addressstring);
            else              sprintf(mn, "ADD      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC) sprintf(mn, "ADDC     %s,%s", addressstring, reg);
            else              sprintf(mn, "ADD      %s,%s", addressstring, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC) sprintf(mn, "ADDC   %s,%s"  , reg, addressstring);
            else              sprintf(mn, "ADD    %s,%s"  , reg, addressstring);
        adefault:
                              sprintf(mn, "ADDA,%s %s"    , reg, addressstring);
        }
                                                                                       sprintf(an, "%s += *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0x92:
        switch (style)
        {
        case STYLE_OLDCALM:
                              strcpy(       mn , "LOAD     U,A");
            if (supercpu)                                                              strcpy(an, "U &= %10000000; U |= (A & %01111111);");
            else                                                                       strcpy(an, "U &= %10000000; U |= (A & %01100111);");
        acase STYLE_NEWCALM:
                              strcpy(       mn , "MOVE     r0,PSU");
            if (supercpu)                                                              strcpy(an, "PSU &= %10000000; PSU |= (r0 & %01111111);");
            else                                                                       strcpy(an, "PSU &= %10000000; PSU |= (r0 & %01100111);");
        acase STYLE_IEEE:
                              strcpy(       mn , "MOV    .U,.0");
            if (supercpu)                                                              strcpy(an, ".U &= %10000000; .U |= (.0 & %01111111);");
            else                                                                       strcpy(an, ".U &= %10000000; .U |= (.0 & %01100111);");
        adefault:
                              strcpy(       mn , "LPSU"); // or "LPSU    r0"
            if (supercpu)                                                              strcpy(an, "PSU &= %10000000; PSU |= (r0 & %01111111);");
            else                                                                       strcpy(an, "PSU &= %10000000; PSU |= (r0 & %01100111);");
        }

        if (!disassembling)
        {   sprintf(ENDOF(en), ";%s %s (%s) bit\n",                   (r[0] & 0x40) ? "Set" : "Clear", flagname[NAME_F ].shorter[style], flagname[NAME_F ].longer[style]);
            sprintf(ENDOF(en), ";%s %s (%s) bit (now %sinhibited)\n", (r[0] & 0x20) ? "Set" : "Clear", flagname[NAME_II].shorter[style], flagname[NAME_II].longer[style], (r[0] & 0x20) ? "" : "dis");
            if (supercpu)
            {   if (r[0] & 0x10) strcat(en,   ";Set User Flag #1\n");
                else             strcat(en, ";Clear User Flag #1\n");
                if (r[0] &  0x8) strcat(en,   ";Set User Flag #2\n");
                else             strcat(en, ";Clear User Flag #2\n");
            }
            sprintf(ENDOF(en), ";Set %s (%s) to %d\n", flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style], (int) (r[0] & 0x7)); // SP
        }
    acase 0x93:
        switch (style)
        {
        case  STYLE_OLDCALM:  strcpy(       mn , "LOAD     L,A");                      strcpy(an, "L = A;"   );
        acase STYLE_NEWCALM:  strcpy(       mn , "MOVE     r0,PSL");                   strcpy(an, "PSL = r0;");
        acase STYLE_IEEE:     strcpy(       mn , "MOV    .L,.0");                      strcpy(an, ".L = .0;" );
        adefault:             strcpy(       mn , "LPSL"); /* or "LPSL    r0" */        strcpy(an, "PSL = r0;");
        }

        if (!disassembling)
        {   switch (r[0] & 0xC0)
            {
            case  0xC0: strcat(en, ";CC (Condition Code) is now UN (%11)!\n");
            acase 0x80: strcat(en, ";CC (Condition Code) is now LT (%10)\n");
            acase 0x40: strcat(en, ";CC (Condition Code) is now GT (%01)\n");
            acase 0x00: strcat(en, ";CC (Condition Code) is now EQ (%00)\n");
            }

            sprintf(ENDOF(en), ";%s %s (%s) bit\n",                (r[0] & 0x20) ? "Set" : "Clear", flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style]);
            sprintf(ENDOF(en), ";%s %s (%s) bit (now %s..%s)",     (r[0] & 0x10) ? "Set" : "Clear", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style],
                                                                   (r[0] & 0x10) ? flagname[NAME_R4].shorter[style] : flagname[NAME_R1].shorter[style],
                                                                   (r[0] & 0x10) ? flagname[NAME_R6].shorter[style] : flagname[NAME_R3].shorter[style]);
            sprintf(ENDOF(en), ";%s %s (%s) bit\n",                (r[0] &  0x8) ? "Set" : "Clear", flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style]);
            sprintf(ENDOF(en), ";%s %s (%s) bit\n",                (r[0] &  0x4) ? "Set" : "Clear", flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style]);
            sprintf(ENDOF(en), ";%s %s (%s) bit (now %ssigned)\n", (r[0] &  0x2) ? "Set" : "Clear", flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style], (r[0] &  0x2) ? "un" : "");
            sprintf(ENDOF(en), ";%s %s (%s) bit\n",                (r[0] &  0x1) ? "Set" : "Clear", flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style]);
        }

        ccmode = CCMODE_UNDEFINED;
    acase 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
        switch (style)
        {
        case  STYLE_OLDCALM:         sprintf(mn, "DA       %s", reg);
        acase STYLE_NEWCALM:         sprintf(mn, "DAA      %s", reg);
        acase STYLE_IEEE:            sprintf(mn, "ADJ    %s"  , reg);
        adefault:                    sprintf(mn, "DAR,%s"     , reg);
        }
                                                                                       sprintf(an, "%s = BCD(%s);", reg, reg);
        ccmode = CCMODE_UNDEFINED;
    acase 0x98:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFR,eq %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFR,eq %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNER    %s" , addressstring); // Branch if Not Equal, Relative
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNZR    %s" , addressstring); // Branch if Not Zero, Relative
            acase CCMODE_TEST:       sprintf(mn, "BCFR,eq %s" , addressstring);
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,NE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BNE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x99:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFR,gt %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFR,gt %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNHR    %s" , addressstring); // Branch if Not Higher, Relative
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNPR    %s" , addressstring); // Branch if Not Positive, Relative
            acase CCMODE_TEST:       sprintf(mn, "BCFR,gt %s" , addressstring); // we should warn the user about this!
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,LE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BLE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x9A:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFR,lt %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFR,lt %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNLR    %s" , addressstring); // Branch if Not Lower, Relative
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNMR    %s" , addressstring); // Branch if Not Minus, Relative
            acase CCMODE_TEST:       sprintf(mn, "BCFR,lt %s" , addressstring);
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,GE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BGE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x9B:
        ZERO_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP     %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BR     %s"  , addressstring);
        adefault:                    sprintf(mn, "ZBRR    %s" , addressstring); // or "ZBRR,un "
        }
                                                                                       sprintf(an, "goto %s;"  , pseudostring);
    acase 0x9C:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFA,eq %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFA,eq %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNEA    %s" , addressstring); // Branch if Not Equal, Absolute
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNZA    %s" , addressstring); // Branch if Not Zero, Absolute
            acase CCMODE_TEST:       sprintf(mn, "BCFA,eq %s" , addressstring);
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,NE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BNE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x9D:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFA,gt %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFA,gt %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNHA    %s" , addressstring); // Branch if Not Higher, Absolute
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNPA    %s" , addressstring); // Branch if Not Positive, Absolute
            acase CCMODE_TEST:       sprintf(mn, "BCFA,gt %s" , addressstring); // we should warn the user about this!
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,LE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BLE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x9E:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_SIGNETICS1:      sprintf(mn, "BCFA,lt %s" , addressstring);
        acase STYLE_SIGNETICS2:
            switch (ccmode)
            {
            case  CCMODE_UNDEFINED:  sprintf(mn, "BCFA,lt %s" , addressstring);
            acase CCMODE_COMPARE:    sprintf(mn, "BNLA    %s" , addressstring); // Branch if Not Lower, Absolute
            acase CCMODE_ARITHMETIC: sprintf(mn, "BNMA    %s" , addressstring); // Branch if Not Minus, Absolute
            acase CCMODE_TEST:       sprintf(mn, "BCFA,lt %s" , addressstring);
            }
        acase STYLE_OLDCALM:
        case  STYLE_NEWCALM:         sprintf(mn, "JUMP,GE  %s", addressstring);
        acase STYLE_IEEE:            sprintf(mn, "BGE    %s"  , addressstring);
        }
                                                                                       sprintf(an, "%sgoto %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0x9F:
        BRA_EA_TRACE(FALSE);
        switch (style)
        {
        case  STYLE_OLDCALM:         sprintf(mn, "JUMP     (%s)+%s", reg, addressstring);
        acase STYLE_NEWCALM:         sprintf(mn, "JUMP     U^{%s}+%s", reg, &addressstring[2]);
        acase STYLE_IEEE:            sprintf(mn, "BR     %s(%s)"   , addressstring, reg);
        adefault:                    sprintf(mn, "BXA,%s  %s"      , reg, addressstring);
        }
                                                                                       sprintf(an, "goto %s + %s;", pseudostring, reg);
    acase 0xA0:
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC)      { strcpy(       mn , "SUBB     A,A");               strcpy( an, "A -= A;"  ); }
            else                   { strcpy(       mn , "SUB      A,A");               strcpy( an, "A = 0;"   ); }
        acase STYLE_NEWCALM:
            if (psl & PSL_WC)      { strcpy(       mn , "SUBC     r0,r0");             strcpy( an, "r0 -= r0;"); }
            else                   { strcpy(       mn , "SUB      r0,r0");             strcpy( an, "r0 = 0;"  ); }
        acase STYLE_IEEE:
            if (psl & PSL_WC)      { strcpy(       mn , "SUBC   .0,.0");               strcpy( an, ".0 -= .0;"); }
            else                   { strcpy(       mn , "SUB    .0,.0");               strcpy( an, ".0 = 0;"  ); }
        adefault:
                                     strcpy(       mn , "SUBZ    r0"  );
            if (psl & PSL_WC)                                                          strcpy( an, "r0 -= r0;");
            else                                                                       strcpy( an, "r0 = 0;"  );
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0xA1:
    case 0xA2:
    case 0xA3:
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBB     A,%s", reg);
            else                     sprintf(mn, "SUB      A,%s", reg);
                                                                                       sprintf(an, "A -= %s;"       , reg);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBC     %s,r0", reg);
            else                     sprintf(mn, "SUB      %s,r0", reg);
                                                                                       sprintf(an, "r0 -= %s;"      , reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC)        sprintf(mn, "SUBC   .0,%s" , reg);
            else                     sprintf(mn, "SUB    .0,%s" , reg);
                                                                                       sprintf(an, ".0 -= %s;"      , reg);
        adefault:
                                     sprintf(mn, "SUBZ    %s"   , reg);         sprintf(an, "r0 -= %s;"      , reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0xA4:
    case 0xA5:
    case 0xA6:
    case 0xA7:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBB     %s,#%s", reg, v);
            else                     sprintf(mn, "SUB      %s,#%s", reg, v);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBC     #%s,%s", v, reg);
            else                     sprintf(mn, "SUB      #%s,%s", v, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC)        sprintf(mn, "SUBC   %s,#%s"  , reg, v);
            else                     sprintf(mn, "SUB    %s,#%s"  , reg, v);
        adefault:
                                     sprintf(mn, "SUBI,%s %s"     , reg, v);
        }
        if (OPERAND == 1 && !(psl & PSL_WC))                                           sprintf(an, "%s--;"          , reg);
        else                                                                           sprintf(an, "%s -= %s;"      , reg, v_pse); // only an approximation
        ccmode = CCMODE_ARITHMETIC;
    acase 0xA8:
    case 0xA9:
    case 0xAA:
    case 0xAB:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBB     %s,%s", reg, addressstring);
            else                     sprintf(mn, "SUB      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBC     %s,%s", addressstring, reg);
            else                     sprintf(mn, "SUB      %s,%s", addressstring, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC)        sprintf(mn, "SUBC   %s,%s"  , reg, addressstring);
            else                     sprintf(mn, "SUB    %s,%s"  , reg, addressstring);
        adefault:
                                     sprintf(mn, "SUBR,%s %s"    , reg, addressstring);
        }                                                                              sprintf(an, "%s -= *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0xAC:
    case 0xAD:
    case 0xAE:
    case 0xAF:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBB     %s,%s", reg, addressstring);
            else                     sprintf(mn, "SUB      %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (psl & PSL_WC)        sprintf(mn, "SUBC     %s,%s", addressstring, reg);
            else                     sprintf(mn, "SUB      %s,%s", addressstring, reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC)        sprintf(mn, "SUBC   %s,%s"  , reg, addressstring);
            else                     sprintf(mn, "SUB    %s,%s"  , reg, addressstring);
        adefault:
                                     sprintf(mn, "SUBA,%s %s"    , reg, addressstring);
        }                                                                              sprintf(an, "%s -= *(%s);"   , reg, pseudostring);
        ccmode = CCMODE_ARITHMETIC;
    acase 0xB0:
    case 0xB1:
    case 0xB2:
    case 0xB3:
        switch (style)
        {
        case  STYLE_OLDCALM:         sprintf(mn, "LOAD     $CTRL,%s", reg);
        acase STYLE_NEWCALM:         sprintf(mn, "MOVE     %s,$CTRL", reg);
        acase STYLE_IEEE:            sprintf(mn, "OUT    %s,CTRL"   , reg);
        adefault:                    sprintf(mn, "WRTC,%s"          , reg);
        }                                                                              sprintf(an, "IOPORT(CTRL) = %s;", reg);
    acase 0xB4:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x20:              strcpy( mn, "TEST     IOF");
            acase 0x40:              strcpy( mn, "TEST     OUTPUT");
            acase 0x80:              strcpy( mn, "TEST     INPUT");
            adefault:                if (style == STYLE_OLDCALM)
                                     {   sprintf(mn, "TEST     U,#%s", v);
                                     } else
                                     {   sprintf(mn, "TEST     PSU:#%s", v);
            }                        }
            if (style == STYLE_OLDCALM)                                                sprintf(an, "CC = (U & %s == %s) ? EQ : LT;"  , v_pse, v_pse);
            else                                                                       sprintf(an, "CC = (PSU & %s == %s) ? EQ : LT;", v_pse, v_pse);
        acase STYLE_IEEE:            sprintf(mn, "TEST   .U,#%s", v);                  sprintf(an, ".CC = (.U & %s == %s) ? EQ : LT;", v_pse, v_pse);
        adefault:
            strcpy(mn, "TPSU    ");
            if ((OPERAND & 0x1F) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x80) == 0x80) {                               strcat(mn, "S"  ); started = TRUE; }
                if ((OPERAND & 0x40) == 0x40) { if (started) strcat(mn, "+"); strcat(mn, "F"  ); started = TRUE; }
                if ((OPERAND & 0x20) == 0x20) { if (started) strcat(mn, "+"); strcat(mn, "II" );                 }
            } else
            {                        strcat(       mn , v);
            }                                                                          sprintf(an, "CC = (PSU & %s == %s) ? EQ : LT;", v_pse, v_pse);
        }

        if (OPERAND & 0x80) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_S ].shorter[style], flagname[NAME_S ].longer[style]);
        if (OPERAND & 0x40) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_F ].shorter[style], flagname[NAME_F ].longer[style]);
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_II].shorter[style], flagname[NAME_II].longer[style]);
        if (supercpu)
        {   if (OPERAND & 0x10) strcat(en, ";Test User Flag #1\n");
            if (OPERAND &  0x8) strcat(en, ";Test User Flag #2\n");
        }
        if (OPERAND &  0x7)
        {   if ((OPERAND & 0x7) == 0x7)
            {   sprintf(    ENDOF(en), ";Test %s (%s)!\n",               flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
            } else
            {   if ((OPERAND & 0x4) == 0x4)
                {   sprintf(ENDOF(en), ";Test high bit of %s (%s)!\n",   flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
                }
                if ((OPERAND & 0x2) == 0x2)
                {   sprintf(ENDOF(en), ";Test middle bit of %s (%s)!\n", flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
                }
                if ((OPERAND & 0x1) == 0x1)
                {   sprintf(ENDOF(en), ";Test low bit of %s (%s)!\n",    flagname[NAME_SP].shorter[style], flagname[NAME_SP].longer[style]);
        }   }   }

        ccmode = CCMODE_TEST;
    acase 0xB5:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            switch (OPERAND)
            {
            case  0x01:              strcpy( mn, "TEST     CARRY");
            acase 0x02:              strcpy( mn, "TEST     LOGICOMP");
            acase 0x04:              strcpy( mn, "TEST     OVERFLOW");
            acase 0x08:              strcpy( mn, "TEST     WITHCARRY");
            acase 0x10:              strcpy( mn, "TEST     BANK"); // BANK1 is acceptable as a synonym of BANK
            acase 0x20:              strcpy( mn, "TEST     HALFCARRY");
            adefault:
                if (style == STYLE_OLDCALM)
                {                    sprintf(mn, "TEST     L,#%s", v);
                } else
                {                    sprintf(mn, "TEST     PSL:#%s", v);
            }   }
            if (style == STYLE_OLDCALM)
            {                                                                                  sprintf(an, "CC = (L & %s == %s) ? EQ : LT;", v_pse, v_pse);
            } else
            {                                                                                  sprintf(an, "CC = (PSL & %s == %s) ? EQ : LT;", v_pse, v_pse);
            }
        acase STYLE_IEEE:            sprintf(mn, "TEST   .L,#%s", v);                          sprintf(an, ".CC = (.L & %s == %s) ? EQ : LT;", v_pse, v_pse);
        adefault:
            strcpy(mn, "TPSL    ");
            if ((OPERAND & 0xC0) == 0x00)
            {   started = FALSE;
                if ((OPERAND & 0x20) == 0x20) {                               strcat(mn, "IDC"); started = TRUE; }
                if ((OPERAND & 0x10) == 0x10) { if (started) strcat(mn, "+"); strcat(mn, "RS" ); started = TRUE; }
                if ((OPERAND & 0x08) == 0x08) { if (started) strcat(mn, "+"); strcat(mn, "WC" ); started = TRUE; }
                if ((OPERAND & 0x04) == 0x04) { if (started) strcat(mn, "+"); strcat(mn, "OVF"); started = TRUE; }
                if ((OPERAND & 0x02) == 0x02) { if (started) strcat(mn, "+"); strcat(mn, "COM"); started = TRUE; }
                if ((OPERAND & 0x01) == 0x01) { if (started) strcat(mn, "+"); strcat(mn, "C"  );                 }
            } else
            {                        strcat(mn , v);
            }                                                                                  sprintf(an, "CC = (PSL & %s == %s) ? EQ : LT;", v_pse, v_pse);
        }

        if (OPERAND & 0xC0)
        {   switch (OPERAND & 0xC0)
            {
            case  0xC0: strcat(en, ";Test CC (Condition Code)!\n");
            acase 0x80: strcat(en, ";Test high bit of CC (Condition Code)!\n");
            acase 0x40: strcat(en, ";Test low bit of CC (Condition Code)!\n");
        }   }
        if (OPERAND & 0x20) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_IDC].shorter[style], flagname[NAME_IDC].longer[style]);
        if (OPERAND & 0x10) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_RS ].shorter[style], flagname[NAME_RS ].longer[style]);
        if (OPERAND &  0x8) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_WC ].shorter[style], flagname[NAME_WC ].longer[style]);
        if (OPERAND &  0x4) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_OVF].shorter[style], flagname[NAME_OVF].longer[style]);
        if (OPERAND &  0x2) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_COM].shorter[style], flagname[NAME_COM].longer[style]);
        if (OPERAND &  0x1) sprintf(ENDOF(en), ";Test %s (%s) bit\n", flagname[NAME_C  ].shorter[style], flagname[NAME_C  ].longer[style]);
    acase 0xB8:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,NE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLNE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFR,eq %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xB9:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,LE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLLE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFR,gt %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xBA:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,GE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLGE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFR,lt %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xBB:
        ZERO_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL     %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALL   %s"  , addressstring);
        adefault:             sprintf(mn, "ZBSR    %s" , addressstring); // or "ZBSR,un "
        }                                                                                 sprintf(an, "gosub %s;"  , pseudostring);
    acase 0xBC:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,NE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLNE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFA,eq %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xBD:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,LE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLLE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFA,gt %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xBE:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "CALL,GE  %s", addressstring);
        acase STYLE_IEEE:     sprintf(mn, "CALLGE %s"  , addressstring);
        adefault:             sprintf(mn, "BSFA,lt %s" , addressstring);
        }                                                                                 sprintf(an, "%sgosub %s;", ccfalse[style][BRANCHCODE], pseudostring);
    acase 0xBF:
        BRA_EA_TRACE(FALSE);
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "CALL     (%s)+%s", reg, addressstring);
        acase STYLE_NEWCALM:  sprintf(mn, "CALL     U^{%s}+%s", reg, &addressstring[2]);
        acase STYLE_IEEE:     sprintf(mn, "CALL   %s(%s)"   , addressstring, reg);
        adefault:             sprintf(mn, "BSXA,%s %s"      , reg, addressstring);
        }                                                                                 sprintf(an, "gosub %s + %s;", pseudostring, reg);
    acase 0xC0:               strcpy( mn, "NOP");                                         strcpy( an, ";");
    acase 0xC1:
    case 0xC2:
    case 0xC3:
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,A" , reg);                  sprintf(an, "%s = A;" , reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     r0,%s", reg);                  sprintf(an, "%s = r0;", reg);
        acase STYLE_IEEE:     sprintf(mn, "MOV    %s,.0"  , reg);                  sprintf(an, "%s = .0;", reg);
        adefault:             sprintf(mn, "STRZ    %s"    , reg);                  sprintf(an, "%s = r0;", reg);
        }
        ccmode = CCMODE_ARITHMETIC;
    acase 0xC8:
    case 0xC9:
    case 0xCA:
    case 0xCB:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,%s", addressstring, reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,%s", reg, addressstring);
        acase STYLE_IEEE:     sprintf(mn, "ST     %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "STRR,%s %s"    , reg, addressstring);
        }                                                                                 sprintf(an, "*(%s) = %s;", pseudostring, reg);
    acase 0xCC:
    case 0xCD:
    case 0xCE:
    case 0xCF:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     %s,%s", addressstring, reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,%s", reg, addressstring);
        acase STYLE_IEEE:     sprintf(mn, "ST     %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "STRA,%s %s"    , reg, addressstring);
        }                                                                                 sprintf(an, "*(%s) = %s;", pseudostring, reg);
    acase 0xD0:
    case 0xD1:
    case 0xD2:
    case 0xD3:
        switch (style)
        {
        case STYLE_OLDCALM:
        case STYLE_NEWCALM:
            if (psl & PSL_WC)
            {   if (psl & PSL_C)
                {             sprintf(mn, "RLC      %s", reg);
                } else
                {             sprintf(mn, "SL       %s", reg); // or ASL
            }   }
            else              sprintf(mn, "RL       %s", reg);
        acase STYLE_IEEE:
            if (psl & PSL_WC)
            {   if (psl & PSL_C)
                {             sprintf(mn, "ROLC   %s"  , reg);
                } else
                {             sprintf(mn, "SHL    %s"  , reg); // or SHLA
            }   }
            else              sprintf(mn, "ROL    %s"  , reg);
        adefault:             sprintf(mn, "RRL,%s"     , reg);
        }                                                                                 sprintf(an, "%s <<= 1;", reg); // only an approximation
        ccmode = CCMODE_ARITHMETIC;
    acase 0xD4:
    case 0xD5:
    case 0xD6:
    case 0xD7:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     $%s,%s", v, reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,$%s", reg, v);
        acase STYLE_IEEE:     sprintf(mn, "OUT    %s,%s"   , reg, v);
        adefault:             sprintf(mn, "WRTE,%s %s"     , reg, v);
        }                                                                                 sprintf(an, "IOPORT(%s) = %s;", v_pse, reg);
    acase 0xD8:
    case 0xD9:
    case 0xDA:
    case 0xDB:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (OPERAND == 0) sprintf(mn, "INC      %s"   , reg);
            else              sprintf(mn, "INCJ,NE  %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (OPERAND == 0) sprintf(mn, "INC      %s"   , reg);
            else              sprintf(mn, "IJ,NE    %s,%s", reg, addressstring);
        acase STYLE_IEEE:
            if (OPERAND == 0) sprintf(mn, "INC    %s"     , reg);
            else              sprintf(mn, "IBNZ   %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "BIRR,%s %s"    , reg, addressstring);
        }
        if (OPERAND == 0)                                                                 sprintf(an, "%s++;", reg);
        else                                                                              sprintf(an, "if (++%s != 0) goto %s;", reg, pseudostring);
    acase 0xDC:
    case 0xDD:
    case 0xDE:
    case 0xDF:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case STYLE_OLDCALM:
         /* if (OPERAND == 0) sprintf(mn, "INC      %s"   , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "INCJ,NE  %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
         /* if (OPERAND == 0) sprintf(mn, "INC      %s"   , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "IJ,NE    %s,%s", reg, addressstring);
        acase STYLE_IEEE:
         /* if (OPERAND == 0) sprintf(mn, "INC    %s"     , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "IBNZ   %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "BIRA,%s %s"    , reg, addressstring);
        }
        if (OPERAND == 0)                                                                 sprintf(an, "%s++;"                  , reg);
        else                                                                              sprintf(an, "if (++%s != 0) goto %s;", reg, pseudostring);
    acase 0xE0:
    case 0xE1:
    case 0xE2:
    case 0xE3:
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "COMP     A,%s", reg);                          sprintf(an, "compare A against %s;" , reg);
        acase STYLE_NEWCALM:  sprintf(mn, "COMP     %s,r0", reg);                         sprintf(an, "compare r0 against %s;", reg);
        acase STYLE_IEEE:     sprintf(mn, "CMP    .0,%s" , reg);                          sprintf(an, "compare .0 against %s;", reg);
        adefault:             sprintf(mn, "COMZ    %s"   , reg);                          sprintf(an, "compare r0 against %s;", reg);
        }
        ccmode = CCMODE_COMPARE;
    acase 0xE4:
    case 0xE5:
    case 0xE6:
    case 0xE7:
        dec_to_hex(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "COMP     %s,#%s", reg, v);
        acase STYLE_NEWCALM:  sprintf(mn, "COMP     #%s,%s", v, reg);
        acase STYLE_IEEE:     sprintf(mn, "CMP    %s,#%s"  , reg, v);
        adefault:             sprintf(mn, "COMI,%s %s"     , reg, v);
        }                                                                                 sprintf(an, "compare %s against %s", reg, v_pse);
                                                                                          if (ISQWERTY)
                                                                                          {   sprintf(ENDOF(an), " [%s];", asciiname_short[OPERAND]);
                                                                                          } elif (machine != INTERTON)
                                                                                          {   sprintf(ENDOF(an), " ['%c'];", guestchar(OPERAND));
                                                                                          } else
                                                                                          {   strcat(       an , ";");
                                                                                          }
        ccmode = CCMODE_COMPARE;
    acase 0xE8:
    case 0xE9:
    case 0xEA:
    case 0xEB:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "COMP     %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:  sprintf(mn, "COMP     %s,%s", addressstring, reg);
        acase STYLE_IEEE:     sprintf(mn, "CMP    %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "COMR,%s %s"    , reg, addressstring);
        }                                                                                 sprintf(an, "compare %s against *(%s);", reg, pseudostring);
        ccmode = CCMODE_COMPARE;
    acase 0xEC:
    case 0xED:
    case 0xEE:
    case 0xEF:
        ABS_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "COMP     %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:  sprintf(mn, "COMP     %s,%s", addressstring, reg);
        acase STYLE_IEEE:     sprintf(mn, "CMP    %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "COMA,%s %s"    , reg, addressstring);
        }                                                                                 sprintf(an, "compare %s against *(%s);", reg, pseudostring);
        ccmode = CCMODE_COMPARE;
    acase 0xF0:
    case 0xF1:
    case 0xF2:
    case 0xF3:
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "LOAD     $DATA,%s", reg);
        acase STYLE_NEWCALM:  sprintf(mn, "MOVE     %s,$DATA", reg);
        acase STYLE_IEEE:     sprintf(mn, "OUT    %s,DATA"   , reg);
        adefault:             sprintf(mn, "WRTD,%s"          , reg);
        }                                                                                 sprintf(an, "IOPORT(DATA) = %s;", reg);
    acase 0xF4:
    case 0xF5:
    case 0xF6:
    case 0xF7:
        dec_to_bin(OPERAND);
        switch (style)
        {
        case  STYLE_OLDCALM:  sprintf(mn, "TEST     %s,#%s", reg, v);              sprintf(an, "CC = (%s & %s == %s) ? EQ : LT;" , reg, v_pse, v_pse);
        acase STYLE_NEWCALM:  sprintf(mn, "TEST     %s:#%s", reg, v);              sprintf(an, "CC = (%s & %s == %s) ? EQ : LT;" , reg, v_pse, v_pse);
        acase STYLE_IEEE:     sprintf(mn, "TEST   %s,#%s"  , reg, v);              sprintf(an, ".CC = (%s & %s == %s) ? EQ : LT;", reg, v_pse, v_pse);
        adefault:             sprintf(mn, "TMI,%s  %s"     , reg, v);              sprintf(an, "CC = (%s & %s == %s) ? EQ : LT;" , reg, v_pse, v_pse);
        }
        ccmode = CCMODE_TEST;
    acase 0xF8:
    case 0xF9:
    case 0xFA:
    case 0xFB:
        REL_EA_TRACE();
        switch (style)
        {
        case  STYLE_OLDCALM:
            if (OPERAND == 0) sprintf(mn, "DEC      %s"   , reg);
            else              sprintf(mn, "DECJ,NE  %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
            if (OPERAND == 0) sprintf(mn, "DEC      %s"   , reg);
            else              sprintf(mn, "DJ,NE    %s,%s", reg, addressstring);
        acase STYLE_IEEE:
            if (OPERAND == 0) sprintf(mn, "DEC    %s"     , reg);
            else              sprintf(mn, "DBNZ   %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "BDRR,%s %s"    , reg, addressstring);
        }
        if (OPERAND == 0)                                                                 sprintf(an, "%s--;"                  , reg);
        else                                                                              sprintf(an, "if (--%s != 0) goto %s;", reg, pseudostring);
    acase 0xFC:
    case 0xFD:
    case 0xFE:
    case 0xFF:
        BRA_EA_TRACE(TRUE);
        switch (style)
        {
        case  STYLE_OLDCALM:
         /* if (OPERAND == 0) sprintf(mn, "DEC      %s"   , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "DECJ,NE  %s,%s", reg, addressstring);
        acase STYLE_NEWCALM:
         /* if (OPERAND == 0) sprintf(mn, "DEC      %s"   , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "DJ,NE    %s,%s", reg, addressstring);
        acase STYLE_IEEE:
         /* if (OPERAND == 0) sprintf(mn, "DEC    %s"     , reg); commented out so our disassemblies can be equivalently reassembled
            else */           sprintf(mn, "DBNZ   %s,%s"  , reg, addressstring);
        adefault:             sprintf(mn, "BDRA,%s %s"    , reg, addressstring);
        }
        if (OPERAND == 0)                                                                 sprintf(an, "%s--;"                  , reg);
        else                                                                              sprintf(an, "if (--%s != 0) goto %s;", reg, pseudostring);
    adefault: // $90, $91, $B6, $B7, $C4..$C7
        switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM:  sprintf(mn, "DATA     16'%02X", opcode);
        acase STYLE_IEEE:     sprintf(mn, "DATA   H'%02X"  , opcode);
        adefault:             sprintf(mn, "DB      $%02X" , opcode);
        }                                                                                 strcpy( an, "?");
        ccmode = CCMODE_UNDEFINED;
    }

    if (!full)
    {   return;
    }

    duration = table_duration_2650[opcode];
    maybe = FALSE;
    if ((opcode & 0x0F) >= 8 && (OPERAND & 0x80))
    {   // indirect
        if
        (   (opcode & 0x10) == 0
         ||  opcode         == 0x1B // BCTR,un %00011011
         ||  opcode         == 0x1F // BCTA,un %00011111
         ||  opcode         == 0x3B // BSTR,un %00111011
         ||  opcode         == 0x3F // BSTA,un %00111111
         ||  opcode         == 0x9B // ZBRR    %10011011
         ||  opcode         == 0x9F // BXA,r3  %10011111
         ||  opcode         == 0xBB // ZBSR    %10111011
         ||  opcode         == 0xBF // BSXA,un %10111111
        )
        {   // unconditional
            duration += 6;
        } else
        {   // conditional
            maybe = TRUE;
    }   }

    length = (int) strlen(mn);
    if (disassembling || verbosity == VERBOSITY_MINIMUM) // don't show total cycle count
    {   for (i = length; i <= 48; i++)
        {   mn[i] = ' ';
        }
        mn[49] = ';';
        mn[50] = EOS;
    } else // do show total cycle count
    {   for (i = length; i <= 34; i++)
        {   mn[i] = ' ';
        }
        mn[35] = ';';
        longcomma(scale_time(cycles_2650), &mn[36]);
        mn[49] = ' ';
        mn[50] = EOS;
    }

    switch (timeunit)
    {
    case TIMEUNIT_CYCLES:
        if (maybe)
        {   sprintf(ENDOF(mn), "2+%d,%d $%04X ",  duration / 3                    , table_size_2650[opcode], iar);
        } else
        {   sprintf(ENDOF(mn), "  %d,%d $%04X ",  duration / 3                    , table_size_2650[opcode], iar);
        }
    acase TIMEUNIT_CLOCKS:
        if (maybe)
        {   sprintf(ENDOF(mn), "6+%d,%d $%04X ",  duration                        , table_size_2650[opcode], iar); // there are no 6+12 cycle instructions
        } else
        {   sprintf(ENDOF(mn), " %2d,%d $%04X ",  duration                        , table_size_2650[opcode], iar);
        }
    acase TIMEUNIT_PIXELS:
        if (machine == CD2650)
        {   if (maybe)
            {   sprintf(ENDOF(mn), "%2d+%3d,%d $%04X ", 6 * ppc, duration * ppc, table_size_2650[opcode], iar);
            } else
            {   sprintf(ENDOF(mn),  "   %3d,%d $%04X ",          duration * ppc, table_size_2650[opcode], iar);
        }   }
        else
        {   if (maybe)
            {   sprintf(ENDOF(mn), "%2d+%2d,%d $%04X ", 6 * ppc, duration * ppc, table_size_2650[opcode], iar);
            } else
            {   sprintf(ENDOF(mn),  "   %2d,%d $%04X ",          duration * ppc, table_size_2650[opcode], iar);
    }   }   }

    hex1(byte1, opcode);
    if (table_size_2650[opcode] == 3)
    {   hex1(byte2, OPERAND);
        hex1(byte3, memory[WRAPIAR(2)]);
        sprintf(ENDOF(mn), "%s %s %s", byte1, byte2, byte3);
    } elif (table_size_2650[opcode] == 2)
    {   hex1(byte2, OPERAND);
        sprintf(ENDOF(mn), "%s %s   ", byte1, byte2);
    } else
    {   // assert(table_size_2650[opcode] == 1);
        sprintf(ENDOF(mn), "%s      ", byte1);
}   }

MODULE void ABS_EA_TRACE(void)
{   addr = tea = (iar & PAGE) + (((OPERAND << 8) + memory[WRAPIAR(2)]) & NONPAGE); // what about mirroring?

    if (OPERAND & 0x80)
    {   strcpy(pseudostring, "*");
    } else
    {   pseudostring[0] = EOS;
    }
    number_to_friendly(tea, ENDOF(pseudostring), FALSE, 0, 15, TRUE);
    switch (OPERAND & 0x60)
    {
    case  0x20: indexed = TRUE; sprintf(ENDOF(pseudostring), " + ++%s", reg);
    acase 0x40: indexed = TRUE; sprintf(ENDOF(pseudostring), " + --%s", reg);
    acase 0x60: indexed = TRUE; sprintf(ENDOF(pseudostring), " + %s"  , reg);
    adefault:   indexed = FALSE;
    }

    switch (style)
    {
    case STYLE_OLDCALM: // eg. (-B)+@1234
        switch (OPERAND & 0x60)
        {
        case  0x00: addressstring[0] = EOS;
        acase 0x20: sprintf(addressstring, "(+%s)+", reg);
        acase 0x40: sprintf(addressstring, "(-%s)+", reg);
        acase 0x60: sprintf(addressstring, "(%s)+" , reg);
        }
        if (OPERAND & 0x80)
        {   strcat(addressstring, "@");
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);
    acase STYLE_NEWCALM: // eg. U^{-r1}+{1234}
        switch (OPERAND & 0x60)
        {
        case  0x00: sprintf(addressstring, "U^"           );
        acase 0x20: sprintf(addressstring, "U^{+%s}+", reg);
        acase 0x40: sprintf(addressstring, "U^{-%s}+", reg);
        acase 0x60: sprintf(addressstring, "U^{%s}+" , reg);
        }
        if (OPERAND & 0x80)
        {   strcat(addressstring, "{");
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);
        if (OPERAND & 0x80)
        {   strcat(addressstring, "}");
        }
    acase STYLE_IEEE: // eg. */1234(.1)
        if (OPERAND & 0x80)
        {   strcpy(addressstring, "/@");
        } else
        {   strcpy(addressstring, "/");
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);
        switch (OPERAND & 0x60)
        {
        case  0x20: sprintf(ENDOF(addressstring), "(+%s)" , reg);
        acase 0x40: sprintf(ENDOF(addressstring), "(-%s)" , reg);
        acase 0x60: sprintf(ENDOF(addressstring), "(%s)" , reg);
        }
    adefault: // eg. *1234,r1-
        if (OPERAND & 0x80)
        {   strcpy(addressstring, "*");
        } else
        {   addressstring[0] = EOS;
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);
        switch (OPERAND & 0x60)
        {
        case  0x20: sprintf(ENDOF(addressstring), ",%s+", reg);
        acase 0x40: sprintf(ENDOF(addressstring), ",%s-", reg);
        acase 0x60: sprintf(ENDOF(addressstring), ",%s" , reg);
    }   }

    if (OPERAND & 0x80) // indirect
    {   tea = memory[addr] << 8;
        if ((++addr & NONPAGE) == 0)
        {   addr -= PLEN; /* page wrap */
        }
        tea = (tea + memory[addr]) & AMSK;
    }

    switch (OPERAND & 0x60)
    {
    case  0x20: tea = (tea & PAGE) + ((tea + r[rr] + 1) & NONPAGE);
    acase 0x40: tea = (tea & PAGE) + ((tea + r[rr] - 1) & NONPAGE);
    acase 0x60: tea = (tea & PAGE) + ((tea + r[rr]    ) & NONPAGE);
    }

    if (!disassembling && (OPERAND & 0xE0)) // indirect and/or indexed
    {   number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
        sprintf(ENDOF(addressstring), " [%s]", friendly);

        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
        sprintf(ENDOF(pseudostring ), " [%s]", friendly);
    }

    if (OPERAND & 0x60)
    {   // rr = 0;
        switch (style)
        {
        case  STYLE_OLDCALM: reg[0] = 'A'; reg[1] = EOS;
        acase STYLE_IEEE:    reg[0] = '.'; reg[1] = '0'; reg[2] = EOS;
        adefault:            reg[0] = 'r'; reg[1] = '0'; reg[2] = EOS;
}   }   }

MODULE void REL_EA_TRACE(void)
{   tea = (iar & PAGE) + ((iar + 2 + relative_2650[OPERAND & 0x7F]) & NONPAGE); // what about mirroring?
    indexed = FALSE;

    if (OPERAND & 0x80)
    {   switch (style)
        {
        case  STYLE_OLDCALM: strcpy(addressstring, ".+@");
        acase STYLE_NEWCALM: strcpy(addressstring, "R^{");
        acase STYLE_IEEE:    strcpy(addressstring, "$@" );
        adefault:            strcpy(addressstring, "*"  );
        }
        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
        strcat(addressstring, friendly);
        if (style == STYLE_NEWCALM)
        {   strcat(addressstring, "}");
        }

        strcpy(pseudostring, "*");
        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
        strcat(pseudostring, friendly);

        addr = (int) tea;
        tea = memory[addr] << 8;
        if ((++addr & NONPAGE) == 0)
        {   addr -= PLEN; // page wrap
        }
        tea = (tea + memory[addr]) & AMSK;

        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
        sprintf(ENDOF(addressstring), " [%s]", friendly);

        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
        sprintf(ENDOF(pseudostring ), " [%s]", friendly);
    } else
    {   switch (style)
        {
        case  STYLE_OLDCALM: strcpy(addressstring, ".+");
        acase STYLE_NEWCALM: strcpy(addressstring, "R^");
        acase STYLE_IEEE:    strcpy(addressstring, "$" );
        adefault:            addressstring[0] = EOS;
        }

        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
        strcat(addressstring, friendly);

        number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
        strcpy(pseudostring, friendly);
}   }

MODULE void BRA_EA_TRACE(FLAG full)
{   tea = ((OPERAND << 8) + memory[WRAPIAR(2)]) & AMSK; // what about mirroring?
    indexed = FALSE;

    if (OPERAND & 0x80)
    {   switch (style)
        {
        case  STYLE_OLDCALM: strcpy(addressstring, "@"  );
        acase STYLE_NEWCALM: strcpy(addressstring, "U^{");
        acase STYLE_IEEE:    strcpy(addressstring, "/@" );
        adefault:            strcpy(addressstring, "*"  );
        }
        number_to_friendly(tea, friendly, FALSE, 0, 15, FALSE);
        strcat(addressstring, friendly);
        if (style == STYLE_NEWCALM)
        {   strcat(addressstring, "}");
        }

        strcpy(pseudostring, "*");
        number_to_friendly(tea, friendly, FALSE, 0, 15, TRUE);
        strcat(pseudostring, friendly);

        addr = (int) tea;
        tea = memory[addr] << 8;
        if ((++addr & NONPAGE) == 0)
        {   addr -= PLEN;
        }
        tea = (tea + memory[addr]) & AMSK;

        if (full)
        {   number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
            sprintf(ENDOF(addressstring), " [%s]", friendly);

            number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
            sprintf(ENDOF(pseudostring ), " [%s]", friendly);
    }   }
    else
    {   switch (style)
        {
        case  STYLE_NEWCALM: strcpy(addressstring, "U^");
        acase STYLE_IEEE:    strcpy(addressstring, "/" );
        adefault:            addressstring[0] = EOS;
        }
        number_to_friendly(tea, friendly, FALSE, 0, 15, FALSE);
        strcat(addressstring, friendly);

        number_to_friendly(tea, friendly, FALSE, 0, 15, TRUE);
        strcpy(pseudostring, friendly);
}   }

MODULE void ZERO_EA_TRACE(FLAG full)
{   tea = (relative_2650[OPERAND & 0x7F] & NONPAGE);
    indexed = FALSE;

    if (OPERAND & 0x80)
    {   switch (style)
        {
        case  STYLE_OLDCALM: strcpy(addressstring, "0+@");
        acase STYLE_NEWCALM: strcpy(addressstring, "0+{");
        acase STYLE_IEEE:    strcpy(addressstring, "!@" );
        adefault:            strcpy(addressstring, "*"  );
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);
        if (style == STYLE_NEWCALM)
        {   strcat(addressstring, "}");
        }

        strcpy(pseudostring, "*");
        number_to_friendly(tea, ENDOF(pseudostring), FALSE, 0, 15, TRUE);

        addr = (int) tea;
        tea = memory[addr] << 8;
        if ((++addr & NONPAGE) == 0)
        {   addr -= PLEN; // page wrap
        }
        tea = (tea + memory[addr]) & AMSK;

        if (full)
        {   number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, FALSE);
            sprintf(ENDOF(addressstring), " [%s]", friendly);

            number_to_friendly(tea, (STRPTR) friendly, FALSE, 0, 15, TRUE);
            sprintf(ENDOF(pseudostring ), " [%s]", friendly);
    }   }
    else
    {   switch (style)
        {
        case  STYLE_OLDCALM:
        case  STYLE_NEWCALM: strcpy(addressstring, "0+");
        acase STYLE_IEEE:    strcpy(addressstring, "!" );
        adefault:            addressstring[0] = EOS;
        }
        number_to_friendly(tea, ENDOF(addressstring), FALSE, 0, 15, FALSE);

        number_to_friendly(tea, pseudostring, FALSE, 0, 15, TRUE);
}   }

EXPORT void cpu_setup(void)
{   byte1[2] =
    byte2[2] =
    byte3[2] = EOS;
}

EXPORT void view_next_2650(void)
{   DISCARD number_to_friendly(iar, (STRPTR) friendly, TRUE, 0, 15, TRUE);
    zprintf
    (   TEXTPEN_TRACE,
        LLL
        (   MSG_NEXTINSTRUCTION,
            "Next instruction is %s at %s.\n\n"
        ),
        opcodes[style][memory[iar]].name,
        friendly
    );
}

EXPORT void saytrace(void)
{   switch (verbosity)
    {
    case VERBOSITY_MINIMUM:
        zprintf(TEXTPEN_TRACE, "        %s\n", mn);
    acase VERBOSITY_TABLE:
        zprintf(TEXTPEN_TRACE, "%s", tn);
        if (disassembling)
        {   zprintf(TEXTPEN_TRACE, "\n");
        }
    acase VERBOSITY_MAXIMUM:
        if (DisHandle)
        {   zprintf(TEXTPEN_TRACE, "        %s ", mn);
        } else
        {   zprintf(TEXTPEN_TRACE2, "        %s\n;", mn);
        }
        if
        (   tea == OUTOFRANGE
         || (disassembling == 2 && indexed)
        )
        {   zprintf(TEXTPEN_PSEUDOCODE, "%s\n", an);
        } else
        {   if (tea != mirror_r[tea] || tea != mirror_w[tea])
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is mirror\n", an, tea);
            } elif (memflags[tea] & ASIC)
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is hardware register", an, tea);
                if (memflags[tea] & NOWRITE)
                {   zprintf(TEXTPEN_PSEUDOCODE, " (read-only)");
                } elif (memflags[tea] & NOREAD)
                {   zprintf(TEXTPEN_PSEUDOCODE, " (write-only)");
                }
                if (memflags[tea] & READONCE)
                {   zprintf(TEXTPEN_PSEUDOCODE, " (read-once!)");
                }
                zprintf(TEXTPEN_PSEUDOCODE, "\n");
            } elif
            (   (memflags[tea] & NOREAD)
             && (memflags[tea] & NOWRITE)
            )
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is unmapped\n", an, tea);
            } elif (memflags[tea] & NOWRITE)
            {   if (memflags[tea] & BIOS)
                {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is BIOS ROM\n", an, tea);
                } else
                {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is game ROM\n", an, tea);
            }   }
            elif (memflags[tea] & NOREAD)
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is write-only\n", an, tea); // should never happen (as they are all ASICs)
            } elif (memflags[tea] & BIOS)
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is BIOS RAM\n", an, tea);
            } else
            {   zprintf(TEXTPEN_PSEUDOCODE, "%s // $%X is user RAM\n", an, tea);
        }   }
        if (en[0])
        {   zprintf(TEXTPEN_PSEUDOCODE, "%s", en);
    }   }

    if (verbosity == VERBOSITY_MAXIMUM && (memflags[iar] & COMMENTED))
    {   show_comments(iar);
    }

    tea = OUTOFRANGE;
}

EXPORT void disassemble_2650(int address1, int address2, FLAG quiet)
{   ULONG savedcycles = cycles_2650;
    UWORD savediar    = iar;
    UBYTE savedpsl    = psl;

    if (verbosity == VERBOSITY_TABLE && !quiet)
    {   zprintf
        (   TEXTPEN_TRACE,
            "Loca InOpAd Mnemoni XRU  IAdd IV EAdd\n" \
            "---- ------ ------- --- ----- -- ----\n"
        );
    }

    cycles_2650 = 0;
    iar         = address1;
    psl         = 0; // why?

    do
    {   opcode = memory[iar];
        GET_RR;
        tracecpu_2650(TRUE, quiet);
        if (!quiet)
        {   saytrace();
        }

        cycles_2650 += duration;
        iar         += table_size_2650[opcode]; // we deliberately allow it to flow onto the next page
    } while (iar <= address2);
    if (!quiet)
    {   nextdis   = iar;
    }
    cycles_2650   = savedcycles;
    iar           = savediar;
    psl           = savedpsl;
}

#define DISFLAG_OPCODE          1              // currently both are...
#define DISFLAG_OPERAND         DISFLAG_OPCODE // ...treated the same
#define DISFLAG_INDIRECT        2
#define DISFLAG_CALCULATED      4
#define DISFLAG_BREAK           8
#define DISFLAG_ILLEGAL        16
#define DISFLAG_INDETERMINATE  32
#define DISFLAG_CODELABEL      64
#define DISFLAG_DATA          128 // aka DISFLAG_DATALABEL
#define DISFLAG_POINTER       256 // aka DISFLAG_POINTERLABEL

EXPORT void disgame(int address1, int address2, STRPTR filename)
{   FLAG  done;
    UBYTE preservepsl;
    UWORD preserveiar;
    int   i,
          intaddr,
          threads = 0;

    preserveiar = iar;
    preservepsl = psl;

    // 1st pass

    memset(disflag   , 0, 32768 * sizeof(UWORD));
    memset(threadlist, 0, 32768 * sizeof(UWORD));

    threadlist[threads++] = 0;
    disflag[0] |= DISFLAG_CODELABEL;

    switch (machine)
    {
    case INTERTON:
    case MALZAK:
    case ELEKTOR:
        intaddr = 0x0003;
    acase ZACCARIA:
        if (memmap == MEMMAP_ASTROWARS || memmap == MEMMAP_GALAXIA)
        {   intaddr = 0x0003;
        } else
        {   // assert(memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN);
            intaddr = 0x000A;
        }
    acase INSTRUCTOR:
        intaddr = 0x0007;
    acase PHUNSY:
        intaddr = 0x1D;
    adefault:
        intaddr = OUTOFRANGE;
    }
    if (intaddr != OUTOFRANGE)
    {   threadlist[threads++] = intaddr;
        disflag[intaddr] |= DISFLAG_CODELABEL;
    }
    switch (machine)
    {
    case ELEKTOR:
        threadlist[threads++] = 0x903;
        disflag[0x903] |= DISFLAG_CODELABEL;
    }

    if (startaddr_h || startaddr_l)
    {   threadlist[threads++] = (startaddr_h * 256) + startaddr_l;
        disflag[(startaddr_h * 256) + startaddr_l] |= DISFLAG_CODELABEL;
    }

    if (userlabels)
    {   for (i = 0; i < userlabels; i++)
        {   if (symlabel[i].kind == CODE)
            {   threadlist[threads++] = symlabel[i].address;
    }   }   }
    // there are no code sections in PVI equivalents
    if (machines[machine].firstequiv != -1)
    {   for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
        {   if (equivalents[i].kind == CODE)
            {   threadlist[threads++] = equivalents[i].address;
    }   }   }
    if (machine == BINBUG)
    {   if (firstdosequiv != -1)
        {   for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   if (equivalents[i].kind == CODE)
                {   threadlist[threads++] = equivalents[i].address;
        }   }   }
        for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
        {   if (equivalents[i].kind == CODE)
            {   threadlist[threads++] = equivalents[i].address;
    }   }   }
    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   if (equivalents[i].kind == CODE)
            {   threadlist[threads++] = equivalents[i].address;
    }   }   }

    disassembling = 2; // means DISGAME command
    psl = 0; // so that GET_RR always assumes the primary register bank (R1..R3 rather than R4..R6)
    while (threads)
    {   iar = threadlist[--threads];
        done = FALSE;

        do
        {   if (disflag[iar] & DISFLAG_OPCODE) // already done, no need to redisassemble
            {   done = TRUE;
            } else
            {   opcode = memory[iar];
                disflag[iar] |= DISFLAG_OPCODE;
                /* if (table_size_2650[opcode] >= 2)
                {   disflag[iar + 1] |= DISFLAG_OPERAND; // not strictly necessary
                    if (table_size_2650[opcode] >= 3)
                    {   disflag[iar + 2] |= DISFLAG_OPERAND; // not strictly necessary
                }   } */

                GET_RR;
                switch (opcode)
                {
                case  0x00:                                  // LODZ,r0
                    disflag[iar] |= DISFLAG_INDETERMINATE;
                acase 0x08: case 0x09: case 0x0A: case 0x0B: // LODR,rn
                case  0x28: case 0x29: case 0x2A: case 0x2B: // EORR,rn
                case  0x48: case 0x49: case 0x4A: case 0x4B: // ANDR,rn
                case  0x68: case 0x69: case 0x6A: case 0x6B: // IORR,rn
                case  0x88: case 0x89: case 0x8A: case 0x8B: // ADDR,rn
                case  0xA8: case 0xA9: case 0xAA: case 0xAB: // SUBR,rn
                case  0xC8: case 0xC9: case 0xCA: case 0xCB: // STRR,rn
                case  0xE8: case 0xE9: case 0xEA: case 0xEB: // COMR,rn
                    tea = (iar & PAGE) + ((iar + 2 + relative_2650[OPERAND & 0x7F]) & NONPAGE);
                    if (OPERAND & 0x80) // indirect
                    {   disflag[tea] |= DISFLAG_POINTER;
                    } else
                    {   disflag[tea] |= DISFLAG_DATA;
                    }
                acase 0x0C: case 0x0D: case 0x0E: case 0x0F: // LODA,rn
                case  0x2C: case 0x2D: case 0x2E: case 0x2F: // EORA,rn
                case  0x4C: case 0x4D: case 0x4E: case 0x4F: // ANDA,rn
                case  0x6C: case 0x6D: case 0x6E: case 0x6F: // IORA,rn
                case  0x8C: case 0x8D: case 0x8E: case 0x8F: // ADDA,rn
                case  0xAC: case 0xAD: case 0xAE: case 0xAF: // SUBA,rn
                case  0xCC: case 0xCD: case 0xCE: case 0xCF: // STRA,rn
                case  0xEC: case 0xED: case 0xEE: case 0xEF: // COMA,rn
                    if ((OPERAND & 0x60) == 0x00) // non-indexed
                    {   tea = (iar & PAGE) + (((OPERAND << 8) + memory[WRAPIAR(2)]) & NONPAGE);
                        if (OPERAND & 0x80) // indirect
                        {   disflag[tea] |= DISFLAG_POINTER;
                        } else
                        {   disflag[tea] |= DISFLAG_DATA;
                    }   }
                acase 0x10: case 0x11:                       // LDPL    and STPL
                    if (supercpu)
                    {   tea = ((OPERAND << 8) + memory[WRAPIAR(2)]) & AMSK;
                        if (OPERAND & 0x80) // indirect
                        {   disflag[tea] |= DISFLAG_POINTER;
                        } else
                        {   disflag[tea] |= DISFLAG_DATA;
                    }   }
                    else
                    {   disflag[iar] |= DISFLAG_ILLEGAL;
                        done = TRUE;
                    }
                acase 0x17: case 0x37: case 0x40:            // RETC,un and RETE,un and HALT
                    disflag[iar] |= DISFLAG_BREAK;
                    done = TRUE;
                acase 0x18: case 0x19: case 0x1A:            // BCTR,cc
                case  0x38: case 0x39: case 0x3A: case 0x3B: // BSTR,cc
                case  0x58: case 0x59: case 0x5A: case 0x5B: // BRNR,rn
                case  0x78: case 0x79: case 0x7A: case 0x7B: // BSNR,rn
                case  0x98: case 0x99: case 0x9A:            // BCFR,cc
                case  0xB8: case 0xB9: case 0xBA:            // BSFR,cc
                case  0xD8: case 0xD9: case 0xDA: case 0xDB: // BIRR,rn
                case  0xF8: case 0xF9: case 0xFA: case 0xFB: // BDRR,rn
                    REL_EA_TRACE();
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                acase 0x1B:                                  // BCTR,un
                    REL_EA_TRACE();
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                    disflag[iar] |= DISFLAG_BREAK;
                    done = TRUE;
                acase 0x1C: case 0x1D: case 0x1E:            // BCTA,cc
                case  0x3C: case 0x3D: case 0x3E: case 0x3F: // BSTA,cc
                case  0x5C: case 0x5D: case 0x5E: case 0x5F: // BRNA,rn
                case  0x7C: case 0x7D: case 0x7E: case 0x7F: // BSNA,rn
                case  0x9C: case 0x9D: case 0x9E:            // BCFA,cc
                case  0xBC: case 0xBD: case 0xBE:            // BSFA,cc
                case  0xDC: case 0xDD: case 0xDE: case 0xDF: // BIRA,rn
                case  0xFC: case 0xFD: case 0xFE: case 0xFF: // BDRA,rn
                    BRA_EA_TRACE(TRUE);
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                acase 0x1F:                                  // BCTA,un
                    BRA_EA_TRACE(TRUE);
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                    disflag[iar] |= DISFLAG_BREAK;
                    done = TRUE;
                acase 0x90: case 0x91: case 0xB6: case 0xB7: // illegal
                case  0xC4: case 0xC5: case 0xC6: case 0xC7: // instructions
                    disflag[iar] |= DISFLAG_ILLEGAL;
                    done = TRUE;
                acase 0x9B:                                  // ZBRR
                    ZERO_EA_TRACE(TRUE);
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                    disflag[iar] |= DISFLAG_BREAK;
                    done = TRUE;
                acase 0x9F:                                  // BXA,r3
                    if (OPERAND & 0x80)
                    {   disflag[iar] |= DISFLAG_INDIRECT;
                        // we don't thread it because of the use of r3
                    }
                    disflag[iar] |= DISFLAG_BREAK | DISFLAG_CALCULATED;
                    done = TRUE;
                acase 0xBB:                                  // ZBSR
                    ZERO_EA_TRACE(TRUE);
                    if (OPERAND & 0x80)
                    {   if ((memflags[tea] & NOWRITE) && (memflags[WRAPTEA(1)] & NOWRITE))
                        {   disflag[tea] |= DISFLAG_CODELABEL;
                            threadlist[threads++] = (UWORD) tea;
                        } else
                        {   disflag[iar] |= DISFLAG_INDIRECT;
                    }   }
                    else
                    {   disflag[tea] |= DISFLAG_CODELABEL;
                        threadlist[threads++] = (UWORD) tea;
                    }
                acase 0xBF:                                  // BSXA,r3
                    if (OPERAND & 0x80)
                    {   disflag[iar] |= DISFLAG_INDIRECT;
                        // we don't thread it because of the use of r3
                    }
                    disflag[iar] |= DISFLAG_CALCULATED;
                }
                iar += table_size_2650[opcode];
        }   }
        while (!done);
    }

    // 2nd pass

    for (i = 0; i <= 32767; i++)
    {   if (disflag[i] & DISFLAG_CODELABEL)
        {   // assert(disflag[i] & DISFLAG_OPCODE);
            if (number_to_friendly(i, (STRPTR) friendly, FALSE, 0, 15, FALSE) == EOS)
            {   if (machine != INSTRUCTOR && i == 0)
                {   adduserlabel("BOOT", (UWORD) i, CODE);
                } elif (i == intaddr)
                {   adduserlabel("INTERRUPT", (UWORD) i, CODE);
                } elif (i == (startaddr_h * 256) + startaddr_l)
                {   adduserlabel("GAME", (UWORD) i, CODE);
                } else
                {   sprintf((char*) friendly, "L%04X", i);
                    adduserlabel((STRPTR) friendly, (UWORD) i, CODE);
        }   }   }
        elif (disflag[i] & DISFLAG_DATA)
        {   if (number_to_friendly(i, (STRPTR) friendly, FALSE, 0, 15, FALSE) == EOS)
            {   {   sprintf((char*) friendly, "X%04X", i);
                    adduserlabel((STRPTR) friendly, (UWORD) i, DATA);
        }   }   }
        elif (disflag[i] & DISFLAG_POINTER)
        {   if (number_to_friendly(i, (STRPTR) friendly, FALSE, 0, 15, FALSE) == EOS)
            {   {   sprintf((char*) friendly, "P%04X", i);
                    adduserlabel((STRPTR) friendly, (UWORD) i, POINTER);
    }   }   }   }

    // This pass identifies used labels so we don't put them in the EQUate list

    for (i = 0; i < EQUIVALENTS; i++)
    {   equivalents[i].listed = FALSE;
    }
    for (i = 0; i < SYMLABELS_MAX; i++)
    {   symlabel[i].listed = FALSE;
    }
    for (i = address1; i <= address2; i++)
    {   if (disflag[i] & (DISFLAG_CODELABEL | DISFLAG_DATA))
        {   DISCARD number_to_friendly(i, (STRPTR) friendly, FALSE, 0, 15, FALSE);
            if (foundequiv >= ONE_MILLION)
            {   symlabel[foundequiv - ONE_MILLION].listed = TRUE;
            } elif (foundequiv != -1)
            {   equivalents[foundequiv].listed = TRUE;
    }   }   }

    if (filename[0])
    {   fixextension(filekind[KIND_ASM].extension[0], filename, TRUE, "");
        cd_projects();
        if (!(DisHandle = fopen(filename, "wt")))
        {   zprintf(TEXTPEN_ERROR, "Can't open %s for output!\n", filename);
            // we still emit to the screen anyway
    }   }

    datestamp2();
    if (DisHandle)
    {   zprintf(TEXTPEN_CLIOUTPUT, ";%s\n", filename);
    }
    zprintf(TEXTPEN_CLIOUTPUT, ";Disassembled by %s at %s\n", hostmachines[machine].titlebartext, datetimestring);
    zprintf(TEXTPEN_CLIOUTPUT, ";Platform: %s\n", memmapinfo[memmap].name);
    zprintf(TEXTPEN_CLIOUTPUT, ";Size:     %d bytes ($%04X..$%04X)\n\n", (int) address2 - address1 + 1, address1, address2);

    if (style == STYLE_OLDCALM || style == STYLE_NEWCALM)
    {   doasmhdr(".EQU");
        zprintf(TEXTPEN_TRACE, "\n        .LOC    $%X\n\n", address1);
    } else
    {   doasmhdr("EQU");
        if (style == STYLE_IEEE)
        {   zprintf(TEXTPEN_TRACE, "\n        ORG    $%X\n\n", address1);
        } else
        {   zprintf(TEXTPEN_TRACE, "\n        ORG   $%X\n\n", address1);
    }   }

    iar = address1;
    do
    {   if (disflag[iar] & DISFLAG_OPCODE)
        {   disassemble_2650(iar, iar + table_size_2650[memory[iar]] - 1, FALSE);
            if (disflag[iar] & DISFLAG_INDETERMINATE)
            {   zprintf(TEXTPEN_COMMENT, ";Warning: indeterminate instruction!\n");
            }
            if (disflag[iar] & DISFLAG_INDIRECT)
            {   zprintf(TEXTPEN_COMMENT, ";Warning: indirect branch!\n");
            }
            if (disflag[iar] & DISFLAG_CALCULATED)
            {   zprintf(TEXTPEN_COMMENT, ";Warning: calculated branch!\n");
            }
            if (disflag[iar] & DISFLAG_BREAK) // this one must be last
            {   zprintf(TEXTPEN_COMMENT, "\n");
                // zprintf(TEXTPEN_COMMENT, ";Note: unconditional break.\n");
            }
            iar += table_size_2650[memory[iar]];
        } else
        {   if (number_to_friendly(iar, (STRPTR) friendly, FALSE, 0, 15, FALSE) != EOS)
            {   zprintf(TEXTPEN_LABEL, "%s: ;$%X\n", friendly, iar);
            }
            /* if
            (   (disflag[iar    ] & DISFLAG_ILLEGAL)
             || iar == 32767
             || (disflag[iar + 1] & (DISFLAG_OPCODE | DISFLAG_OPERAND))
            )
            { */
                switch (style)
                {
                case STYLE_SIGNETICS1:
                case STYLE_SIGNETICS2:
                    zprintf
                    (   TEXTPEN_TRACE,
                        "        DB      $%02X",
                        memory[iar]
                    );
                    if (verbosity == VERBOSITY_MAXIMUM)
                    {   zprintf
                        (   TEXTPEN_TRACE2,
                            "                                      ;  0,1 $%04X %02X\n",
                            iar,
                            memory[iar]
                        );
                    }
                acase STYLE_OLDCALM:
                case STYLE_NEWCALM:
                    zprintf
                    (   TEXTPEN_TRACE,
                        "        .DATA    16'%02X",
                        memory[iar]
                    );
                    if (verbosity == VERBOSITY_MAXIMUM)
                    {   zprintf
                        (   TEXTPEN_TRACE2,
                            "                                   ;  0,1 $%04X %02X\n",
                            iar,
                            memory[iar]
                        );
                    }
                acase STYLE_IEEE:
                    zprintf
                    (   TEXTPEN_TRACE,
                        "        DATA   H'%02X",
                        memory[iar]
                    );
                    if (verbosity == VERBOSITY_MAXIMUM)
                    {   zprintf
                        (   TEXTPEN_TRACE2,
                            "                                      ;  0,1 $%04X %02X\n",
                            iar,
                            memory[iar]
                        );
                    }
                }
                if (verbosity == VERBOSITY_MAXIMUM)
                {   show_comments(iar);
                }
                if (disflag[iar] & DISFLAG_ILLEGAL)
                {   zprintf(TEXTPEN_COMMENT, ";Warning: illegal instruction!\n");
                }
                iar++;
         /* } else
            {   if (style == STYLE_CALM)
                {   zprintf
                    (   TEXTPEN_TRACE,
                        "        .16     $%02X%02X",
                        opcode,
                        OPERAND
                    );
                } else
                {   zprintf
                    (   TEXTPEN_TRACE,
                        "        DW      $%02X%02X",
                        opcode,
                        OPERAND
                    );
                }
                if (verbosity == VERBOSITY_MAXIMUM)
                {   zprintf
                    (   TEXTPEN_TRACE2,
                        "                                    ;  0,2 $%04X %02X %02X\n",
                        iar,
                        opcode,
                        OPERAND
                    );
                }
                iar += 2;
            } */
    }   }
    while (iar <= address2);

    if (style == STYLE_OLDCALM || style == STYLE_NEWCALM)
    {   zprintf(TEXTPEN_TRACE, "\n        .END     $%04X\n", (startaddr_h * 256) + startaddr_l);
    } elif (style == STYLE_IEEE)
    {   zprintf(TEXTPEN_TRACE, "\n        END    $%04X\n"  , (startaddr_h * 256) + startaddr_l);
    } else
    {   zprintf(TEXTPEN_TRACE, "\n        END     $%04X\n" , (startaddr_h * 256) + startaddr_l);
    }

    if (filename[0])
    {   cd_progdir();
        if (DisHandle)
        {   DISCARD fclose(DisHandle);
            DisHandle = NULL;
    }   }

    disassembling = 0; // means tracing (or nothing)
    iar = preserveiar;
    psl = preservepsl;

    zprintf(TEXTPEN_CLIOUTPUT, "\n");
}

EXPORT void show_data_comment(int whichaddr, int mode, STRPTR stringptr)
{   FAST FLAG first;
    FAST int  i;

/* Mode 0: came from disasm.c
   Mode 1: came from = command
   Mode 2: came from make_#?tip() */

    // machine-specific data comments
    if (machines[machine].firstdatacomment != -1)
    {   first = TRUE;
        for (i = machines[machine].firstdatacomment; i <= machines[machine].lastdatacomment; i++)
        {   first = do_data_comment(i, whichaddr, mode, first, stringptr);
    }   }

    if (machine == BINBUG)
    {   if (firstdosdatacomment != -1)
        {   for (i = firstdosdatacomment; i <= lastdosdatacomment; i++)
            {   DISCARD do_data_comment(i, whichaddr, mode, FALSE, stringptr);
        }   }

        for (i = FIRSTACOSDATACOMMENT; i <= LASTACOSDATACOMMENT; i++)
        {   DISCARD do_data_comment(i, whichaddr, mode, FALSE, stringptr);
    }   }

    // game-specific data comments
    if (whichgame != -1 && known[whichgame].firstdatacomment != -1)
    {   for (i = known[whichgame].firstdatacomment + FIRSTGAMEDATACOMMENT; i <= known[whichgame].lastdatacomment + FIRSTGAMEDATACOMMENT; i++)
        {   DISCARD do_data_comment(i, whichaddr, mode, FALSE, stringptr);
}   }   }

MODULE FLAG do_data_comment(int whichcomment, int whichaddr, int mode, FLAG first, STRPTR stringptr)
{   FAST    int  j, k;
    PERSIST TEXT tempstring[512 + 1]; // PERSISTent so as not to blow the stack

    switch (mode)
    {
    case 0:
        if (datacomment[whichcomment].first == whichaddr)
        {   j = 0;
            do
            {   k = 0;
                do
                {   tempstring[k++] = datacomment[whichcomment].text[j++];
                } while (tempstring[k - 1] != '\n' && tempstring[k - 1] != EOS);
                if (tempstring[k - 1] == '\n')
                {   tempstring[k] = EOS; // don't increment k
                }
                zprintf(TEXTPEN_COMMENT, ";%s", tempstring);
            } while (tempstring[k - 1] != EOS);
            zprintf(TEXTPEN_COMMENT, "\n");
        }
    acase 1:
        if
        (   whichaddr >= datacomment[whichcomment].first
         && (   (datacomment[whichcomment].last >=  0 && whichaddr <= datacomment[whichcomment].last     )
             || (datacomment[whichcomment].last == -1 && whichaddr == datacomment[whichcomment].first    )
             || (datacomment[whichcomment].last == -2 && whichaddr <= datacomment[whichcomment].first + 1)
        )   )
        {   strcpy((char*) tempstring, datacomment[whichcomment].text);
            if (first)
            {   extracomment(whichcomment, whichaddr, tempstring);
                first = FALSE;
            }
            zprintf(TEXTPEN_CLIOUTPUT, "%s\n", tempstring);
        }
    acase 2:
        if
        (   whichaddr >= datacomment[whichcomment].first
         && (   (datacomment[whichcomment].last >=  0 && whichaddr <= datacomment[whichcomment].last     )
             || (datacomment[whichcomment].last == -1 && whichaddr == datacomment[whichcomment].first    )
             || (datacomment[whichcomment].last == -2 && whichaddr <= datacomment[whichcomment].first + 1)
        )   )
        {   sprintf(ENDOF(stringptr), "\n%s", datacomment[whichcomment].text);
    }   }

    return first;
}

EXPORT STRPTR labelstring2(TEXT whichkind)
{   // User-friendly strings
    switch (whichkind)
    {
    case CODE:    return LLL(MSG_CODE   , "code"   );
    case DATA:    return LLL(MSG_DATA   , "data"   );
    case POINTER: return LLL(MSG_POINTER, "pointer");
    default:      return LLL(MSG_UNKNOWN, "unknown");
}   }

EXPORT void doasmhdr(STRPTR equname)
{   FLAG first;
    int  i;

    first = TRUE;
    for (i = FIRSTCPUEQUIV; i <= LASTCPUEQUIV; i++)
    {   if (!equivalents[i].listed)
        {   if (first)
            {   first = FALSE;
                zprintf(TEXTPEN_COMMENT, ";CPU Equates--------------------------------------------------------------\n");
            }
            zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int) equivalents[i].address, labelstring2(equivalents[i].kind));
            // don't show data comments as these equates are not addresses
    }   }
    if (machines[machine].pvis)
    {   first = TRUE;
        for (i = FIRSTPVIEQUIV; i < FIRSTPVIEQUIV + (33 * machines[machine].pvis); i++)
        {   if (!equivalents[i].listed)
            {   if (first)
                {   first = FALSE;
                    zprintf(TEXTPEN_COMMENT, ";PVI Equates--------------------------------------------------------------\n");
                }
                zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int) pvibase + equivalents[i].address, labelstring2(equivalents[i].kind));
                show_data_comment((int) pvibase + equivalents[i].address, 0, NULL);
    }   }   }
    if (machines[machine].firstequiv != -1)
    {   first = TRUE;
        for (i = machines[machine].firstequiv; i <= machines[machine].lastequiv; i++)
        {   if (!equivalents[i].listed)
            {   if (first)
                {   first = FALSE;
                    zprintf(TEXTPEN_COMMENT, ";Machine Equates----------------------------------------------------------\n");
                }
                zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int)           equivalents[i].address, labelstring2(equivalents[i].kind));
                show_data_comment((int) equivalents[i].address, 0, NULL);
    }   }   }
    if (machine == BINBUG)
    {   if (firstdosequiv != -1)
        {   first = TRUE;
            for (i = firstdosequiv; i <= lastdosequiv; i++)
            {   if (!equivalents[i].listed)
                {   if (first)
                    {   first = FALSE;
                        zprintf(TEXTPEN_COMMENT, ";DOS Equates--------------------------------------------------------------\n");
                    }
                    zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int)           equivalents[i].address, labelstring2(equivalents[i].kind));
                    show_data_comment((int) equivalents[i].address, 0, NULL);
        }   }   }
        first = TRUE;
        for (i = FIRSTACOSEQUIV; i <= LASTACOSEQUIV; i++)
        {   if (!equivalents[i].listed)
            {   if (first)
                {   first = FALSE;
                    zprintf(TEXTPEN_COMMENT, ";ACOS Equates-------------------------------------------------------------\n");
                }
                zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int)           equivalents[i].address, labelstring2(equivalents[i].kind));
                show_data_comment((int) equivalents[i].address, 0, NULL);
    }   }   }
    if (whichgame != -1 && known[whichgame].firstequiv != -1)
    {   first = TRUE;
        for (i = FIRSTGAMEEQUIV + known[whichgame].firstequiv; i <= FIRSTGAMEEQUIV + known[whichgame].lastequiv; i++)
        {   if (!equivalents[i].listed)
            {   if (first)
                {   first = FALSE;
                    zprintf(TEXTPEN_COMMENT, ";Game Equates-------------------------------------------------------------\n");
                }
                zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n", equivalents[i].name, equname, (int)           equivalents[i].address, labelstring2(equivalents[i].kind));
                show_data_comment((int) equivalents[i].address, 0, NULL);
    }   }   }
    if (userlabels)
    {   first = TRUE;
        for (i = 0; i < userlabels; i++)
        {   if (!symlabel[i].listed)
            {   if (first)
                {   first = FALSE;
                    zprintf(TEXTPEN_COMMENT, ";User Equates-------------------------------------------------------------\n");
                }
                zprintf(    TEXTPEN_TRACE, "%-17s %s $%04X ;%s\n",    symlabel[i].name, equname, (int)           symlabel[i].address,    labelstring2(   symlabel[i].kind));
}   }   }   }

MODULE void show_code_comment(int whichaddr)
{   int i;

    // machine-specific code comments
    if (machines[machine].firstcodecomment != -1)
    {   for (i = machines[machine].firstcodecomment; i <= machines[machine].lastcodecomment; i++)
        {   if (whichaddr == codecomment[i].address)
            {   zprintf(TEXTPEN_COMMENT, ";%s\n", codecomment[i].text);
                break; // for speed
    }   }   }
    if (machine == BINBUG)
    {   if (firstdoscodecomment != -1)
        {   for (i = firstdoscodecomment; i <= lastdoscodecomment; i++)
            {   if (whichaddr == codecomment[i].address)
                {   zprintf(TEXTPEN_COMMENT, ";%s\n", codecomment[i].text);
                    break; // for speed
        }   }   }
        for (i = FIRSTACOSCODECOMMENT; i <= LASTACOSCODECOMMENT; i++)
        {   if (whichaddr == codecomment[i].address)
            {   zprintf(TEXTPEN_COMMENT, ";%s\n", codecomment[i].text);
                break; // for speed
    }   }   }

    // game-specific code comments
    if (whichgame != -1 && known[whichgame].firstcodecomment != -1)
    {   // assert(known[whichgame].lastcodecomment != -1);
        for (i = known[whichgame].firstcodecomment; i <= known[whichgame].lastcodecomment; i++)
        {   if (whichaddr == codecomment[i].address)
            {   zprintf(TEXTPEN_COMMENT, ";%s\n", codecomment[i].text);
                break; // for speed
}   }   }   }

MODULE void show_comments(int whichaddr)
{   show_code_comment(whichaddr);
    switch (machine)
    {
    case  ELEKTOR:              elektor_biosdetails(       whichaddr);
    acase PIPBUG:  case BINBUG: pipbin_biosdetails(        whichaddr);
    acase CD2650:               cd2650_biosdetails1(       whichaddr);
    acase PHUNSY:               phunsy_biosdetails(        whichaddr);
    acase SELBST:               selbst_biosdetails((memory[whichaddr    ] * 256)
                                                  + memory[whichaddr + 1]);
    acase TWIN:                 twin_biosdetails(          whichaddr);
    }
    show_data_comment(whichaddr, 0, NULL);
}

EXPORT void table_trace(void)
{   FAST    int   i;
    PERSIST UBYTE oldr[7] = { 0, 0, 0, 0, 0, 0, 0 },
                  oldpsu   = 0,
                  oldpsl   = 0;
    PERSIST UWORD oldiar   = 0;

    zprintf
    (   TEXTPEN_GREEN,
        "    "
    );

    for (i = 0; i < 7; i++)
    {   if (oldr[i] != r[i])
        {   zprintf(TEXTPEN_RED, "%02X ", r[i]);
            oldr[i] = r[i];
        } else
        {   zprintf(TEXTPEN_GREEN, "%02X ", r[i]);
    }   }

    if (oldpsu != psu)
    {   zprintf(TEXTPEN_RED, "%02X ", psu);
        oldpsu = psu;
    } else
    {   zprintf(TEXTPEN_GREEN, "%02X ", psu);
    }
    if (oldpsl != psl)
    {   zprintf(TEXTPEN_RED, "%02X ", psl);
        oldpsl = psl;
    } else
    {   zprintf(TEXTPEN_GREEN, "%02X ", psl);
    }

    oldiar += table_size_2650[opcode];

    if (oldiar != iar)
    {   zprintf(TEXTPEN_RED, "%04X\n", iar);
        oldiar = iar;
    } else
    {   zprintf(TEXTPEN_GREEN, "%04X\n", iar);
}   }

EXPORT void update_opcodes_engine(void)
{   if (supercpu)
    {   table_size_2650[0x10]               =
        table_size_2650[0x11]               = 3;
        table_duration_2650[0x00]           =
        table_duration_2650[0x01]           =
        table_duration_2650[0x02]           =
        table_duration_2650[0x03]           = // LODZ
        table_duration_2650[0x20]           =
        table_duration_2650[0x21]           =
        table_duration_2650[0x22]           =
        table_duration_2650[0x23]           = // EORZ
        table_duration_2650[0x40]           = // HALT (not confirmed on real hardware but seems likely)
        table_duration_2650[0x41]           =
        table_duration_2650[0x42]           =
        table_duration_2650[0x43]           = // ANDZ
        table_duration_2650[0x60]           =
        table_duration_2650[0x61]           =
        table_duration_2650[0x62]           =
        table_duration_2650[0x63]           = // IORZ
        table_duration_2650[0x80]           =
        table_duration_2650[0x81]           =
        table_duration_2650[0x82]           =
        table_duration_2650[0x83]           = // ADDZ
        table_duration_2650[0xA0]           =
        table_duration_2650[0xA1]           =
        table_duration_2650[0xA2]           =
        table_duration_2650[0xA3]           = // SUBZ
        table_duration_2650[0xC0]           = // NOP (confirmed on real hardware)
        table_duration_2650[0xC1]           =
        table_duration_2650[0xC2]           =
        table_duration_2650[0xC3]           = // STRZ
        table_duration_2650[0xE0]           =
        table_duration_2650[0xE1]           =
        table_duration_2650[0xE2]           =
        table_duration_2650[0xE3]           = 3; // COMZ
        table_duration_2650[0x10]           =
        table_duration_2650[0x11]           = 12;

        switch (style)
        {
        case STYLE_OLDCALM:
            opcodes[style][0x10].cc         = "CC = (*(abs) & $C0) >> 6;";
            opcodes[style][0x10].name       =
            opcodes[style][0x11].name       = "LOAD L";
            opcodes[style][0x10].format     = ",abs";
            opcodes[style][0x11].format     = "LOAD abs,L";
            opcodes[style][0x10].pseudocode = "L = *(abs);";
            opcodes[style][0x11].pseudocode = "*(abs) = L;";
            opcodes[style][0x10].fullname   = "Load L with *(abs)";
            opcodes[style][0x11].fullname   = "Load *(abs) with L";
            opcodes[style][0x10].wflags     =
            opcodes[style][0x11].rflags     = "CC, H, B, W, V, LOGICOMP, C";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, IOF, UF1, UF2, STACK";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, IOF, UF1, UF2, STACK";
            opcodes[style][0x74].pseudocode = "U &= ~(imm & %01111111);";
            opcodes[style][0x76].pseudocode = "U |= imm & %01111111;";
            opcodes[style][0x92].pseudocode = "U = (A & %01111111);";
        acase STYLE_NEWCALM:
            opcodes[style][0x10].cc         = "CC = (*(abs) & $C0) >> 6;";
            opcodes[style][0x10].name       =
            opcodes[style][0x11].name       = "MOVE";
            opcodes[style][0x10].format     = "MOVE abs,PSL";
            opcodes[style][0x11].format     = "MOVE PSL,abs";
            opcodes[style][0x10].pseudocode = "PSL = *(abs);";
            opcodes[style][0x11].pseudocode = "*(abs) = PSL;";
            opcodes[style][0x10].fullname   = "Load PSL with *(abs)";
            opcodes[style][0x11].fullname   = "Load *(abs) with PSL";
            opcodes[style][0x10].wflags     =
            opcodes[style][0x11].rflags     = "CC, H, B, W, V, LOGICOMP, C";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, IOF, UF1, UF2, STACK";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, IOF, UF1, UF2, STACK";
            opcodes[style][0x74].pseudocode = "PSU &= ~(imm & %01111111);";
            opcodes[style][0x76].pseudocode = "PSU |= imm & %01111111;";
            opcodes[style][0x92].pseudocode = "PSU = (r0 & %01111111);";
        acase STYLE_IEEE:
            opcodes[style][0x10].cc         = "CC = (*(abs) & $C0) >> 6;";
            opcodes[style][0x10].name       = "LD L";
            opcodes[style][0x11].name       = "ST L";
            opcodes[style][0x10].format     = ",abs";
            opcodes[style][0x11].format     = ",abs";
            opcodes[style][0x10].pseudocode = ".L = *(abs);";
            opcodes[style][0x11].pseudocode = "*(abs) = .L;";
            opcodes[style][0x10].fullname   = "Load .L with *(abs)";
            opcodes[style][0x11].fullname   = "Store .L into *(abs)";
            opcodes[style][0x10].wflags     =
            opcodes[style][0x11].rflags     = "CC, H, B, W, V, LOGICOMP, C";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, I, UF1, UF2, STACK";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, I, UF1, UF2, STACK";
            opcodes[style][0x74].pseudocode = ".U &= ~(imm & %01111111);";
            opcodes[style][0x76].pseudocode = ".U |= imm & %01111111;";
            opcodes[style][0x92].pseudocode = ".U = (A & %01111111);";
        adefault:
            opcodes[style][0x10].cc         = "CC = (*($aaaa) & $C0) >> 6;";
            opcodes[style][0x10].name       = "LDPL";
            opcodes[style][0x11].name       = "STPL";
            opcodes[style][0x10].format     =
            opcodes[style][0x11].format     = "$aaaa";
            opcodes[style][0x10].pseudocode = "PSL = *($aaaa);";
            opcodes[style][0x11].pseudocode = "*($aaaa) = PSL;";
            opcodes[style][0x10].fullname   = "Load Program Status, Lower, Absolute";
            opcodes[style][0x11].fullname   = "Store Program Status, Lower, Absolute";
            opcodes[style][0x10].wflags     =
            opcodes[style][0x11].rflags     = "CC, IDC, RS, WC, OVF, COM, C";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "S, F, II, UF1, UF2, SP";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "F, II, UF1, UF2, SP";
            opcodes[style][0x74].pseudocode = "PSU &= ~($vv & %01111111);"; // CPSU
            opcodes[style][0x76].pseudocode = "PSU |= $vv & %01111111;"; // PPSU
            opcodes[style][0x92].pseudocode = "PSU = (r0 & %01111111);"; // LPSU
    }   }
    else
    {   psu &= 0xE7; // clear UF1 and UF2

        table_size_2650[0x10]                = (machine == INTERTON) ? 3 : 1;
        table_size_2650[0x11]                = 1;
        table_duration_2650[0x00]            =
        table_duration_2650[0x01]            =
        table_duration_2650[0x02]            =
        table_duration_2650[0x03]            = // LODZ
        table_duration_2650[0x10]            = // LDPL
        table_duration_2650[0x11]            = // STPL
        table_duration_2650[0x20]            =
        table_duration_2650[0x21]            =
        table_duration_2650[0x22]            =
        table_duration_2650[0x23]            = // EORZ
        table_duration_2650[0x40]            = // HALT
        table_duration_2650[0x41]            =
        table_duration_2650[0x42]            =
        table_duration_2650[0x43]            = // ANDZ
        table_duration_2650[0x60]            =
        table_duration_2650[0x61]            =
        table_duration_2650[0x62]            =
        table_duration_2650[0x63]            = // IORZ
        table_duration_2650[0x80]            =
        table_duration_2650[0x81]            =
        table_duration_2650[0x82]            =
        table_duration_2650[0x83]            = // ADDZ
        table_duration_2650[0xA0]            =
        table_duration_2650[0xA1]            =
        table_duration_2650[0xA2]            =
        table_duration_2650[0xA3]            = // SUBZ
        table_duration_2650[0xC0]            = // NOP
        table_duration_2650[0xC1]            =
        table_duration_2650[0xC2]            =
        table_duration_2650[0xC3]            = // STRZ
        table_duration_2650[0xE0]            =
        table_duration_2650[0xE1]            =
        table_duration_2650[0xE2]            =
        table_duration_2650[0xE3]            = 6; // COMZ

        opcodes[style][0x10].name       =
        opcodes[style][0x11].name       = "-------";
        opcodes[style][0x10].format     =
        opcodes[style][0x11].format     = "";
        opcodes[style][0x10].pseudocode =
        opcodes[style][0x11].pseudocode = "?";
        opcodes[style][0x10].fullname   =
        opcodes[style][0x11].fullname   = "-";
        opcodes[style][0x10].cc         = "Undefined";
        opcodes[style][0x10].wflags     =
        opcodes[style][0x11].rflags     = "None";

        switch (style)
        {
        case STYLE_OLDCALM:
            opcodes[style][0x74].pseudocode = "U &= ~(imm & %01100111);";
            opcodes[style][0x76].pseudocode = "U |= imm & %01100111;";
            opcodes[style][0x92].pseudocode = "U = (A & %01100111);";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, IOF, STACK";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, IOF, STACK";
        acase STYLE_NEWCALM:
            opcodes[style][0x74].pseudocode = "PSU &= ~(imm & %01100111);";
            opcodes[style][0x76].pseudocode = "PSU |= imm & %01100111;";
            opcodes[style][0x92].pseudocode = "PSU = (r0 & %01100111);";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, IOF, SP";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, IOF, SP";
        acase STYLE_IEEE:
            opcodes[style][0x74].pseudocode = ".U &= ~(imm & %01100111);";
            opcodes[style][0x76].pseudocode = ".U |= imm & %01100111;";
            opcodes[style][0x92].pseudocode = ".U = (.0 & %01100111);";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "INPUT, OUTPUT, I, STACK";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "OUTPUT, I, STACK";
        adefault:
            opcodes[style][0x74].pseudocode = "PSU &= ~($vv & %01100111);";
            opcodes[style][0x76].pseudocode = "PSU |= $vv & %01100111;";
            opcodes[style][0x92].pseudocode = "PSU = (r0 & %01100111);";
            opcodes[style][0x12].rflags     =
            opcodes[style][0xB4].rflags     = "S, F, II, SP";
            opcodes[style][0x74].wflags     =
            opcodes[style][0x76].wflags     =
            opcodes[style][0x92].wflags     = "F, II, SP";
}   }   }

MODULE void extracomment(int whichcomment, int address, STRPTR stringptr)
{   switch (whichcomment)
    {
    case  355: sprintf(ENDOF(stringptr), " (X=%d,Y=%d)", (address & 0xF),  (address - 0x1800) / 16      ); // upper display (Arcadia)
    acase 382: sprintf(ENDOF(stringptr), " (X=%d,Y=%d)", (address & 0xF), ((address - 0x1A00) / 16) + 13); // lower display (Arcadia)
}   }

EXPORT void dec_to_bin(UBYTE number)
{   FAST int i,
             length;

    if (style == STYLE_SIGNETICS1 || style == STYLE_SIGNETICS2)
    {   v[0] = '%';
        // v[1] = EOS;
        length = 1;
    } else
    {   strcpy(v, binchars[style]);
        length = (int) strlen(v);
    }
    for (i = 0; i < 8; i++)
    {   v[length + i] = (number & (0x80 >> i)) ? '1' : '0';
    }
    v[length + 8] = EOS;

    v_pse[0] = '%';
    for (i = 0; i < 8; i++)
    {   v_pse[1  + i] = (number & (0x80 >> i)) ? '1' : '0';
    }
    v_pse[     9] = EOS;
}

EXPORT void dec_to_hex(UBYTE number)
{   if (number <= 9)
    {   v[0] = v_pse[0] = '0' + number;
        v[1] = v_pse[1] = EOS;
    } else
    {   if (style == STYLE_SIGNETICS1 || style == STYLE_SIGNETICS2)
        {   sprintf(v, "$%X", (unsigned int) number); // could use 'H' but $ is better
        } else
        {   sprintf(v, "%s%X", hexchars[style], (unsigned int) number);
        }
        sprintf(v_pse, "$%X", (unsigned int) number);
}   }
