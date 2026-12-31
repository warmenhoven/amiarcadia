// INCLUDES---------------------------------------------------------------

#ifdef WIN32
    #include "ibm.h"
    #define EXEC_TYPES_H
    #include "resource.h"
    #include <commctrl.h>
    #include "RA_Interface.h"
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef WIN32
    #include <conio.h>
#endif

#ifdef AMIGA
    #include <math.h>

    #include <intuition/intuition.h>
    #include <intuition/intuitionbase.h>
    #define ALL_REACTION_CLASSES
    #define ALL_REACTION_MACROS
    #include <reaction/reaction.h>
    #include <proto/graphics.h>
    #include <proto/intuition.h>
    #include <proto/locale.h>
    #include <gadgets/colorwheel.h>
    #include <gadgets/gradientslider.h>
#endif

#ifndef PI
    #define PI 3.141592653589793
#endif

#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"
#ifdef AMIGA
    #include "amiga.h"
#endif

#include "engine3.h"

// DEFINES----------------------------------------------------------------

// #define DISKLINE
// whether to show exact head position as a radial line (but leaves crap
// onscreen in some situations) (WinArcadia only)

// #define TESTSECTORLAYOUT
// whether to show sectorpoint coords for fine-tuning of values
// (WinArcadia only)

// #defined COLOURSTATUSBAR
// whether to colourize the (entire) status bar according to the floppy
// drive mode (WinArcadia only)

// #define SHOWEDGES
// whether to show the edges of the papertape

// #define MONOPCODECOLOURS
// whether to show the colour of the current instruction in the monitor
// by filling the opcode gadget background (disabled by default as the
// flashing would annoy some users) (AmiArcadia only)

// #define TOURNAMENTHISCORES
// whether high scores should be cleared to Basque Tournament records
// (otherwise to zero)

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT UBYTE   guestkey                 = NC,
               ininterrupt,
               startaddr_h,
               startaddr_l;
EXPORT FLAG    paperreaderenabled,
               paperpunchenabled,
               reghost                  = FALSE,
               resetdisabled;
EXPORT TEXT    controltip[5][64 + 1],
               fn_tape[4][MAX_PATH + 1] = { "", "", "", "" },
               groupsep                 = ',',
               gtempstring[1024],
               papertapetitlestring[40 + MAX_PATH + 1],
               sprad[16][5 + 1],
               spritename[SPRITENAMELENGTH],
               tapeposstring[13 + 1], // enough for "MMM:SS.123456"
               tapetitlestring[40 + MAX_PATH + 1];
EXPORT UWORD   hostkey                  = (UWORD) -1,
               screen_iar[BOXWIDTH][BOXHEIGHT];
EXPORT ULONG   oldcycles,
               regionlevel;
EXPORT int     belling[2],
               drive_mode,
               firstrow                 = 26,
               lastrow                  = -1,
               lastcodecomment          = -1,
               n1, n2, n3, n4,
               palettepen               = 0,
               p1bgcol[4],
               p2bgcol[4],
               p1sprcol[6],
               p2sprcol[6],
               pvibase,
               queuepos                 = 0,
               rastn                    = INVALIDRASTER,
               runtorastline            = FALSE,
               runtointerrupt           = FALSE,
               runtoloopend             = FALSE,
               tt_kybdstate,
               udgflips                 = 0,
               whichkeyrect,
               ZIPBufferSize;
EXPORT STRPTR  ZIPBufferPtr;
EXPORT struct DriveStruct drive[DRIVES_MAX];
EXPORT const int guest_to_ansi_colour[8] =
{   7, // white
    3, // yellow
    5, // purple
    1, // red
    6, // cyan
    2, // green
    4, // blue
    7, // black (-> white)
};

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       ASCREEN                  screen[BOXWIDTH][BOXHEIGHT];
IMPORT       int                      absxmin, absxmax,
                                      absymin, absymax,
                                      ambient,
                                      ax[2], // analog paddle X-coords
                                      ay[4], // analog paddle Y-coords
                                      binbug_baudrate,
                                      binbug_biosver,
                                      cd2650_biosver,
                                      cd2650_vdu,
                                      colourset,
                                      cpl,
                                      cpux,
                                      cpuy,
                                      darkenbg,
                                      drawmode,
                                      editscreen,
                                      elektor_biosver,
                                      exactspeed,
                                      fastselbst,
                                      filesize,
                                      flagline,
                                      fullscreen,
                                      game,
                                      interrupt_2650,
                                      key1,
                                      key2,
                                      key3,
                                      key4,
                                      keymap,
                                      limitrefreshes,
                                      lowercase,
                                      machine,
                                      memmap,
                                      nextinst,
                                      offset,
                                      other_slice,
                                      pipbug_baudrate,
                                      pipbug_biosver,
                                      pipbug_periph,
                                      pipbug_vdu,
                                      phunsy_biosver,
                                      ponghertz,
                                      post,
                                      ppc,
                                      queuekeystrokes,
                                      recmode,
                                      regionstart,
                                      rotating,
                                      si50_id,
                                      si50_io,
                                      si50_is,
                                      selbst_biosver,
                                      sensitivity[2],
                                      showdebugger[2],
                                      showstatusbars[2],
                                      size,
                                      slice_2650,
                                      speedup,
                                      spriteflip,
                                      spriteflips,
                                      sprviewcolour,
                                      timeunit,
                                      trace,
                                      tt_scrn,
                                      udcflip,
                                      usecsperframe[2],
                                      userlabels,
                                      usestubs,
                                      viewingdrive,
                                      viewingsprite,
                                      wheremusicmouse[2],
                                      whichcpu,
                                      whichgame,
                                      whichoverlay,
                                      whosemouse,
                                      wide,
                                      wsm;
IMPORT       FLAG                     bangercharging,
                                      multisprite[4],
                                      priflag[32],
                                      protect[4],
                                      softrept;
IMPORT       SBYTE                    galaxia_scrolly;
IMPORT       UBYTE                    acca,
                                      accb,
                                      awga_collide,
                                      banked,
                                      binbug_joyunit,
                                      blank,
                                      bp_2nd[32768],
                                      cc,
                                      cd2650_chars_bmp[128][10],
                                      coinignore,
                                      coverage_io[258],
                                      editcolour,
                                      glow,
                                      guestvolume[GUESTCHANNELS],
                                      KeyMatrix[SCANCODES / 8],
                                      keys_column[7],
                                      memory[32768],
                                      other_ininterrupt,
                                      psg_reg1,
                                      psg_reg2,
                                      psl, other_psl,
                                      psu, other_psu,
                                      q_bank[16][16384],
                                      r[7], other_r[7],
                                      s_tapeport,
                                      tapebyte,
                                      tapeskewage,
                                      tone,
                                      tt_kybdcode,
                                      u_bank[16][2048],
                                      vdu[MAX_VDUCOLUMNS][MAX_VDUROWS];
IMPORT       UWORD                    console[4],
                                      guestpitch[GUESTCHANNELS],
                                      iar, other_iar,
                                      ix,
                                      mirror_r[32768],
                                      mirror_w[32768],
                                      oldiar,
                                      pc,
                                      ras[8], other_ras[8],
                                      sp,
                                      temp_console[4],
                                      temp_keypads[2][NUMKEYS];
IMPORT       ULONG                    analog,
                                      arcadia_bigctrls,
                                      arcadia_viewcontrolsas,
                                      asicreads[32768],
                                      asicwrites[32768],
                                      coverage[32768],
                                      cpb,
                                      cycles_2650,
                                      elektor_bigctrls,
                                      frames,
                                      interton_bigctrls,
                                      keyframes[SCANCODES],
                                      lb_snd,
                                      mikit_bigctrls,
                                      papertapelength[2],
                                      papertapeprotect[2],
                                      papertapewhere[2],
                                      paused,
                                      pong_machine,
                                      pong8550_viewcontrolsas,
                                      pong8600_viewcontrolsas,
                                      region,
                                      samplewhere,
                                      si50_bigctrls,
                                      swapped,
                                      tape_hz,
                                      tapewriteprotect,
                                      tt_kybdtill,
                                      tt_scrntill,
                                      turbo,
                                      viewmemas,
                                      viewmemas2;
IMPORT       TEXT                     file_game[MAX_PATH + 1],
                                      fn_asm[MAX_PATH + 1],
                                      MemoryStr[MEMGADGETS][2 + 1],
                                      olduserinput[HISTORYLINES][MAX_PATH + 80 + 1],
                                      thequeue[QUEUESIZE],
                                      userinput[MAX_PATH + 80 + 1];
IMPORT       STRPTR                   colournames[GUESTCOLOURS + 1];
IMPORT       MEMFLAG                  memflags[ALLTOKENS];
IMPORT       UBYTE*                   IOBuffer;
IMPORT       FILE                    *MacroHandle,
                                     *TapeHandle;
IMPORT       struct CanvasStruct      canvas[CANVASES]; // needed for DRAWAXES
IMPORT       struct ConditionalStruct wp[ALLTOKENS];
IMPORT       struct HiScoreStruct     hiscore[HISCORES];
IMPORT       struct HostMachineStruct hostmachines[MACHINES];
IMPORT       struct IdealStruct       idealfreq_ntsc[256],
                                      idealfreq_pal[256];
IMPORT       struct IOPortStruct      ioport[258];
IMPORT       struct KeyNameStruct     keyname[SCANCODES];
IMPORT       struct MachineStruct     machines[MACHINES];
IMPORT       struct MemMapInfoStruct  memmapinfo[MEMMAPS];
IMPORT       struct OpcodeStruct      opcodes_2650[2][256];
IMPORT       struct PathStruct        paths[PATHS];
IMPORT       struct RTCStruct         rtc;
IMPORT       struct SubWindowStruct   subwin[SUBWINDOWS];
IMPORT       struct VariantStruct     variantinfo[VARIANTS];
IMPORT const TEXT                     arcadia_chars[64 + 1],
                                      elektor_chars1[256 + 1];
IMPORT const UBYTE                    arcadia_pdg[2][64][8],
                                      dg640_chars[128][DG640_CHARHEIGHT],
                                      from_a[2][24],
                                      phunsy_chars[128][8],
                                      phunsy_gfx[16][8],
                                      table_opcolours_2650[2][256];
IMPORT const UWORD                    pvi_spritedata[4];
IMPORT const ULONG                    defpencolours[COLOURSETS][GUESTCOLOURS];
IMPORT const struct CodeCommentStruct codecomment[];
IMPORT const struct KeyInfoStruct     keyinfo[KEYINFOS][KEYS];
IMPORT const struct KindStruct        filekind[KINDS];
IMPORT const struct KnownStruct       known[KNOWNGAMES];
IMPORT const struct LBNoteStruct      lb_note[13 + 1];
IMPORT const int                      from_astrowars_spr[8],
                                      from_galaxia_spr[8],
                                      from_lb_spr[8],
                                      from_malzak_spr[8],
                                      memmap_to_smlimage[MEMMAPS],
                                      to_galaxia_spr[8];
IMPORT const STRPTR                   ccstring[4][4];
#ifdef AMIGA
    IMPORT       FLAG                  capslock;
    IMPORT       UBYTE                 bytepens[PENS];
    IMPORT       LONG                  emupens[EMUBRUSHES],
                                       guestpens[GUESTCOLOURS];
    IMPORT       ULONG                 longpens[PENS],
                                       pending,
                                       viewpadsas2;
    IMPORT       int                   foundgames,
                                       morphos,
                                       pipbug_vdu,
                                       showsidebars[2],
                                       throb;
    IMPORT       struct Catalog*       CatalogPtr;
    IMPORT       struct IntuitionBase* IntuitionBase;
    IMPORT       struct Screen*        ScreenPtr;
    IMPORT       struct Window        *MagnifierWindowPtr,
                                      *MainWindowPtr;
    IMPORT       struct PaletteStruct  pencolours[COLOURSETS][PENS];
    IMPORT       struct Gadget*        gadgets[GIDS];
    IMPORT const int                   guest_to_emupen[8];
#endif
#ifdef WIN32
    IMPORT       FLAG                  capslock,
                                       incli,
                                       repaintmemmap;
    IMPORT       UBYTE                 fgtable[BOXHEIGHT][BOXWIDTH];
    IMPORT       int                   CatalogPtr, // APTR doesn't work
                                       cheevos;
    IMPORT       float                 dividend;
    IMPORT       HBRUSH                hBrush[EMUBRUSHES],
                                       hSpriteBrush[9];
    IMPORT       HDC                   MusicRastPtr,
                                       StaveRastPtr;
    IMPORT       HICON                 bigicon,
                                       smlicon;
    IMPORT       HMENU                 MenuPtr;
    IMPORT       HWND                  MagnifierWindowPtr,
                                       MainWindowPtr;
    IMPORT       UINT                  storedcode,
                                       storedaltcode,
                                       storedmenu1,
                                       storedmenu2;
    IMPORT       ULONG                 pencolours[COLOURSETS][PENS];
    IMPORT       STRPTR                colourname[8];
    IMPORT       HINSTANCE             InstancePtr;
    IMPORT const STRPTR                waveshape[16];
    IMPORT const struct MemMapToStruct memmap_to[MEMMAPS];
#endif
#ifdef _WIN64
    IMPORT       int                   fujinet;
#endif

IMPORT void (* drawpixel) (int x, int y, int colour);

// MODULE VARIABLES-------------------------------------------------------

MODULE       UBYTE  memorycontents[MEMGADGETS],
                    spritecontents[16];
MODULE       SBYTE  newpsgnote[7],
                    oldpsgnote[7];
#ifdef WIN32
    MODULE   FLAG   capslockdown = FALSE;
#endif

/* MODULE STRUCTURES------------------------------------------------------

(None)

MODULE ARRAYS-------------------------------------------------------------

(None)

MODULE FUNCTIONS------------------------------------------------------- */

// music subwindow support
MODULE void ghost_notes(void);

#ifdef AMIGA
    MODULE FLAG alt(void);
#endif

// CODE-------------------------------------------------------------------

EXPORT void change_machine(int whichmachine, int whichmemmap, FLAG user)
{   int  i,
         oldwide,
         oldwidth, oldheight,
         x, y;
#ifdef WIN32
    int  consoleid;
    FLAG oldcheevos;
#endif

#ifdef WIN32
    if (cheevos)
    {
#ifdef LOGCHEEVOS
        zprintf(TEXTPEN_VERBOSE, "RA_ConfirmLoadNewRom(FALSE)\n");
#endif
        if (!RA_ConfirmLoadNewRom(FALSE))
        {   return;
    }   }

    storedcode    =
    storedaltcode =  0;
    storedmenu1   =
    storedmenu2   = -1;
#endif

    if (user)
    {   filesize  =  0;
        game      = FALSE;
        whichgame = -1;
        if (usestubs)
        {   switch (whichmachine)
            {
            case  ARCADIA:  whichgame  = ARCADIASTUBPOS;
            acase INTERTON: whichgame  = INTERTONSTUBPOS;
    }   }   }
    elif (whichgame == 65535)
    {   whichgame = -1; // important!
    }

    for (x = 0; x < BOXWIDTH; x++)
    {   for (y = 0; y < BOXHEIGHT; y++)
        {   screen[x][y] = GREY1;
#ifdef WIN32
            fgtable[y][x] = 0;
#endif
    }   }

    oldwidth   = machines[machine].width;
    oldheight  = machines[machine].height;
    oldwide    = wide;

    malzak_savenvram();

    if (memmap != whichmemmap)
    {   macro_stop();
        sound_off(FALSE);
        ff_off(0);
        ff_off(1);
        printer_savepartial(0);
        printer_savepartial(1);
        drawmode = 0;

        machine   = whichmachine;
        memmap    = whichmemmap;
        if (machine != ARCADIA && machine != PONG)
        {   region = (ULONG) machines[machine].region;
        }
        wide = machines[machine].wide;
        calc_margins(); // this sets machines[machine].width and machines[machine].height
    }

#ifdef WIN32
    oldcheevos = cheevos;
    if (machine != ARCADIA && machine != INTERTON && machine != ELEKTOR)
    {   cheevos = FALSE;
    }
#endif

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Autosensed game #%d.\n", whichgame);
#endif
    configure();

    if (machines[machine].drives < 1)
    {   drive[0].inserted = FALSE;
    }
    if (machines[machine].drives < 2)
    {   drive[1].inserted = FALSE;
    }
    if (machines[machine].drives < 3)
    {   drive[2].inserted = FALSE;
    }
    if (machines[machine].drives < 4)
    {   drive[3].inserted = FALSE;
    }

    edit_screen_sanitize();

    // for nothing
    idealfreq_ntsc[0x18].hertz     = idealfreq_pal[0x18].hertz     = HZ_DS4;
    idealfreq_ntsc[0x18].name      = idealfreq_pal[0x18].name      = "D#4";
    idealfreq_ntsc[0x18].whichnote = idealfreq_pal[0x18].whichnote = NOTE_DS4;
    idealfreq_ntsc[0x18].midi      = idealfreq_pal[0x18].midi      = MIDI_DS4;
    notes[NOTE_DS4].ntscval = notes[NOTE_DS4].palval = 0x18;

    // for Super Bug
    idealfreq_ntsc[0x19].hertz     = idealfreq_pal[0x19].hertz     = HZ_D4;
    idealfreq_ntsc[0x19].name      = idealfreq_pal[0x19].name      = "d4";
    idealfreq_ntsc[0x19].whichnote = idealfreq_pal[0x19].whichnote = NOTE_D4;
    idealfreq_ntsc[0x19].midi      = idealfreq_pal[0x19].midi      = MIDI_D4;

    // for Super Bug
    idealfreq_ntsc[0x1B].hertz     = idealfreq_pal[0x1B].hertz     = HZ_CS4;
    idealfreq_ntsc[0x1B].name      = idealfreq_pal[0x1B].name      = "C#4";
    idealfreq_ntsc[0x1B].whichnote = idealfreq_pal[0x1B].whichnote = NOTE_CS4;
    idealfreq_ntsc[0x1B].midi      = idealfreq_pal[0x1B].midi      = MIDI_CS4;
    notes[NOTE_CS4].ntscval = notes[NOTE_CS4].palval = 0x1B;

    // for American Football
    idealfreq_ntsc[0x28].hertz     = idealfreq_pal[0x28].hertz     = HZ_G3;
    idealfreq_ntsc[0x28].name      = idealfreq_pal[0x28].name      = "g3";
    idealfreq_ntsc[0x28].whichnote = idealfreq_pal[0x28].whichnote = NOTE_G3;
    idealfreq_ntsc[0x28].midi      = idealfreq_pal[0x28].midi      = MIDI_G3;

    if (MainWindowPtr)
    {   close_subwindows(FALSE); // must be done before foo_setmemmap()!
    }

    for (i = 32 * KILOBYTE; i < ALLTOKENS; i++) // [0..32767] are handled by foo_setmemmap()
    {   memflags[i] = 0;
    }

    switch (machine)
    {
    case  ARCADIA:     arcadia_setmemmap();
    acase INTERTON:   interton_setmemmap();
    acase ELEKTOR:     elektor_setmemmap();
    acase PIPBUG:       pipbug_setmemmap();
    acase BINBUG:       binbug_setmemmap();
    acase INSTRUCTOR:     si50_setmemmap();
    acase TWIN:           twin_setmemmap();
    acase CD2650:       cd2650_setmemmap();
    acase PHUNSY:       phunsy_setmemmap();
    acase PONG:           pong_setmemmap();
    acase SELBST:       selbst_setmemmap();
    acase MIKIT:         mikit_setmemmap();
    acase TYPERIGHT:        tr_setmemmap();
    acase MALZAK:       malzak_setmemmap();
    acase ZACCARIA:
        switch (memmap)
        {
        case  MEMMAP_ASTROWARS:                         astrowars_setmemmap();
        acase MEMMAP_GALAXIA:                           galaxia_setmemmap();
        acase MEMMAP_LASERBATTLE: case MEMMAP_LAZARIAN: lb_setmemmap();
    }   }
    fix_keyrects();
    if (exactspeed)
    {   usecsperframe[REGION_NTSC] = (int) (1000000.0 / 60.0                              );
        usecsperframe[REGION_PAL ] = (int) (1000000.0 / 50.0                              );
    } else
    {   // assert(machines[machine].fps[REGION_NTSC]);
        // assert(machines[machine].fps[REGION_PAL ]);
        usecsperframe[REGION_NTSC] = (int) (1000000.0 / machines[machine].fps[REGION_NTSC]);
        usecsperframe[REGION_PAL ] = (int) (1000000.0 / machines[machine].fps[REGION_PAL ]);
    }

    drawpixelroutine(); // must be before resize()!
    if
    (   MainWindowPtr
     && (   oldwide   != wide
         || oldwidth  != machines[machine].width
         || oldheight != machines[machine].height
    )   )
    {   resize(size, TRUE);
    }

#ifdef WIN32
    bigicon = LoadImage(InstancePtr, MAKEINTRESOURCE(memmap_to[memmap].icon           ), IMAGE_ICON, 32, 32, 0);
    smlicon = LoadImage(InstancePtr, MAKEINTRESOURCE(getsmallimage1(whichgame, memmap)), IMAGE_ICON, 16, 16, 0);
    if (MainWindowPtr)
    {   SendMessage(MainWindowPtr, WM_SETICON, ICON_BIG,   (LPARAM) bigicon);
        SendMessage(MainWindowPtr, WM_SETICON, ICON_SMALL, (LPARAM) smlicon);
    }
#endif

    updatepointer(FALSE, TRUE);
    setselection();

#ifdef WIN32
    if (fullscreen && MainWindowPtr)
    {   clearscreen();
    }
#endif
    for (x = 0; x < MAX_VDUCOLUMNS; x++)
    {   for (y = 0; y < MAX_VDUROWS; y++)
        {   vdu[x][y] = blank;
    }   }
    fixupcolours();

    engine_reset();
    draw_margins();
    periph_init();
    clearkybd();
    refreshkybd();
    sound_on(TRUE);

#ifdef WIN32
    if (cheevos)
    {   // assert(machine == ARCADIA || machine == INTERTON || machine == ELEKTOR);
        switch (machine)
        {
        case  ARCADIA:                 consoleid = 73;
        acase INTERTON:                consoleid = 74;
        acase ELEKTOR:                 consoleid = 75;
     // acase MALZAK:   case ZACCARIA: consoleid = 27;
        }
#ifdef LOGCHEEVOS
        zprintf
        (   TEXTPEN_VERBOSE,
            "RA_SetConsoleID(%d)\n" \
            "RA_ClearMemoryBanks()\n" \
            "RA_InstallMemoryBank()\n",
            consoleid
        );
#endif
        RA_SetConsoleID(consoleid);
        RA_ClearMemoryBanks();
        switch (machine)
        {
        case  ARCADIA:  RA_InstallMemoryBank(0, AByteReader , AByteWriter ,  0x300); // $1800..$1AFF ( 768 bytes)
        acase INTERTON: RA_InstallMemoryBank(0, IByteReader1, IByteWriter1,  0x400); // $1800..$1BFF (1024 bytes)
                        RA_InstallMemoryBank(1, IByteReader2, IByteWriter2,  0x200); // $1E00..$1FFF ( 512 bytes)
        acase ELEKTOR:  RA_InstallMemoryBank(0, EByteReader , EByteWriter , 0x1800); // $0800..$1FFF (6144 bytes)
        }
#ifdef LOGCHEEVOS
        zprintf(TEXTPEN_VERBOSE, "RA_ActivateGame(0)\n");
#endif
        RA_ActivateGame(0);
    } elif (oldcheevos)
    {   remove_cheevos(TRUE);
    }
    updatemenu(MENUITEM_CHEEVOS2);
#endif

    generate_autotext(); // to update glyph and game name on status bar
    setselection();

    if (user)
    {   set_filename();
        update_opcodes(); // because our INTERTON emulation has a different length for the $10 opcode
        updatemenus();
        update_toolbar();
        settitle();
#ifdef WIN32
        free_display();
        calc_size();
        make_display();
#endif
        redrawscreen(); // needed for eg. AmiPIPBUG dividers
        reopen_subwindows();
}   }

EXPORT void engine_reset(void)
{   int i;

    // joysticks
    ax[0]           =
    ax[1]           =
    ay[0]           =
    ay[1]           =
    ay[2]           =
    ay[3]           = machines[machine].digipos[1];

    sound_reset();

    // coin-ops
    awga_collide    =
    coinignore      = 0;
    galaxia_scrolly = 0;
    // don't touch malzak_bank!

    clearruntos();
    clearcoverage();
    for (i = 0; i < 258; i++)
    {   ioport[i].contents = 0; // this must precede twin_reset()
    }
    if (machine == PIPBUG)
    {   ioport[16].contents = 7; // to avoid negative sign
    }

    for (i = 0; i <= 6; i++)
    {   r[i]           =
        other_r[i]     = 0;
    }
    for (i = 0; i <= 7; i++)
    {   ras[i]         =
        other_ras[i]   = 0;
    }
    psu                =
    psl                =
    other_psu          =
    other_psl          = 0;
    iar                = // this must precede foo_reset()
    other_iar          = 0;
    ininterrupt        =
    other_ininterrupt  = 8;
    slice_2650         =
    other_slice        = 0;
    interrupt_2650     = FALSE;
    frames             =
    cycles_2650        =
    oldcycles          =
    nextinst           = 0;
    paperreaderenabled =
    paperpunchenabled  = TRUE;
    belling[0]         =
    belling[1]         = 0;

    switch (machine)
    {
    case  ARCADIA:    arcadia_reset();
    acase INTERTON:  interton_reset();
    acase ELEKTOR:    elektor_reset();
    acase PIPBUG:      pipbug_reset();
    acase BINBUG:      binbug_reset();
    acase INSTRUCTOR:    si50_reset();
    acase TWIN:          twin_reset();
    acase CD2650:      cd2650_reset();
    acase PHUNSY:      phunsy_reset();
    acase SELBST:      selbst_reset();
    acase MIKIT:        mikit_reset();
    acase PONG:          pong_newgame();
    acase TYPERIGHT:       tr_reset();
    }

    whichcpu = 0; // this must succeed twin_reset()
    oldiar = iar;
    update_monitor(FALSE);
    reset_fps();
}

EXPORT int engine_load(FLAG silent)
{   int   kind,
          rc;
    ULONG prev_region;
    FILE* TheLocalHandle /* = NULL */ ; // LocalHandle is a variable of winbase.h

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Engine is attempting to load \"%s\"...\n", paths[PATHS_GAMES].filename);
#endif

    if (IsZip((STRPTR) paths[PATHS_GAMES].filename))
    {   kind = loadzip((STRPTR) paths[PATHS_GAMES].filename, silent);
        if (kind == KIND_ZIP)
        {   return 0;
        }
        filesize = ZIPBufferSize;
        IOBuffer = (UBYTE*) ZIPBufferPtr;
    } else
    {   filesize = (int) getsize((STRPTR) paths[PATHS_GAMES].filename);
        if (filesize < 1)
        {   return 0;
        } // implied else
        alloc_iobuffer((ULONG) filesize); // should check return code
        // assert(IOBuffer);
        if (!(TheLocalHandle = fopen((char*) paths[PATHS_GAMES].filename, "rb"))) // just cast for lint
        {   free_iobuffer();
            if (!silent)
            {   sprintf
                (   (char*) gtempstring,
                    "%s \"%s\"!\n\n",
                    LLL(MSG_ERROR_CANTLOAD, "Can't load"),
                    paths[PATHS_GAMES].filename
                ); // maybe say "Can't open \"%s\" for reading!\n\n" instead
                say(gtempstring);
            }
            return 0;
        }
        if (fread(IOBuffer, (size_t) filesize, 1, TheLocalHandle) != 1)
        {   fclose(TheLocalHandle);
            // TheLocalHandle = NULL;
            free_iobuffer();
            return 0;
        }
        fclose(TheLocalHandle);
        // TheLocalHandle = NULL;
    }

#ifdef _WIN64
    if (fujinet) // if loading something other than an Arcadia game, there's actually no need to turn it off
    {   fujinet = FALSE;
        updatemenu(MENUITEM_FUJINET);
    }
#endif

    prev_region = region;
    rc = parse_bytes();
    if (rc != 3)
    {   free_iobuffer();
        if (rc != 1)
        {   return rc; // 0 (failure) or 2 (success but don't reset, eg. 8SVX/AIFF/ASM/BMP/IMAG/IMG/MDCR/RAW/TWIN/WAV)
    }   }

    // updatemenus(); is already done by parse_bytes()
    // update_toolbar(); is already done by parse_bytes()
    if (subwin[SUBWINDOW_DIPS].hwnd)
    {   switch (machine)
        {
        case INSTRUCTOR:
            si50_updatedips(FALSE);
        acase MALZAK:
            // assert(memmap == MEMMAP_MALZAK2);
            malzak2_updatedips();
        acase ZACCARIA:
            zaccaria_updatedips();
        acase PONG:
            pong_updatedips();
    }   }
    settitle();
    if ((machine == ARCADIA || machine == PONG) && region != prev_region && MainWindowPtr)
    {   docommand(MENUFAKE_REGION); // to close and reopen window. Needed even in full-screen mode.
    } else
    {   calc_margins();
    }
    redrawscreen();
    sound_off(TRUE);
    sound_on(TRUE);
    reopen_subwindows();

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Engine has successfully loaded \"%s\".\n", paths[PATHS_GAMES].filename);
#endif

    return 1; // success
}

EXPORT void update_monitor(FLAG force)
{   update_controls();
    update_memory(force);
    update_music();
    update_tapedeck(force);
    update_monitor_cpu(force);
    update_monitor_psgs(force);
    update_monitor_xvi(force);
    update_industrial(force);
    update_variant(force);
    update_gameinfo(force);
}

// The passed size doesn't include the terminator.
EXPORT void zstrncpy(char* to, const char* from, size_t n)
{   DISCARD strncpy(to, from, n);
    to[n] = EOS;
}

EXPORT int spritebutton(int x, int y, int operation)
{   int rc = 2;

    // operation is 0 for clear
    // operation is 1 for set
    // operation is 2 for toggle

    if (machines[machine].pvis)
    {   if (x >= 0 && x <= 7 && y >= 0 && y <= 9)
        {   if (operation == 0 || (operation == 2 && (spritecontents[y] & (128 >> x))))
            {   memory[pvibase + (0x100 * (viewingsprite / 4)) + pvi_spritedata[viewingsprite % 4] + y] &= ~(128 >> x); // turn off
                rc = 0;
            } else
            {   memory[pvibase + (0x100 * (viewingsprite / 4)) + pvi_spritedata[viewingsprite % 4] + y] |=   128 >> x ; // turn on
                rc = 1;
            }
            update_spriteeditor(FALSE);
    }   }
    elif (machine == ARCADIA)
    {   if
        (   viewingsprite >= 56
         && viewingsprite <= 63
         && x >= 0
         && x <= 7
         && y >= 0
         && y <= 7
        )
        {   if (operation == 0 || (operation == 2 && (spritecontents[y] & (128 >> x))))
            {   memory[0x1980 + ((viewingsprite - 56) * 8) + y] &= ~(128 >> x); // turn off
                rc = 0;
            } else
            {   memory[0x1980 + ((viewingsprite - 56) * 8) + y] |=   128 >> x ; // turn on
                rc = 1;
            }
            update_spriteeditor(FALSE);
    }   }
    elif (machine == BINBUG)
    {   if (viewingsprite >= 128 && x >= 0 && x <= 7 && y >= 0 && y <= 15)
        {   if (operation == 0 || (operation == 2 && (spritecontents[y] & (128 >> x))))
            {   memory[0x7000 + ((viewingsprite - 128) * 16) + y] &= ~(128 >> x); // turn off
                rc = 0;
            } else
            {   memory[0x7000 + ((viewingsprite - 128) * 16) + y] |=   128 >> x ; // turn on
                rc = 1;
            }
            update_spriteeditor(FALSE);
    }   }

    return rc;
}

EXPORT void update_spriteeditor(FLAG force)
{   TRANSIENT FLAG  colourable = TRUE;
    FAST      int   oldsprviewcolour,
                    x, y;
    FAST      UBYTE t;
    FAST      TEXT  thetext[6 + 1];
#ifdef WIN32
    FAST      int   i, j;
    FAST      ULONG reversed;
#endif

    if (!subwin[SUBWINDOW_SPRITES].hwnd)
    {   return;
    }

    oldsprviewcolour = sprviewcolour;
    switch (machine)
    {
    case ARCADIA:
        switch (viewingsprite)
        {
        case  56:                      sprviewcolour = (memory[A_SPRITES01CTRL] & 0x38) >> 3;
        acase 57:                      sprviewcolour =  memory[A_SPRITES01CTRL] & 0x07;
        acase 58:                      sprviewcolour = (memory[A_SPRITES23CTRL] & 0x38) >> 3;
        acase 59:                      sprviewcolour =  memory[A_SPRITES23CTRL] & 0x07;
        adefault: /* 0..55, 60..127 */ sprviewcolour = WHITE; // we should look at the current foreground text colour and use that instead
                                       colourable = FALSE;
        }
        if (flagline && (psu & PSU_F))
        {   sprviewcolour = from_a[1][sprviewcolour];
        } else
        {   sprviewcolour = from_a[0][sprviewcolour];
        }
    acase INTERTON:
    case ELEKTOR:
    case ZACCARIA:
    case MALZAK:
        sprviewcolour = calcspritecolour(viewingsprite);
    acase BINBUG:
    case CD2650:
        sprviewcolour = WHITE; // perhaps we should show it inverted when in inverted mode
        colourable = FALSE;
    acase PHUNSY:
        if (viewingsprite < 128)
        {   sprviewcolour = WHITE; // perhaps we should show it inverted when in inverted mode
        } else
        {   switch (viewingsprite & 0x70)
            {
            case  0x00: sprviewcolour = BLACK;
            acase 0x10: sprviewcolour = GREY2;
            acase 0x20: sprviewcolour = GREY3;
            acase 0x30: sprviewcolour = GREY4;
            acase 0x40: sprviewcolour = GREY5;
            acase 0x50: sprviewcolour = GREY6;
            acase 0x60: sprviewcolour = GREY7;
            acase 0x70: sprviewcolour = WHITE;
        }   }
        colourable = FALSE;
    }
    if (sprviewcolour != oldsprviewcolour)
    {   force = TRUE;
    }

    if (force)
    {   makesprstring(viewingsprite);
        st_set2(SUBWINDOW_SPRITES, IDC_WHICHSPRITEDESC, spritename);
#ifdef AMIGA
        if (machine == ARCADIA || machines[machine].pvis)
        {   SetGadgetAttrs(gadgets[GID_SR_PL1], subwin[SUBWINDOW_SPRITES].hwnd, NULL, PALETTE_Colour, sprviewcolour, GA_Disabled, colourable ? FALSE : TRUE, TAG_DONE); // this refreshes automatically
        }
#endif
    }

#ifdef WIN32
    for (i = 0; i < 9; i++)
    {   // 0RGB -> 0BGR
        // assert(hSpriteBrush[i]);
        DeleteObject(hSpriteBrush[i]);
        if (machine == PHUNSY)
        {   switch (i)
            {
            case  0: j =  7; // black
            acase 1: j = 16; // grey #2
            acase 2: j = 17; // grey #3
            acase 3: j = 18; // grey #4
            acase 4: j = 19; // grey #5
            acase 5: j = 20; // grey #6
            acase 6: j = 21; // grey #7
            acase 7: j =  0; // white
            acase 8: j =  6; // blue
        }   }
        else
        {   j = i;
        }
        reversed = ((pencolours[colourset][j] & 0x00FF0000) >> 16)  // red
                 |  (pencolours[colourset][j] & 0x0000FF00)         // green
                 | ((pencolours[colourset][j] & 0x000000FF) << 16); // blue
        hSpriteBrush[i] = CreateSolidBrush(reversed);
    }
    if (machine == ARCADIA || machines[machine].pvis)
    {   for (i = 0; i < 8; i++)
        {   DISCARD RedrawWindow(GetDlgItem(subwin[SUBWINDOW_SPRITES].hwnd, IDC_COLOUR0 + i), NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    }   }

    // clear_preview(subwin[SUBWINDOW_SPRITES].hwnd);
    do_preview(force);
#endif

    switch (machine)
    {
    case ARCADIA:
        if (viewingsprite <= 55)
        {   for (y = 0; y < 8; y++)
            {   if (force)
                {   strcpy((char*) thetext, "-");
                    dospraddress(y, (STRPTR) thetext);
                }
                t = arcadia_pdg[0][viewingsprite     ][y];
                if (t != spritecontents[y] || force)
                {   for (x = 0; x < 8; x++)
                    {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                        {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                    }   }
                    hexify(y, t);
                    spritecontents[y] = t;
        }   }   }
        elif (viewingsprite >= 64)
        {   for (y = 0; y < 8; y++)
            {   if (force)
                {   strcpy((char*) thetext, "-");
                    dospraddress(y, (STRPTR) thetext);
                }
                t = arcadia_pdg[1][viewingsprite - 64][y];
                if (t != spritecontents[y] || force)
                {   for (x = 0; x < 8; x++)
                    {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                        {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                    }   }
                    hexify(y, t);
                    spritecontents[y] = t;
        }   }   }
        else
        {   // assert(viewingsprite >= 56 && viewingsprite <= 63);
            for (y = 0; y < 8; y++)
            {   if (force)
                {   sprintf((char*) thetext, "$%X", A_OFFSET_SPRITES + ((viewingsprite - 56) * 8) + y);
                    dospraddress(y, (STRPTR) thetext);
                }
                t = memory[0x1980 + ((viewingsprite - 56) * 8) + y];
                if (t != spritecontents[y] || force)
                {   for (x = 0; x < 8; x++)
                    {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                        {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                    }   }
                    hexify(y, t);
                    spritecontents[y] = t;
        }   }   }
    acase INTERTON:
    case ELEKTOR:
    case ZACCARIA:
    case MALZAK:
        for (y = 0; y < 10; y++)
        {   if (force)
            {   sprintf((char*) thetext, "$%X", pvibase + (0x100 * (viewingsprite / 4)) + pvi_spritedata[viewingsprite % 4] + y);
                dospraddress(y, (STRPTR) thetext);
            }

            t = memory[pvibase + (0x100 * (viewingsprite / 4)) + pvi_spritedata[viewingsprite % 4] + y];
            if (t != spritecontents[y] || force)
            {   for (x = 0; x < 8; x++)
                {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                    {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                }   }
                hexify(y, t);
                spritecontents[y] = t;
        }   }
    acase BINBUG:
        for (y = 0; y < 16; y++)
        {   if (force)
            {   if (viewingsprite < 128)
                {   dospraddress(y, "-");
                } else
                {   sprintf((char*) thetext, "$%X", 0x7000 + (16 * (viewingsprite - 128)) + y);
                    dospraddress(y, (STRPTR) thetext);
            }   }

            if (viewingsprite < 128)
            {   t = dg640_chars[viewingsprite][y];
            } else
            {   t = memory[0x7000 + (16 * (viewingsprite - 128)) + y];
            }
            if (t != spritecontents[y] || force)
            {   for (x = 0; x < 8; x++)
                {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                    {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                }   }
                hexify(y, t);
                spritecontents[y] = t;
        }   }
    acase CD2650:
        for (y = 0; y < 8; y++)
        {   if (force)
            {   dospraddress(y, "-");
            }

            t = cd2650_chars_bmp[viewingsprite][y];
            if (t != spritecontents[y] || force)
            {   for (x = 0; x < 8; x++)
                {   if ((t & (128 >> x)) != (spritecontents[y] & (128 >> x)) || force)
                    {   setsprview(x, y, (t & (128 >> x)) ? sprviewcolour : GREY1);
                }   }
                hexify(y, t);
                spritecontents[y] = t;
        }   }
    acase PHUNSY:
        for (y = 0; y < 8; y++)
        {   if (force)
            {   dospraddress(y, "-");
            }

            if (viewingsprite < 128)
            {   t = phunsy_chars[viewingsprite][           y];
            } else
            {   t = phunsy_gfx[( viewingsprite - 128) / 8][y];
            }
            if (t != spritecontents[y] || force)
            {   for (x = 0; x < 6; x++)
                {   if ((t & (0x20 >> x)) != (spritecontents[y] & (0x20 >> x)) || force)
                    {   setsprview(x, y, (t & (0x20 >> x)) ? sprviewcolour : BLUE);
                }   }
                hexify(y, t);
                spritecontents[y] = t;
}   }   }   }

EXPORT void dosprcolour(int newcolour)
{   // assert(machine != BINBUG);

    if (machines[machine].pvis)
    {   sprviewcolour = newcolour;
        switch (machine)
        {
        case ZACCARIA:
            switch (memmap)
            {
            case MEMMAP_ASTROWARS:
                sprviewcolour = from_astrowars_spr[sprviewcolour];
            acase MEMMAP_GALAXIA:
            case MEMMAP_LASERBATTLE:
            case MEMMAP_LAZARIAN:
                sprviewcolour = to_galaxia_spr[sprviewcolour];
            }
        acase MALZAK:
            sprviewcolour = from_malzak_spr[sprviewcolour];
        }

        switch (viewingsprite % 4)
        {
        case  0: memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR01COLOURS] &= 0xC7;
                 memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR01COLOURS] |= (sprviewcolour << 3);
        acase 1: memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR01COLOURS] &= 0xF8;
                 memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR01COLOURS] |=  sprviewcolour      ;
        acase 2: memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR23COLOURS] &= 0xC7;
                 memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR23COLOURS] |= (sprviewcolour << 3);
        acase 3: memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR23COLOURS] &= 0xF8;
                 memory[pvibase + (0x100 * (viewingsprite / 4)) + PVI_SPR23COLOURS] |=  sprviewcolour      ;
        }
        update_spriteeditor(TRUE);
    } else
    {   // assert(machine == ARCADIA);

        if (flagline && (psu & PSU_F))
        {   sprviewcolour = from_a[1][newcolour];
        } else
        {   sprviewcolour = from_a[0][newcolour];
        }
        switch (viewingsprite)
        {
        case  56: memory[A_SPRITES01CTRL] &= 0xC7;
                  memory[A_SPRITES01CTRL] |= (sprviewcolour << 3);
                  update_spriteeditor(TRUE);
        acase 57: memory[A_SPRITES01CTRL] &= 0xF8;
                  memory[A_SPRITES01CTRL] |= sprviewcolour;
                  update_spriteeditor(TRUE);
        acase 58: memory[A_SPRITES23CTRL] &= 0xC7;
                  memory[A_SPRITES23CTRL] |= (sprviewcolour << 3);
                  update_spriteeditor(TRUE);
        acase 59: memory[A_SPRITES23CTRL] &= 0xF8;
                  memory[A_SPRITES23CTRL] |= sprviewcolour;
                  update_spriteeditor(TRUE);
}   }   }

EXPORT void makesprstring(int which)
{   switch (machine)
    {
    case ARCADIA:
        if (which <= 55)
        {   sprintf
            (   (char*) spritename,
                LLL(
                    MSG_CHARPDCNUMBER,
                    "Character PDG #%d ('%c')"
                ),
                which,
                arcadia_chars[which]
            );
        } elif (which >= 56 && which <= 59)
        {   sprintf
            (   (char*) spritename,
                LLL(
                    MSG_SPRITENUMBER,
                    "Sprite #%d ('%c')"
                ),
                which - 56,
                arcadia_chars[which]
            );
        } elif (which >= 60 && which <= 63)
        {   sprintf
            (   (char*) spritename,
                LLL(
                    MSG_UDCNUMBER,
                    "UDG #%d ('%c')"
                ),
                which - 60,
                arcadia_chars[which]
            );
        } else
        {   // assert(which >= 64 && which <= 127);
            sprintf
            (   (char*) spritename,
                LLL(
                    MSG_BLOCKPDCNUMBER,
                    "Block PDG #%d ('%c')"
                ),
                which - 64,
                arcadia_chars[which - 64]
            );
        }
    acase BINBUG:
        if (which < 128)
        {   sprintf((char*) spritename, "PDG #%d", which);
        } else
        {   sprintf((char*) spritename, "UDG #%d", which - 128);
        }
    acase PHUNSY:
        if (which < 128)
        {   sprintf((char*) spritename, "(Character) PDG #%d", which);
        } else
        {   sprintf((char*) spritename, "(Block) PDG #%d (", which - 128);
            switch (which & 0x70)
            {
            case  0x00: strcat((char*) spritename, colournames[ 7]); // black
            acase 0x10: strcat((char*) spritename, colournames[16]); // grey #2
            acase 0x20: strcat((char*) spritename, colournames[17]); // grey #3
            acase 0x30: strcat((char*) spritename, colournames[18]); // grey #4
            acase 0x40: strcat((char*) spritename, colournames[19]); // grey #5
            acase 0x50: strcat((char*) spritename, colournames[20]); // grey #6
            acase 0x60: strcat((char*) spritename, colournames[21]); // grey #7
            acase 0x70: strcat((char*) spritename, colournames[ 0]); // white
            }
            strcat((char*) spritename, ")");
        }
    adefault: // coin-ops, CD2650
        sprintf
        (   (char*) spritename,
            LLL(
                MSG_NUMBER,
                "#%d"
            ),
            which
        );
}   }

EXPORT void update_music(void)
{   FAST int   i,
               value;
    FAST float hertz;
    FAST FLAG  firstchan;
    FAST UBYTE newpitch,
               newvol;
    FAST ULONG temp;

    if (!subwin[SUBWINDOW_MUSIC].hwnd)
    {   return;
    }

    for (i = 0; i < 7; i++)
    {   newpsgnote[i] = NOTE_REST;
    }

#ifdef WIN32
    MusicRastPtr = GetDC(GetDlgItem(subwin[SUBWINDOW_MUSIC].hwnd, IDC_MUSIC));
    StaveRastPtr = GetDC(GetDlgItem(subwin[SUBWINDOW_MUSIC].hwnd, IDC_STAVE));
#endif

    if (reghost)
    {   ghost_notes();
        reghost = FALSE;
    }

    if (memmap == MEMMAP_F)
    {   if
        (   ((memory[PSG_AMPLITUDEA1] & 0x1F) == 0)
         || ((memory[PSG_MIXER1     ] &    1) != 0)
         || ((memory[PSG_PITCHA1_H] & 0x0F) == 0 && memory[PSG_PITCHA1_L] == 0)
        )
        {   newpsgnote[0] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHA1_H] & 0x0F) * 256) + memory[PSG_PITCHA1_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[0] = hertz_to_note(hertz);
        }

        if
        (   ((memory[PSG_AMPLITUDEB1] & 0x1F) == 0)
         || ((memory[PSG_MIXER1     ] &    2) != 0)
         || ((memory[PSG_PITCHB1_H] & 0x0F) == 0 && memory[PSG_PITCHB1_L] == 0)
        )
        {   newpsgnote[1] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHB1_H] & 0x0F) * 256) + memory[PSG_PITCHB1_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[1] = hertz_to_note(hertz);
        }

        if
        (   ((memory[PSG_AMPLITUDEC1] & 0x1F) == 0)
         || ((memory[PSG_MIXER1     ] &    4) != 0)
         || ((memory[PSG_PITCHC1_H] & 0x0F) == 0 && memory[PSG_PITCHC1_L] == 0)
        )
        {   newpsgnote[2] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHC1_H] & 0x0F) * 256) + memory[PSG_PITCHC1_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[2] = hertz_to_note(hertz);
        }

        if
        (   ((memory[PSG_AMPLITUDEA2] & 0x1F) == 0)
         || ((memory[PSG_MIXER2     ] &    1) != 0)
         || ((memory[PSG_PITCHA2_H] & 0x0F) == 0 && memory[PSG_PITCHA2_L] == 0)
        )
        {   newpsgnote[3] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHA2_H] & 0x0F) * 256) + memory[PSG_PITCHA2_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[3] = hertz_to_note(hertz);
        }

        if
        (   ((memory[PSG_AMPLITUDEB2] & 0x1F) == 0)
         || ((memory[PSG_MIXER2     ] &    2) != 0)
         || ((memory[PSG_PITCHB2_H] & 0x0F) == 0 && memory[PSG_PITCHB2_L] == 0)
        )
        {   newpsgnote[4] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHB2_H] & 0x0F) * 256) + memory[PSG_PITCHB2_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[4] = hertz_to_note(hertz);
        }

        if
        (   ((memory[PSG_AMPLITUDEC2] & 0x1F) == 0)
         || ((memory[PSG_MIXER2     ] &    4) != 0)
         || ((memory[PSG_PITCHC2_H] & 0x0F) == 0 && memory[PSG_PITCHC2_L] == 0)
        )
        {   newpsgnote[5] = NOTE_REST;
        } else
        {   value = ((memory[PSG_PITCHC2_H] & 0x0F) * 256) + memory[PSG_PITCHC2_L];
            hertz = (float) (110837.0 / value);
            newpsgnote[5] = hertz_to_note(hertz);
    }   }
    elif (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
    {   temp =  lb_snd & 0x00001FFF;
        firstchan = TRUE;
        for (i = 1; i <= 13; i++)
        {   if (temp & (1 << (i - 1)))
            {   if (firstchan)
                {   newpsgnote[0] = lb_note[i].low;
                    firstchan = FALSE;
                } else
                {   newpsgnote[1] = lb_note[i].low;
                    break;
        }   }   }

        temp = (lb_snd & 0x03FFE000) >> 13;
        firstchan = TRUE;
        for (i = 1; i <= 13; i++)
        {   if (temp & (1 << (i - 1)))
            {   if (firstchan)
                {   newpsgnote[2] = lb_note[i].high;
                    firstchan = FALSE;
                } else
                {   newpsgnote[3] = lb_note[i].high;
                    break;
    }   }   }   }

    switch (machine)
    {
    case ARCADIA:
        newpitch = memory[A_PITCH ] & 0x7F;
        newvol   = memory[A_VOLUME] & 0x1F; // not just volume
        if (!(newvol & 0x18) || !(newvol & 0x07)) // tone and noise are both off, or guest volume is zero
        {   newvol = 0;
        }
    acase INTERTON:
    case ELEKTOR:
        newpitch = memory[pvibase + PVI_PITCH];
        if (memmap == MEMMAP_E)
        {   newvol = 15;
        } else
        {   newvol = memory[IE_NOISE] & 0xCC; // not just volume
            if (!(newvol & 0x0C)) // tone and noise are both off
            {   newvol = 0;
        }   }
    acase INSTRUCTOR:
        if (guestpitch[TONE_1STXVI] == 0)
        {   newpitch = NOTE_REST;
            newvol   = 0;
        } else
        {   newpitch = idealfreq_pal[guestpitch[TONE_1STXVI] - 1].midi;
            newvol   = 7;
        }
    acase PONG:
        switch (ponghertz)
        {
        case  0:               newvol = 0; newpitch = NOTE_REST;
        acase TONE_BOUNCE:     newvol = 1; newpitch = NOTE_B4;
        acase TONE_BAT:        newvol = 1; newpitch = NOTE_B5;
        acase 1950: case 1952: newvol = 1; newpitch = NOTE_B6;
        }
    acase TYPERIGHT:
        switch (ponghertz)
        {
        case  0:               newvol = 0; newpitch = NOTE_REST;
        acase LOWBEEP:         newvol = 1; newpitch = NOTE_A6;
        acase HIGHBEEP:        newvol = 1; newpitch = NOTE_D7;
        }
    adefault:
        newpitch = memory[pvibase + PVI_PITCH];
        newvol   = 1;
    }

    if (newvol == 0)
    {   newpsgnote[6] = NOTE_REST; // rest
    } elif (machine == INSTRUCTOR || machine == PONG || machine == TYPERIGHT)
    {   newpsgnote[6] = newpitch;
    } else
    {   newpsgnote[6] = (region == REGION_NTSC) ? (idealfreq_ntsc[newpitch].whichnote) : (idealfreq_pal[newpitch].whichnote);
    }

    for (i = 0; i < 7; i++)
    {   if (newpsgnote[i] != oldpsgnote[i])
        {   drawupnote((i == 6) ? 0 : (i + 1), oldpsgnote[i]);
    }   }

    if (memmap == MEMMAP_F)
    {   drawdownnote(1, newpsgnote[0], EMUBRUSH_DARKCYAN);
        drawdownnote(2, newpsgnote[1], EMUBRUSH_DARKCYAN);
        drawdownnote(3, newpsgnote[2], EMUBRUSH_DARKCYAN);
        drawdownnote(4, newpsgnote[3], EMUBRUSH_DARKORANGE);
        drawdownnote(5, newpsgnote[4], EMUBRUSH_DARKORANGE);
        drawdownnote(6, newpsgnote[5], EMUBRUSH_DARKORANGE);
    } elif (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
    {   drawdownnote(1, newpsgnote[0], EMUBRUSH_DARKCYAN);
        drawdownnote(2, newpsgnote[1], EMUBRUSH_DARKCYAN);
        drawdownnote(3, newpsgnote[2], EMUBRUSH_DARKORANGE);
        drawdownnote(4, newpsgnote[3], EMUBRUSH_DARKORANGE);
    }
    switch (machine)
    {
    case ARCADIA:
#ifdef WIN32
        if ((newvol & 7) == 7)
        {
#endif
            if   ((newvol & 0x18) == 0x18) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKPURPLE);
            elif ((newvol & 0x18) == 0x10) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKRED);
            elif ((newvol & 0x18) == 0x08) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKGREEN);
#ifdef WIN32
        } else
        {   if   ((newvol & 0x18) == 0x18) drawdownnote(0, newpsgnote[6], EMUBRUSH_PURPLE1 + (newvol & 7) - 1);
            elif ((newvol & 0x18) == 0x10) drawdownnote(0, newpsgnote[6], EMUBRUSH_RED1    + (newvol & 7) - 1);
            elif ((newvol & 0x18) == 0x08) drawdownnote(0, newpsgnote[6], EMUBRUSH_GREEN1  + (newvol & 7) - 1);
        }
#endif
    acase INTERTON:
    case ELEKTOR:
        if (memmap == MEMMAP_E)
        {                                  drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKGREEN);
        } else
        {   if   ((newvol & 0x0C) == 0x0C) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKPURPLE);
            elif ((newvol & 0x0C) == 0x08) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKRED);
            elif ((newvol & 0x0C) == 0x04) drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKGREEN);
        }
    adefault: /* eg. ZACCARIA, PONG */     drawdownnote(0, newpsgnote[6], EMUBRUSH_DARKGREEN);
    }
    for (i = 0; i < 7; i++)
    {   oldpsgnote[i] = newpsgnote[i];
    }

#ifdef WIN32
    ReleaseDC(GetDlgItem(subwin[SUBWINDOW_MUSIC].hwnd, IDC_MUSIC), MusicRastPtr);
    ReleaseDC(GetDlgItem(subwin[SUBWINDOW_MUSIC].hwnd, IDC_STAVE), StaveRastPtr);
#endif
}

EXPORT void tools_music_engine(void)
{   int i;

    for (i = 0; i < 7; i++)
    {   oldpsgnote[i] = NOTE_REST;
    }

    for (i = 0; i < NOTES; i++)
    {   notes[i].ghosted = FALSE;
    }

#ifdef AMIGA
    ghost_notes();
#endif

    wheremusicmouse[0] = wheremusicmouse[1] = -2;

    update_music();
}

EXPORT void enqueue(UWORD hostcode, TEXT guestcode)
{   if (machine == TWIN)
    {   switch (hostcode)
        {
        case SCAN_UP:    thequeue[queuepos++] = 0x1B; thequeue[queuepos++] = 'A'; return;
        case SCAN_DOWN:  thequeue[queuepos++] = 0x1B; thequeue[queuepos++] = 'B'; return;
        case SCAN_RIGHT: thequeue[queuepos++] = 0x1B; thequeue[queuepos++] = 'C'; return;
        case SCAN_LEFT:  thequeue[queuepos++] = 0x1B; thequeue[queuepos++] = 'D'; return;
#ifdef WIN32
        case SCAN_HOME:  thequeue[queuepos++] = 0x1B; thequeue[queuepos++] = 'H'; return;
#endif
    }   }
 /* if (machine == BINBUG)
    {   switch (guestcode)
            {
            case  '0': keys_column[0] |= 1;
            acase '1': keys_column[1] |= 1;
            acase '2': keys_column[2] |= 1;
            acase '3': keys_column[3] |= 1;
            acase '4': keys_column[0] |= 2;
            acase '5': keys_column[1] |= 2;
            acase '6': keys_column[2] |= 2;
            acase '7': keys_column[3] |= 2;
            acase '8': keys_column[0] |= 4;
            acase '9': keys_column[1] |= 4;
            acase 'A': keys_column[2] |= 4;
            acase 'B': keys_column[3] |= 4;
            acase 'C': keys_column[0] |= 8;
            acase 'D': keys_column[1] |= 8;
            acase 'E': keys_column[2] |= 8;
            acase 'F': keys_column[3] |= 8;
    }   } */

    if (machine == TYPERIGHT)
    {   if (keyframes[hostcode] == 1 || !KeyDown((UWORD) hostcode))
        {   thequeue[queuepos++] = guestcode;
    }   }
    elif (!queuekeystrokes)
    {   guestkey = guestcode;
        hostkey  = hostcode;
        if ((machine == PIPBUG || machine == BINBUG) && tt_kybdstate == 0)
        {   tt_kybdcode  = guestcode;
            tt_kybdstate = 1; // start bit
            tt_kybdtill  = cycles_2650 + cpb;
            psu &= ~(PSU_S);
    }   }
    else
    {   if
        (   (keyframes[hostcode] == 1) // initial press
         || ((machine != TWIN || softrept) && (keyframes[hostcode] - 1) % REPEATRATE == 0) // key repeat
        )
        {   thequeue[queuepos++] = guestcode;
}   }   }

EXPORT UBYTE getrandom(int modulo)
{   UBYTE t;

    // assert(modulo >= 1);

    if (recmode == RECMODE_PLAY)
    {   return loadbyte();
    } else
    {   t = (UBYTE) (rand() % modulo);
        if (recmode == RECMODE_RECORD)
        {   savebyte(t);
        }
        return t;
}   }

EXPORT FLAG is_drawable(void)
{   PERSIST ULONG drawwaittill = 0;
    FAST    ULONG drawtime;

    if
    (   limitrefreshes
     && (turbo || speedup > SPEED_4QUARTERS)
    )
    {   drawtime = thetime();
        if (drawtime < drawwaittill)
        {   if (drawwaittill - drawtime >= ONE_MILLION)
            {
#ifdef VERBOSE
                zprintf(TEXTPEN_VERBOSE, "Refresh rate was <1 FPS!\n");
#endif
                drawwaittill = drawtime + usecsperframe[region];
            }
            return FALSE;
        } // implied else
        drawwaittill = drawtime + usecsperframe[region];
    }

    return TRUE;
}

EXPORT FLAG nearby(int x1, int y1, int x2, int y2)
{   if (abs(x1 - x2) >= 3 || abs(y1 - y2) >= 3)
    {   return FALSE;
    } else
    {   return TRUE;
}   }

MODULE void ghost_notes(void)
{   int i;

#ifdef WIN32
    // assert(MusicRastPtr);
#endif

    if (memmap == MEMMAP_LAZARIAN || memmap == MEMMAP_LASERBATTLE)
    {   for (i = NOTE_A0; i <= NOTE_B3; i++)
        {   ghost_note(i);
        }
        for (i = NOTE_CS6; i <= NOTE_C9; i++)
        {   ghost_note(i);
    }   }
    else
    {   ghost_note(NOTE_A0);
        ghost_note(NOTE_AS0);
        if (machine == ARCADIA)
        {   for (i = NOTE_B0; i <= NOTE_AS1; i++)
            {   ghost_note(i);
        }   }
        ghost_note(NOTE_D5 );
        ghost_note(NOTE_FS5);
        ghost_note(NOTE_GS5);
        ghost_note(NOTE_AS5);
        ghost_note(NOTE_C6 );
        ghost_note(NOTE_D6 ); ghost_note(NOTE_DS6);
        ghost_note(NOTE_F6 ); ghost_note(NOTE_FS6);
        ghost_note(NOTE_GS6); ghost_note(NOTE_A6 ); ghost_note(NOTE_AS6);
        ghost_note(NOTE_C7 ); ghost_note(NOTE_CS7); ghost_note(NOTE_D7 ); ghost_note(NOTE_DS7);
        for (i = NOTE_F7; i <= NOTE_AS7; i++)
        {   ghost_note(i);
        }
        for (i = NOTE_C8; i <= NOTE_C9; i++)
        {   ghost_note(i);
    }   }

    if (memmap != MEMMAP_F)
    {   ghost_bar(6);
        ghost_bar(5);
        if (memmap != MEMMAP_LASERBATTLE && memmap != MEMMAP_LAZARIAN)
        {   ghost_bar(1);
            ghost_bar(2);
            ghost_bar(3);
            ghost_bar(4);
}   }   }

EXPORT void do_axes(void)
{   PERSIST int nx[4] = { 0, 0, 0, 0 },
                ny[4] = { 0, 0, 0, 0 };

    if
    (   !subwin[SUBWINDOW_MONITOR_XVI].hwnd
     || (   machine != ARCADIA
         && machine != INTERTON
         && machine != ELEKTOR
         && machine != PONG
         && machine != BINBUG
    )   )
    {   return;
    }

    drawaxesline(    48, 48, nx[0], ny[0], EMURGBPEN_WHITE);
    drawaxesline(    48, 48, nx[1], ny[1], EMURGBPEN_WHITE);
    if (memmap == MEMMAP_8550)
    {   drawaxesline(48, 48, nx[2], ny[2], EMURGBPEN_WHITE);
        drawaxesline(48, 48, nx[3], ny[3], EMURGBPEN_WHITE);
    }

    nx[0] = ax[0] * 3 / 8; // 0..255 -> 0..95
    nx[1] = ax[1] * 3 / 8; // 0..255 -> 0..95
    nx[2] = nx[0];
    nx[3] = nx[1];
    ny[0] = ay[0] * 3 / 8; // 0..255 -> 0..95
    ny[1] = ay[1] * 3 / 8; // 0..255 -> 0..95
    ny[2] = ay[2] * 3 / 8; // 0..255 -> 0..95
    ny[3] = ay[3] * 3 / 8; // 0..255 -> 0..95


    if
    (                                 nearby(nx[0], ny[0], nx[1], ny[1])
     || (memmap == MEMMAP_8550 && (   nearby(nx[0], ny[0], nx[2], ny[2])
                                   || nearby(nx[0], ny[0], nx[3], ny[3])
    )   )                         )
    {   drawaxesline(48, 48, nx[0], ny[0], EMURGBPEN_DARKPURPLE);
    } else
    {   drawaxesline(48, 48, nx[0], ny[0], EMURGBPEN_DARKRED);
    }
    if
    (                                 nearby(nx[1], ny[1], nx[0], ny[0])
     || (memmap == MEMMAP_8550 && (   nearby(nx[1], ny[1], nx[2], ny[2])
                                   || nearby(nx[1], ny[1], nx[3], ny[3])
    )   )                         )
    {   drawaxesline(48, 48, nx[1], ny[1], EMURGBPEN_DARKPURPLE);
    } else
    {   drawaxesline(48, 48, nx[1], ny[1], EMURGBPEN_DARKBLUE);
    }
    if (memmap == MEMMAP_8550)
    {   if
        (                       nearby(nx[2], ny[2], nx[0], ny[0])
                             || nearby(nx[2], ny[2], nx[1], ny[1])
                             || nearby(nx[2], ny[2], nx[3], ny[3])
        )
        {   drawaxesline(48, 48, nx[2], ny[2], EMURGBPEN_DARKPURPLE);
        } else
        {   drawaxesline(48, 48, nx[2], ny[2], EMURGBPEN_RED);
        }
        if
        (                       nearby(nx[3], ny[3], nx[0], ny[0])
                             || nearby(nx[3], ny[3], nx[1], ny[1])
                             || nearby(nx[3], ny[3], nx[2], ny[2])
        )
        {   drawaxesline(48, 48, nx[3], ny[3], EMURGBPEN_DARKPURPLE);
        } else
        {   drawaxesline(48, 48, nx[3], ny[3], EMURGBPEN_BLUE);
    }   }

    wpa8(CANVAS_AXES, 0, 0);
}

#ifdef AMIGA
EXPORT void drawaxesline(int x1, int y1, int x2, int y2, int colour)
#endif
#ifdef WIN32
EXPORT void drawaxesline(int x1, int y1, int x2, int y2, COLORREF colour)
#endif
{   FAST int dx,      // deltas
             dy,
             dx2,     // scaled deltas
             dy2,
             err,     // the error term
             i,       // looping variable
             ix,      // increase rate on the x axis
             iy,      // increase rate on the y axis
             nowx, nowy;

    // difference between starting and ending points
    dx = x2 - x1;
    dy = y2 - y1;

    // calculate direction of the vector and store in ix and iy
    if (dx >= 0)
    {   ix =  1;
    } elif (dx < 0)
    {   dx = -dx;
        ix = -1;
    }

    if (dy >= 0)
    {   iy =  1;
    } elif (dy < 0)
    {   dy = -dy;
        iy = -1;
    }

    // scale deltas and store in dx2 and dy2
    dx2 = dx * 2;
    dy2 = dy * 2;
    nowx = x1;
    nowy = y1;
    if (dx > dy) // dx is the major axis
    {   // initialize the error term
        err = dy2 - dx;
        for (i = 0; i <= dx; i++)
        {   DRAWAXES(nowx, nowy, colour);
            if (err >= 0)
            {   err -= dx2;
                nowy += iy;
            }
            err += dy2;
            nowx += ix;
    }   }
    else // dy is the major axis
    {   // initialize the error term
        err = dx2 - dy;
        for (i = 0; i <= dy; i++)
        {   DRAWAXES(nowx, nowy, colour);
            if (err >= 0)
            {   err -= dy2;
                nowx += ix;
            }
            err += dx2;
            nowy += iy;
    }   }

    // draw knob
    //                           DRAWAXES(x2    , y2    , colour); // centre
    if (x2 > 0)
    {                            DRAWAXES(x2 - 1, y2    , colour); // west
        if (y2 > 0)              DRAWAXES(x2 - 1, y2 - 1, colour); // northwest
        if (y2 < AXESHEIGHT - 1) DRAWAXES(x2 - 1, y2 + 1, colour); // southwest
    }
    if (x2 < AXESWIDTH - 1)
    {                            DRAWAXES(x2 + 1, y2    , colour); // east
        if (y2 > 0)              DRAWAXES(x2 + 1, y2 - 1, colour); // northeast
        if (y2 < AXESHEIGHT - 1) DRAWAXES(x2 + 1, y2 + 1, colour); // southeast
    }
    if (y2 > 0)                  DRAWAXES(x2    , y2 - 1, colour); // north
    if (y2 < AXESHEIGHT - 1)     DRAWAXES(x2    , y2 + 1, colour); // south
}

EXPORT int getsmallimage2(int thegame, int thememmap)
{   if
    (   thegame              == -1
     || known[thegame].glyph == -1
#ifdef AMIGA
     || known[thegame].glyph >= ARCADIAGLYPHS
#endif
    )
    {   return memmap_to_smlimage[thememmap];
    } // implied else

    return IMAGE_FIRSTGAME + known[thegame].glyph;
}

EXPORT FLAG wantellipse(int localkey)
{   if
    (   machine == BINBUG
     || machine == MALZAK
     || (   machine == PIPBUG
         && (   (pipbug_vdu == VDU_VT100                                    && localkey == 78)
             || (pipbug_vdu != VDU_VT100 && pipbug_vdu != VDU_RADIOBULLETIN && localkey == 61)
        )   )
     || (machine == PONG && whichkeyrect == 6 && (localkey == 0 || localkey == 2))
     || ((memmap == MEMMAP_ASTROWARS   || memmap == MEMMAP_GALAXIA )                                   && localkey !=  5)
     || ((memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN) && (localkey < 3 || localkey > 6) && localkey != 10)
    )
    {   return TRUE;
    } else
    {   return FALSE;
}   }

EXPORT FLAG load_disk(FLAG wantasl, int whichdrive, FLAG user)
{   FLAG rc;

    switch (machine)
    {
    case  TWIN:   rc = twin_load_disk(  wantasl, whichdrive);
    acase BINBUG: rc = binbug_load_disk(wantasl, whichdrive);
    acase CD2650: rc = cd2650_load_disk(wantasl, whichdrive);
    adefault:     return FALSE;
    }

    if (user)
    {   ; // play_ambient_sample(SAMPLE_INSERTDISK);
    }

    return rc;
}

EXPORT void dir_disk(FLAG quiet, int whichdrive)
{   switch (machine)
    {
    case  TWIN:   twin_dir_disk(  quiet, whichdrive);
    acase BINBUG: binbug_dir_disk(quiet, whichdrive);
    acase CD2650: cd2650_dir_disk(quiet, whichdrive);
}   }

EXPORT void update_disk(int whichdrive)
{   FILE* DiskHandle /* = NULL */ ;
    int   thekind;

    if (machine == BINBUG || machine == CD2650)
    {   thekind = KIND_RAW;
    } else
    {   // assert(machine == TWIN);
        thekind = KIND_IMG;
    }

    if (drive[whichdrive].fn_disk[0] == EOS)
    {   if (game)
        {   strcpy((char*) drive[whichdrive].fn_disk, (const char*) file_game);
        }
        fixextension(filekind[thekind].extension[0], (STRPTR) drive[whichdrive].fn_disk, TRUE, ""); // so we have extension in ASL requester

        if (asl
        (   filekind[thekind].hail,
            filekind[thekind].pattern,
            TRUE,
            (STRPTR) paths[PATHS_DISKS].path,
            (STRPTR) drive[whichdrive].fn_disk, // this fortunately doesn't contain the path right now
            (STRPTR) drive[whichdrive].fn_disk
        ) != EXIT_SUCCESS)
        {   drive[whichdrive].fn_disk[0] = EOS;
            return;
        }
        fixextension(filekind[thekind].extension[0], (STRPTR) drive[whichdrive].fn_disk, TRUE, ""); // so we have extension even if user overtypes it in ASL requester
/* #ifdef SETPATHS
        break_pathname(drive[whichdrive].fn_disk, paths[PATHS_DISKS].path, NULL);
        audit(FALSE); // assuming paths[PATHS_DISKS].path == paths[PATHS_GAMES].path
#endif */
    } else
    {   fixextension(filekind[thekind].extension[0], (STRPTR) drive[whichdrive].fn_disk, TRUE, ""); // so eg. .TWIN changes to .IMG
    }

    if (!(DiskHandle = fopen((const char*) drive[whichdrive].fn_disk, "wb")))
    {   say("Can't open file for output!");
        return;
    }
    if (fwrite(drive[whichdrive].contents, machines[machine].disksize, 1, DiskHandle) != 1)
    {   say("Can't write to file!");
    }

    DISCARD fclose(DiskHandle);
    // DiskHandle = NULL;

    update_floppydrive(TRUE, whichdrive);
}

EXPORT FLAG enableclearhs(void)
{   int i;

    for (i = 0; i < machines[machine].hiscores; i++)
    {
#ifdef TOURNAMENTHISCORES
        if
        (   hiscore[machines[machine].firsthiscore + i].played
         || hiscore[machines[machine].firsthiscore + i].playedmicro
        )
        {   return TRUE;
        } // implied else
        if   (machine == ARCADIA && i == known[ASTROINVADERPOS ].hiscore) { if (hiscore[known[ASTROINVADERPOS ].hiscore].score !=  8200) return TRUE; }
        elif (machine == ARCADIA && i == known[CATTRAXPOS      ].hiscore) { if (hiscore[known[CATTRAXPOS      ].hiscore].score != 11300) return TRUE; }
        elif (machine == ARCADIA && i == known[ESCAPEPOS       ].hiscore) { if (hiscore[known[ESCAPEPOS       ].hiscore].score !=  1240) return TRUE; }
        elif (machine == ARCADIA && i == known[JUMPBUG1POS     ].hiscore) { if (hiscore[known[JUMPBUG1POS     ].hiscore].score !=  1740) return TRUE; }
        elif (machine == ARCADIA && i == known[NIBBLEMENPOS    ].hiscore) { if (hiscore[known[NIBBLEMENPOS    ].hiscore].score !=  4700) return TRUE; }
        elif (machine == ARCADIA && i == known[SPACESQUADRONPOS].hiscore) { if (hiscore[known[SPACESQUADRONPOS].hiscore].score !=   320) return TRUE; }
        else
#endif
        {   if (hiscore[machines[machine].firsthiscore + i].score)
            {   return TRUE;
    }   }   }

    return FALSE;
}

EXPORT void clearhs(void)
{   int i;

    for (i = 0; i < machines[machine].hiscores; i++)
    {   hiscore[machines[machine].firsthiscore + i].score          =
        hiscore[machines[machine].firsthiscore + i].played         =
        hiscore[machines[machine].firsthiscore + i].playedmicro    = 0;
        hiscore[machines[machine].firsthiscore + i].thedatetime[0] =
        hiscore[machines[machine].firsthiscore + i].username[0]    = '-';
        hiscore[machines[machine].firsthiscore + i].thedatetime[1] =
        hiscore[machines[machine].firsthiscore + i].username[1]    = EOS;
    }
#ifdef TOURNAMENTHISCORES
    if (machine == ARCADIA)
    {          hiscore[known[ASTROINVADERPOS ].hiscore].score =  8200;
        strcpy(hiscore[known[ASTROINVADERPOS ].hiscore].thedatetime,  "14/8/24");
        strcpy(hiscore[known[ASTROINVADERPOS ].hiscore].username, "Egoitz Campo");

               hiscore[known[CATTRAXPOS      ].hiscore].score = 11300;
        strcpy(hiscore[known[CATTRAXPOS      ].hiscore].thedatetime,  "14/8/24");
        strcpy(hiscore[known[CATTRAXPOS      ].hiscore].username, "Luis Getxo");

               hiscore[known[ESCAPEPOS       ].hiscore].score =  1240;
        strcpy(hiscore[known[ESCAPEPOS       ].hiscore].thedatetime,  "14/8/24");
        strcpy(hiscore[known[ESCAPEPOS       ].hiscore].username, "Samuel Otero");

               hiscore[known[JUMPBUGPOS1     ].hiscore].score =  1740;
        strcpy(hiscore[known[JUMPBUGPOS1     ].hiscore].thedatetime,  "14/8/24");
        strcpy(hiscore[known[JUMPBUGPOS1     ].hiscore].username, "Egoitz Campo");

               hiscore[known[NIBBLEMENPOS    ].hiscore].score =  4700;
        strcpy(hiscore[known[NIBBLEMENPOS    ].hiscore].thedatetime, "10/12/22");
        strcpy(hiscore[known[NIBBLEMENPOS    ].hiscore].username, "Jesus Carballeira");

               hiscore[known[SPACESQUADRONPOS].hiscore].score =   320;
        strcpy(hiscore[known[SPACESQUADRONPOS].hiscore].thedatetime,  "26/8/21");
        strcpy(hiscore[known[SPACESQUADRONPOS].hiscore].username, "Egoitz Campo");
    }
#endif
}

EXPORT void longcomma(ULONG value, STRPTR out)
{   ULONG number,
          thevalue = value,
          i;
    UBYTE calc;
    FLAG  started  = FALSE;

    /* With 32 bits the maximum possible is 4 gigabytes
       (about 4 billion bytes).

       " ,   ,   ,   "
        01234567890123

       Note that it never touches *(out + 13). */

    number = ONE_BILLION;
    for (i = 0; i <= 12; i++)
    {   if (i == 1 || (i >= 5 && ((i - 1) % 4) == 0))
        {   if (started)
            {   *(out + i) = groupsep;
            } else
            {   *(out + i) = ' ';
        }   }
        else
        {   if (thevalue >= number)
            {   calc = (UBYTE) (thevalue / number); // calc = (UBYTE) thevalue / number; was wrong!
            } else
            {   calc = 0;
            }
            if (calc || started || i == 12)
            {   *(out + i) = (char) ('0' + calc);
                started = TRUE;
                thevalue %= number;
            } else
            {   *(out + i) = ' ';
            }
            number /= 10;
}   }   }

EXPORT void fix_keyrects(void)
{   switch (machine)
    {
    case ARCADIA:
        if (arcadia_bigctrls)
        {   whichkeyrect = KEYRECT_FIRST_ARCADIA + arcadia_viewcontrolsas + 3;
#ifdef WIN32
            hostmachines[machine].controls = (arcadia_viewcontrolsas == 1) ? IDD_CONTROLS_MPT03_BIG : IDD_CONTROLS_ARCADIA_BIG;
#endif
        } else
        {   whichkeyrect = KEYRECT_FIRST_ARCADIA + arcadia_viewcontrolsas;
#ifdef WIN32
            hostmachines[machine].controls = (arcadia_viewcontrolsas == 1) ? IDD_CONTROLS_MPT03_SML : IDD_CONTROLS_ARCADIA_SML;
#endif
        }
    acase INTERTON:
        if (interton_bigctrls)
        {   whichkeyrect = KEYRECT_INTERTON_BIG;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_INTERTON_BIG;
#endif
        } else
        {   whichkeyrect = KEYRECT_INTERTON_SML;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_INTERTON_SML;
#endif
        }
    acase ELEKTOR:
        if (elektor_bigctrls)
        {   whichkeyrect = KEYRECT_ELEKTOR_BIG;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_ELEKTOR_BIG;
#endif
        } else
        {   whichkeyrect = KEYRECT_ELEKTOR_SML;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_ELEKTOR_SML;
#endif
        }
    acase PIPBUG:
        switch (pipbug_vdu)
        {
        case VDU_RADIOBULLETIN:
            whichkeyrect = KEYRECT_RADIOBULLETIN;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_RADIOBULLETIN;
#endif
        acase VDU_VT100:
            whichkeyrect = KEYRECT_VT100;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_VT100;
#endif
        adefault:
            whichkeyrect = KEYRECT_ELEKTERMINAL;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_ELEKTERMINAL;
#endif
        }
    acase INSTRUCTOR:
        if (si50_bigctrls)
        {   whichkeyrect = KEYRECT_SI50_BIG;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_SI50_BIG;
#endif
        } else
        {   whichkeyrect = KEYRECT_SI50_SML;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_SI50_SML;
#endif
        }
    acase MIKIT:
        if (mikit_bigctrls)
        {   whichkeyrect = KEYRECT_MIKIT_BIG;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_MIKIT_BIG;
#endif
        } else
        {   whichkeyrect = KEYRECT_MIKIT_SML;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_MIKIT_SML;
#endif
        }
    acase PONG:
        if (memmap == MEMMAP_8550)
        {   whichkeyrect = KEYRECT_FIRST_8550 + pong8550_viewcontrolsas;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_8550;
#endif
        } else
        {   // assert(memmap == MEMMAP_8600);
            whichkeyrect = KEYRECT_FIRST_8600 + pong8600_viewcontrolsas;
#ifdef WIN32
            hostmachines[machine].controls = IDD_CONTROLS_8600;
#endif
}   }   }

#ifdef WIN32
EXPORT void handle_keydown(UINT code)
#endif
#ifdef AMIGA
EXPORT void handle_keydown(UWORD code)
#endif
{   UWORD thekey; // usually but not always an ASCII character
    int   i,
          length;

#ifdef WIN32
    if (incli)
    {   return;
    } // implied else
    if (cheevos)
    {
#ifdef LOGCHEEVOS
        zprintf(TEXTPEN_VERBOSE, "RA_IsOverlayFullyVisible()\n");
#endif
        if (RA_IsOverlayFullyVisible())
        {   if (code == SCAN_ESCAPE)
            {   code = SCAN_PAUSE;
            } elif (code != SCAN_PAUSE)
            {   return;
    }   }   }
    code = scan_to_scan(code);
#endif
#ifdef AMIGA
    if
    (   showsidebars[wsm]
     && foundgames
     && ctrl()
    )
    {   switch (code)
        {
        case NM_WHEEL_UP:
            pending |= PENDING_SIDEBARUP;
            return;
        acase NM_WHEEL_DOWN:
            pending |= PENDING_SIDEBARDOWN;
            return;
    }   }
#endif

    if (code == SCAN_CAPSLOCK)
    {
#ifdef WIN32
        if (!capslockdown)
        {   capslockdown = TRUE;
            capslock = capslock ? FALSE : TRUE;
        }
#endif
#ifdef AMIGA
        KeyMatrix[code / 8] |= (1 << (code % 8));
        if (morphos)
        {   capslock = capslock ? FALSE : TRUE;
        } else
        {   capslock = TRUE;
        }
#endif
        update_capslock();
        return;
    }

    if (editscreen && !paused && edit_screen((UWORD) code))
    {   return;
    }

#ifdef AMIGA
    if (subwin[SUBWINDOW_HOSTKYBD].hwnd)
    {   SetGadgetAttrs(gadgets[GID_FIRSTKYBDGAD + (code & 0x7F)], subwin[SUBWINDOW_HOSTKYBD].hwnd, NULL, GA_Selected, TRUE, TAG_DONE); // this autorefreshes
    }
#endif

    if
    (   ISQWERTY
     && !paused
     && recmode != RECMODE_PLAY
     && queuepos < QUEUESIZE
#ifdef AMIGA
     && !alt()
#endif
    )
    {   KeyMatrix[code / 8] |= (1 << (code % 8));
        keyframes[code]++;

        if (machine == TYPERIGHT)
        {   if (ctrl())
            {   thekey = NC;
            } elif (shift())
            {   if (code == SCAN_TAB && showdebugger[wsm])
                {   debugger_enter();
                    return;
                } // implied else
                thekey = (keymap == KEYMAP_HOST) ? keyname[code].shifted[  KEYMAP_HOST] : keyname[code].tr_shifted;
            } elif (capslock)
            {   thekey = (keymap == KEYMAP_HOST) ? keyname[code].capslock[ KEYMAP_HOST] : keyname[code].tr_shifted;
            } else
            {   thekey = (keymap == KEYMAP_HOST) ? keyname[code].unshifted[KEYMAP_HOST] : keyname[code].tr_unshifted;
            }
            if (thekey == CR)
            {   thekey = LF;
            } elif (thekey == '^')
            {   thekey = '-'; // Type-right has no concept of '^'
        }   }
        elif
        (   ctrl()
#ifdef AMIGA
         && code != SCAN_UP
         && code != SCAN_DOWN
         && code != SCAN_LEFT
         && code != SCAN_RIGHT
#endif
        )
        {   if (shift())
            {   thekey = keyname[code].ctrlshift;
            } else
            {   thekey = keyname[code].ctrl;
        }   }
        elif (shift())
        {   if (code == SCAN_TAB && showdebugger[wsm])
            {   debugger_enter();
                return;
            } // implied else
            thekey =  specialshift(keyname[code].shifted[keymap]);
        } elif (capslock || machine == TWIN || !lowercase || (machine == CD2650 && cd2650_biosver != CD2650_IPL10 && cd2650_biosver != CD2650_IPL11))
        {   thekey =  keyname[code].capslock[keymap];
        } elif (machine == CD2650)
        {   thekey =  keyname[code].capslock[keymap] & 0x3F;
        } else
        {   thekey =  keyname[code].unshifted[keymap];
        }

#ifdef AMIGA
        if (machine == PIPBUG && pipbug_vdu == VDU_ELEKTERMINAL)
        {   switch (code)
            {
            case SCAN_PGUP: elekterminal_scroll(-16); return; // possible on OS4/MOS
            case SCAN_PGDN: elekterminal_scroll( 16); return; // possible on OS4/MOS
            case SCAN_UP:   elekterminal_scroll( -1); return;
            case SCAN_DOWN: elekterminal_scroll(  1); return;
        }   }
#endif

        switch (thekey)
        {
        case HI:
            if (machine != TYPERIGHT && !queuekeystrokes)
            {   queuekeystrokes = TRUE;
                updatemenu(MENUITEM_QUEUEKEYSTROKES);
            }
            length = (int) strlen(hostmachines[machine].titlebartext);
            for (i = 0; i < length; i++)
            {   if (machine != TWIN && lowercase)
                {   thequeue[queuepos++] = hostmachines[machine].titlebartext[i];
                } else
                {   thequeue[queuepos++] = toupper(hostmachines[machine].titlebartext[i]);
            }   }
            thequeue[queuepos++] = CR;
        return;
        case DATE:
            if (machine != TYPERIGHT && !queuekeystrokes)
            {   queuekeystrokes = TRUE;
                updatemenu(MENUITEM_QUEUEKEYSTROKES);
            }
            read_rtc();
            thequeue[queuepos++] = '0' + ( rtc.month        / 10); // MM-DD-YY format
            thequeue[queuepos++] = '0' + ( rtc.month        % 10);
            thequeue[queuepos++] = '-';
            thequeue[queuepos++] = '0' + ( rtc.day          / 10);
            thequeue[queuepos++] = '0' + ( rtc.day          % 10);
            thequeue[queuepos++] = '-';
            thequeue[queuepos++] = '0' + ((rtc.year  % 100) / 10);
            thequeue[queuepos++] = '0' + ((rtc.year  % 100) % 10);
            thequeue[queuepos++] = CR;
        return;
        case BRK:
        return;
        case NC:
            ;
        acase ESC:
            if (machine != TYPERIGHT)
            {   enqueue((UWORD) code, (TEXT) thekey);
                return;
            }
        adefault:
            enqueue((UWORD) code, (TEXT) thekey);
            return;
    }   }

#ifdef WIN32
    if
    (   (!ctrl() && !shift())
     || code == SCAN_PGUP
     || code == SCAN_PGDN
     || code == SCAN_HOME
     || code == SCAN_END
     || code == SCAN_APOSTROPHE
     || code == SCAN_LCTRL || code == SCAN_RCTRL
     || (machine == PONG           && !ctrl() && shift() && code == console[1]) // special casing for Shift+guest "A"
     || (memmap  == MEMMAP_MALZAK2 && !ctrl() && shift() && code == console[3]) // special casing for Shift+guest "RESET"
    )
    {   KeyMatrix[code / 8] |= (1 << (code % 8));
    }
    storedcode = code;
#endif
#ifdef AMIGA
    if
    (   (!alt() && (machine == TWIN || !ctrl()))
     || (code & 0x7F) == SCAN_CTRL
     || (code & 0x7F) == SCAN_LSHIFT
     || (code & 0x7F) == SCAN_RSHIFT
     || (code & 0x7F) == SCAN_LALT
     || (code & 0x7F) == SCAN_RALT
    )
    {   if (code < KEYUP)
        {   KeyMatrix[code          / 8] |=  (1 << (code % 8));
            keyframes[code]++;
        } else
        {   KeyMatrix[(code & 0x7F) / 8] &= ~(1 << (code % 8));
            keyframes[code & 0x7F] = 0;
            if (!queuekeystrokes && code == hostkey)
            {   guestkey = NC;
                hostkey  = (UWORD) -1;
    }   }   }
#endif

    if (subwin[SUBWINDOW_HOSTKYBD].hwnd)
    {   update_hostkybd();
    }

#ifdef AMIGA
    switch (code)
    {
    case SCAN_ESCAPE:
        if (confirm())
        {   pending |= PENDING_QUIT;
        }
    acase SCAN_APOSTROPHE:
        KeyMatrix[SCAN_APOSTROPHE / 8] |= (1 << (SCAN_APOSTROPHE % 8)); // needed for calc_wait()
    acase SCAN_P: // paused
        if (paused)
        {   emu_unpause();
        } elif (machine != TYPERIGHT)
        {   emu_pause();
        }
    acase SCAN_PLAY:
        if (paused)
        {   emu_unpause();
        } else
        {   emu_pause();
        }
    acase SCAN_F1:
        if (ctrl())
        {   if (shift())
            {   change_machine(MIKIT,      MEMMAP_MIKIT      , TRUE);
            } else
            {   if (size != 1) pending |= PENDING_1XSIZE;
        }   }
    acase SCAN_F2:
        if (ctrl())
        {   if (shift())
            {   change_machine(ZACCARIA,   MEMMAP_ASTROWARS  , TRUE);
            } else
            {   if (size != 2) pending |= PENDING_2XSIZE;
        }   }
    acase SCAN_F3:
        if (ctrl())
        {   if (shift())
            {   change_machine(ZACCARIA,   MEMMAP_GALAXIA    , TRUE);
            } else
            {   if (size != 3) pending |= PENDING_3XSIZE;
        }   }
    acase SCAN_F4:
        if (ctrl())
        {   if (shift())
            {   change_machine(ZACCARIA,   MEMMAP_LASERBATTLE, TRUE);
            } else
            {   if (size != 4) pending |= PENDING_4XSIZE;
        }   }
    acase SCAN_F5:  // reset
        if (ctrl())
        {   if (shift())
            {   change_machine(MALZAK,     MEMMAP_LAZARIAN   , TRUE);
            } else
            {   if (size != 5) pending |= PENDING_5XSIZE;
        }   }
        else
        {   project_reset(FALSE);
        }
    acase SCAN_F6:
        if (ctrl())
        {   if (shift())
            {   change_machine(MALZAK,     MEMMAP_MALZAK1    , TRUE);
            } else
            {   if (size != 6) pending |= PENDING_6XSIZE;
        }   }
    acase SCAN_F7:
        if (ctrl() && shift())
        {   change_machine(    MALZAK,     MEMMAP_MALZAK2    , TRUE);
        }
    acase SCAN_F8:
        if (ctrl() && shift())
        {   change_machine(    PONG,       MEMMAP_8550       , TRUE);
        }
    acase SCAN_F9:
        if (ctrl() && shift())
        {   change_machine(    PONG,       MEMMAP_8600       , TRUE);
        }
    acase SCAN_F10:
        if (ctrl() && shift())
        {   change_machine(    TYPERIGHT,  MEMMAP_TYPERIGHT  , TRUE);
        }
    acase SCAN_F11:
        if (!ctrl() && !shift())
        {   fullscreen = fullscreen ? FALSE : TRUE;
            docommand(MENUITEM_FULLSCREEN);
        }
    acase SCAN_FFWD:
        turbo = turbo ? FALSE : TRUE;
        docommand(MENUITEM_TURBO);
    acase SCAN_UP:
    case SCAN_LEFT:
        if
        (   ctrl()
         && showsidebars[wsm]
         && foundgames
         && ((struct IntuitionBase*) IntuitionBase)->ActiveWindow == MainWindowPtr // we should probably Lock/UnlockIBase()
        )
        {   pending |= PENDING_SIDEBARUP;
        }
    acase SCAN_PREV:
        if
        (   showsidebars[wsm]
         && foundgames
        )
        {   pending |= PENDING_SIDEBARUP;
        }
    acase SCAN_DOWN:
    case SCAN_RIGHT:
        if
        (   ctrl()
         && showsidebars[wsm]
         && foundgames
         && ((struct IntuitionBase*) IntuitionBase)->ActiveWindow == MainWindowPtr // we should probably Lock/UnlockIBase()
        )
        {   pending |= PENDING_SIDEBARDOWN;
        }
    acase SCAN_NEXT:
        if
        (   showsidebars[wsm]
         && foundgames
        )
        {   pending |= PENDING_SIDEBARDOWN;
        }
    acase SCAN_STOP:
        macro_stop();
    acase SCAN_RWND:
        macro_restartplayback();
#ifdef PROFILE
    acase SCAN_SLASH:
        printprofile();
#endif
    acase SCAN_MI:
        if (ctrl() && !shift() && speedup > SPEED_MIN)
        {   speedup--;
            update_speed();
        }
    acase SCAN_PL:
        if (ctrl() && !shift() && speedup < SPEED_MAX)
        {   speedup++;
            update_speed();
        }
    acase SCAN_TAB:
        if (!ISQWERTY || shift())
        {   if (showdebugger[wsm])
            {   ActivateWindow(MainWindowPtr);
                ActivateLayoutGadget(gadgets[GID_MA_LY1], MainWindowPtr, NULL, (Object) gadgets[GID_MA_ST4]);
        }   }
    acase SCAN_C:
        if (alt())
        {   ax[0] = ax[1] = ay[0] = ay[1] = ay[2] = ay[3] = machines[machine].digipos[1];
            do_axes();
        }
    acase SCAN_J:
        if (alt())
        {   swapped = swapped ? FALSE : TRUE;
            docommand(MENUITEM_SWAPPED);
        }
    acase SCAN_L:
        if (alt())
        {   docommand(MENUITEM_QUICKLOAD);
        }
    acase SCAN_S:
        if (alt())
        {   docommand(MENUITEM_QUICKSAVE);
        }
    acase SCAN_R:
        if (alt())
        {   project_reset(FALSE);
        }
    acase SCAN_W:
        if (alt())
        {   turbo = turbo ? FALSE : TRUE;
            docommand(MENUITEM_TURBO);
    }   }
#endif
}

#ifdef WIN32
EXPORT void handle_keyup(UINT code)
#endif
#ifdef AMIGA
EXPORT void handle_keyup(UWORD code)
#endif
{   code = scan_to_scan((int) code);

    KeyMatrix[code / 8] &= ~(1 << (code % 8));
    keyframes[code] = 0;

#ifdef AMIGA
    if (code == SCAN_CAPSLOCK && !morphos)
    {   capslock = FALSE;
        update_capslock();
        return;
    }
#endif
#ifdef WIN32
    if (code == SCAN_CAPSLOCK)
    {   capslockdown = FALSE;
    }
#endif

    if
    (   !queuekeystrokes
     && (UWORD) code == hostkey
#ifdef AMIGA
     && !alt()
#endif
    )
    {   guestkey = NC;
        hostkey  = (UWORD) -1;
    }

    if (subwin[SUBWINDOW_HOSTKYBD].hwnd)
    {
#ifdef AMIGA
        SetGadgetAttrs(gadgets[GID_FIRSTKYBDGAD + (code & 0x7F)], subwin[SUBWINDOW_HOSTKYBD].hwnd, NULL, GA_Selected, FALSE, TAG_DONE); // this autorefreshes
#endif
        update_hostkybd();
}   }

#ifdef AMIGA
MODULE FLAG alt(void)
{   if
    (   KeyDown(SCAN_LALT)
     || KeyDown(SCAN_RALT)
    )
    {   return TRUE;
    } else
    {   return FALSE;
}   }
#endif

EXPORT void play_ambient_sample(int whichsound)
{   if (ambient)
    {   play_sample(whichsound);
}   }

EXPORT void update_memory(FLAG force)
{   PERSIST UBYTE t;
    PERSIST int   i,
                  x, y,
                  whichaddr;
    PERSIST ULONG colour;
#ifdef WIN32
    PERSIST int   oldregionstart;
    PERSIST TEXT  tempstring[10 + 1]; // enough for "1234..7890"
    PERSIST HDC   MemMapRastPtr;
#endif
#ifdef AMIGA
    PERSIST int   oldregionlevel = -1;
#endif

    update_spriteeditor(force);

    if (!subwin[SUBWINDOW_MEMORY].hwnd)
    {   return;
    }

#ifdef WIN32
    if (repaintmemmap)
    {   repaintmemmap = FALSE;
        force = TRUE;
    }

    oldregionstart = regionstart;
    regionlevel = (ULONG) SendMessage
    (   GetDlgItem(subwin[SUBWINDOW_MEMORY].hwnd, IDC_MEMREGION),
        TBM_GETPOS,
        0,
        0
    );
    regionstart = regionlevel * MEMGADGETS;

    if (regionstart != oldregionstart || force)
    {   force = TRUE;

        sprintf(tempstring, "%02X00..%02XFF", regionstart / MEMGADGETS, regionstart / MEMGADGETS);
        DISCARD SetDlgItemText(subwin[SUBWINDOW_MEMORY].hwnd, IDL_REGIONDISPLAY, tempstring);
        for (i = 0; i < MEMGADGETS / 16; i++)
        {   sprintf(tempstring, "$%03Xx:", (regionstart / 16) + i);
            DISCARD SetDlgItemText(subwin[SUBWINDOW_MEMORY].hwnd, IDL_REGION0 + i, tempstring);
    }   }
#endif
#ifdef AMIGA
    if ((int) regionlevel != oldregionlevel)
    {   force = TRUE;
        oldregionlevel = regionlevel;
        SetGadgetAttrs
        (   gadgets[GID_ME_SL1], subwin[SUBWINDOW_MEMORY].hwnd, NULL,
            SLIDER_Level, regionlevel,
        TAG_DONE); // this autorefreshes
        regionstart = (int) (regionlevel * MEMGADGETS);
    }
    if (force)
    {   sprintf((char*) gtempstring, "%04X..%04X", regionstart, regionstart + MEMGADGETS - 1);
        SetGadgetAttrs(gadgets[GID_ME_ST1], subwin[SUBWINDOW_MEMORY].hwnd, NULL, STRINGA_TextVal, gtempstring, TAG_DONE); // this autorefreshes
        for (i = 0; i < MEMGADGETS / 16; i++)
        {   sprintf((char*) gtempstring, "$%03Xx:", (regionstart / 16) + i);
            SetGadgetAttrs(gadgets[GID_FIRSTMEMROWGAD + i], subwin[SUBWINDOW_MEMORY].hwnd, NULL, STRINGA_TextVal, gtempstring, TAG_DONE); // this autorefreshes
        }
        update_memory_system();
    }
#endif

    for (i = 0; i < MEMGADGETS; i++)
    {   t = memory[mirror_r[regionstart + i]];
        if (t != memorycontents[i] || force)
        {   memorycontents[i] = t;
            if (viewmemas == 0)
            {   hex1(MemoryStr[i], memorycontents[i]);
                MemoryStr[i][2] = EOS;
            } else
            {   MemoryStr[i][0] = guestchar(memorycontents[i]);
                MemoryStr[i][1] = EOS;
            }
            setmemory(i, MemoryStr[i]);
    }   }

#ifdef WIN32
    update_memorytips();
#endif
#ifdef AMIGA
    if (force)
    {   make_memorytips();
    }
#endif

    if (force || viewmemas2 != 1) // contents or coverage
    {   // assert(MEMMAPWIDTH * MEMMAPHEIGHT == 32 * KILOBYTE);
        switch (viewmemas2)
        {
        case 0: // contents
            for (y = 0; y < MEMMAPHEIGHT; y++)
            {   for (x = 0; x < MEMMAPWIDTH; x++)
                {   whichaddr = (y * MEMMAPWIDTH) + x;
                    if (memflags[whichaddr] & BREAKPOINT)
                    {   colour = EMURGBPEN_CYAN; // cyan (bp)
                    } elif (memflags[whichaddr] & WATCHPOINT)
                    {   colour = EMURGBPEN_ORANGE; // orange (wp)
                    } elif
                    (   mirror_r[whichaddr] != whichaddr
                     && mirror_w[whichaddr] != whichaddr
                    ) // purple (full mirror)
                    {
#ifdef WIN32
                        colour = 0x00010001 * memory[mirror_r[whichaddr]]; // purple (full mirror)
#endif
#ifdef AMIGA
                        if (memory[mirror_r[whichaddr]] == 0)
                        {   colour = EMURGBPEN_BLACK;
                        } elif (memory[mirror_r[whichaddr]] <= 0x7F)
                        {   colour = EMURGBPEN_DARKPURPLE;
                        } else
                        {   colour = EMURGBPEN_PURPLE;
                        }
#endif
                    } elif (memflags[whichaddr] & NOWRITE)
                    {
#ifdef WIN32
                        if (memflags[whichaddr] & NOREAD)
                        {   colour = 0x00010000 * memory[whichaddr]; // red (unmapped)
                        } else
                        {   colour =  0x00000001 * memory[whichaddr]; // blue (read-only)
                            colour += 0x00010100 * (memory[whichaddr] / 2);
                        }
#endif
#ifdef AMIGA
                        if (memflags[whichaddr] & NOREAD) // red (unmapped)
                        {   if (memory[whichaddr] == 0)
                            {   colour = EMURGBPEN_BLACK;
                            } elif (memory[whichaddr] <= 0x7F)
                            {   colour = EMURGBPEN_DARKRED;
                            } else
                            {   colour = EMURGBPEN_RED;
                        }   }
                        else // blue (read-only)
                        {   if (memory[whichaddr] == 0)
                            {   colour = EMURGBPEN_BLACK;
                            } elif (memory[whichaddr] <= 0x7F)
                            {   colour = EMURGBPEN_DARKBLUE;
                            } else
                            {   colour = EMURGBPEN_BLUE;
                        }   }
#endif
                    } elif (memflags[whichaddr] & NOREAD) // yellow (write-only)
                    {
#ifdef WIN32
                        colour = 0x00010100 * memory[whichaddr]; // yellow (write-only)
#endif
#ifdef AMIGA
                        if (memory[whichaddr] == 0)
                        {   colour = EMURGBPEN_BLACK;
                        } elif (memory[whichaddr] <= 0x7F)
                        {   colour = EMURGBPEN_DARKYELLOW;
                        } else
                        {   colour = EMURGBPEN_YELLOW;
                        }
#endif
                    } else // green (read/write)
                    {
#ifdef WIN32
                        colour = 0x00000100 * memory[whichaddr]; // green (read/write)
#endif
#ifdef AMIGA
                        if (memory[whichaddr] == 0)
                        {   colour = EMURGBPEN_BLACK;
                        } elif (memory[whichaddr] <= 0x7F)
                        {   colour = EMURGBPEN_DARKGREEN;
                        } else
                        {   colour = EMURGBPEN_GREEN;
                        }
#endif
                    }
                    DRAWMEMMAP(x, y, colour);
                    // perhaps red and purple should always be shown at full intensity?
            }   }
        acase 1: // memory map
            for (y = 0; y < MEMMAPHEIGHT; y++)
            {   for (x = 0; x < MEMMAPWIDTH; x++)
                {   whichaddr = (y * MEMMAPWIDTH) + x;
                    if (memflags[whichaddr] & BREAKPOINT)
                    {   colour = EMURGBPEN_CYAN; // cyan (bp)
                    } elif (memflags[whichaddr] & WATCHPOINT)
                    {   colour = EMURGBPEN_ORANGE; // orange (wp)
                    } elif
                    (   mirror_r[whichaddr] != whichaddr
                     || mirror_w[whichaddr] != whichaddr
                    )
                    {   colour = EMURGBPEN_PURPLE; // purple (full mirror)
                    } elif (memflags[whichaddr] & NOWRITE)
                    {   if (memflags[whichaddr] & NOREAD)
                        {   colour = EMURGBPEN_RED; // red (unmapped)
                        } else
                        {   colour = memory[whichaddr] ? EMURGBPEN_BLUE : EMURGBPEN_DARKBLUE; // blue (read-only)
                    }   }
                    elif (memflags[whichaddr] & NOREAD)
                    {   colour = EMURGBPEN_YELLOW; // yellow (write-only)
                    } else
                    {   colour = memory[whichaddr] ? EMURGBPEN_GREEN : EMURGBPEN_DARKGREEN; // green (read/write)
                    }
                    DRAWMEMMAP(x, y, colour);
            }   }
        acase 2: // coverage report
            for (y = 0; y < MEMMAPHEIGHT; y++)
            {   for (x = 0; x < MEMMAPWIDTH; x++)
                {   whichaddr = (y * MEMMAPWIDTH) + x;
                    if (coverage[whichaddr] & COVERAGE_WRITE)
                    {   if (coverage[whichaddr] & COVERAGE_READ)
                        {   colour = EMURGBPEN_GREEN;
                        } else
                        {   colour = EMURGBPEN_YELLOW;
                    }   }
                    elif (coverage[whichaddr] & COVERAGE_READ)
                    {   colour = EMURGBPEN_BLUE;
                    } elif (coverage[whichaddr] & (COVERAGE_OPCODEINT | COVERAGE_OPCODE | COVERAGE_OPERAND))
                    {   colour = EMURGBPEN_CYAN;
                    } elif (coverage[whichaddr] & COVERAGE_ADDRESS)
                    {   colour = EMURGBPEN_PURPLE;
                    } else
                    {   colour = EMURGBPEN_BLACK;
                    }
                    DRAWMEMMAP(x, y, colour);
        }   }   }

        wpa8(CANVAS_MEMMAP, 0, 0);
}   }

EXPORT void update_magnifier(void)
{   FAST int magscalex, magscaley,
             finex, finey,
             guestx, newguestx,
             guesty, newguesty,
             remx, remy,
             x, y;
#ifdef WIN32
    FAST int hostx, hosty;
    FAST HDC MagnifierRastPtr;
#endif

    magscalex = size * 2 * wide;
    magscaley = size * 2;

#ifdef WIN32
    hosttoguestmouse(&hostx, &hosty, &guestx, &guesty, &remx, &remy);
    SetWindowPos(MagnifierWindowPtr, HWND_TOP, hostx - (MAGNIFIERWIDTH  / 2), hosty - (MAGNIFIERHEIGHT / 2), MAGNIFIERWIDTH, MAGNIFIERHEIGHT, SWP_NOSIZE);
#endif
#ifdef AMIGA
    hosttoguestmouse(NULL  , NULL  , &guestx, &guesty, &remx, &remy);
    lockscreen(TRUE);
    ChangeWindowBox
    (   MagnifierWindowPtr,
        MainWindowPtr->LeftEdge + MainWindowPtr->MouseX - (MAGNIFIERWIDTH  / 2),
        MainWindowPtr->TopEdge  + MainWindowPtr->MouseY - (MAGNIFIERHEIGHT / 2),
        (ScreenPtr->WBorLeft * 2) + MAGNIFIERWIDTH,
        (ScreenPtr->WBorTop  * 2) + MAGNIFIERHEIGHT
    );
    unlockscreen();
#endif

    guestx -= MAGNIFIERWIDTH  / magscalex / 2;
    guesty -= MAGNIFIERHEIGHT / magscaley / 2;
    newguesty = guesty;
    finey = remy * 2;
    for (y = 0; y < MAGNIFIERHEIGHT; y++)
    {   newguestx = guestx;
        finex = remx * 2;
        for (x = 0; x < MAGNIFIERWIDTH; x++)
        {   if
            (   newguestx >= 0
             && newguestx <  machines[machine].width
             && newguesty >= 0
             && newguesty <  machines[machine].height
            )
            {   if (rotating)
                {   DRAWMAGNIFIER(x, y, screen[newguesty][machines[machine].width - 1 - newguestx]);
                } else
                {   DRAWMAGNIFIER(x, y, screen[newguestx][                              newguesty]);
            }   }
            else
            {   DRAWMAGNIFIER(x, y, BORDERPEN);
            }
            if (finex == magscalex - 1)
            {   finex = 0;
                newguestx++;
            } else
            {   finex++;
        }   }
        if (finey == magscaley - 1)
        {   finey = 0;
            newguesty++;
        } else
        {   finey++;
    }   }

    wpa8(CANVAS_MAGNIFIER, 0, 0);
}

EXPORT int parse_hexbyte(void)
{   int number;

    if (strlen(gtempstring) != 2)
    {   return -1;
    }
    gtempstring[0] = toupper(gtempstring[0]);
    gtempstring[1] = toupper(gtempstring[1]);
    if     (gtempstring[0] >= 'A' && gtempstring[0] <= 'F')
    {   number =  (gtempstring[0] - 'A' + 10) * 16;
    } elif (gtempstring[0] >= '0' && gtempstring[0] <= '9')
    {   number =  (gtempstring[0] - '0'     ) * 16;
    } else return -1;
    if     (gtempstring[1] >= 'A' && gtempstring[1] <= 'F')
    {   number += (gtempstring[1] - 'A' + 10);
    } elif (gtempstring[1] >= '0' && gtempstring[1] <= '9')
    {   number += (gtempstring[1] - '0'     );
    } else return -1;

    return number;
}

EXPORT void update_slider(int which)
{   TRANSIENT ULONG number;
#ifdef AMIGA
    PERSIST   UWORD gradients[1 + 1] = { 0, (UWORD) ~0 };
#endif

    switch (which)
    {
    case 0: // Red--------------------------------------------------------
        number = (ULONG) getred(colourset, palettepen);
#ifdef WIN32
        sl_set(SUBWINDOW_PALETTE, IDC_RED, 255 - number);

        sprintf(gtempstring, "%d", number);
        st_set(SUBWINDOW_PALETTE, IDC_REDDEC);
#endif
#ifdef AMIGA
        sl_set(SUBWINDOW_PALETTE, IDC_RED, number);

        SetGadgetAttrs(gadgets[IDC_REDDEC], subwin[SUBWINDOW_PALETTE].hwnd, NULL, INTEGER_Number, number, TAG_DONE); // this autorefreshes
#endif
        sprintf((char*) gtempstring, "%02X", (unsigned int) number);
        st_set(SUBWINDOW_PALETTE, IDC_REDHEX);
    acase 1: // Green-----------------------------------------------------
        number = (ULONG) getgreen(colourset, palettepen);
#ifdef WIN32
        sl_set(SUBWINDOW_PALETTE, IDC_GREEN, 255 - number);

        sprintf(gtempstring, "%d", number);
        st_set(SUBWINDOW_PALETTE, IDC_GREENDEC);
#endif
#ifdef AMIGA
        sl_set(SUBWINDOW_PALETTE, IDC_GREEN, number);

        SetGadgetAttrs(gadgets[IDC_GREENDEC], subwin[SUBWINDOW_PALETTE].hwnd, NULL, INTEGER_Number, number, TAG_DONE); // this autorefreshes
#endif
        sprintf((char*) gtempstring, "%02X", (unsigned int) number);
        st_set(SUBWINDOW_PALETTE, IDC_GREENHEX);
    acase 2: // Blue------------------------------------------------------
        number = (ULONG) getblue(colourset, palettepen);
#ifdef WIN32
        sl_set(SUBWINDOW_PALETTE, IDC_BLUE, 255 - number);

        sprintf(gtempstring, "%d", number);
        st_set(SUBWINDOW_PALETTE, IDC_BLUEDEC);
#endif
#ifdef AMIGA
        sl_set(SUBWINDOW_PALETTE, IDC_BLUE, number);

        SetGadgetAttrs(gadgets[IDC_BLUEDEC], subwin[SUBWINDOW_PALETTE].hwnd, NULL, INTEGER_Number, number, TAG_DONE); // this autorefreshes
#endif
        sprintf((char*) gtempstring, "%02X", (unsigned int) number);
        st_set(SUBWINDOW_PALETTE, IDC_BLUEHEX);
#ifdef AMIGA
    acase 3: // Brightness------------------------------------------------
        GetAttr(WHEEL_Brightness, (Object*) gadgets[GID_PL_CW1], &number);
        number = (number & 0xFF000000) >> 24;
        sl_set(SUBWINDOW_PALETTE, GID_PL_SL4, number);

        gradients[0] = guestpens[palettepen];
        SetGadgetAttrs(gadgets[GID_PL_GS1], subwin[SUBWINDOW_PALETTE].hwnd, NULL, GRAD_PenArray, gradients, TAG_DONE); // this autorefreshes
#endif
}   }

EXPORT void checkcolours(void)
{   int i;

    resetdisabled = TRUE;
    for (i = 0; i < GUESTCOLOURS; i++)
    {   if
        (
#ifdef WIN32
            (pencolours[colourset][i]       & 0x00FFFFFF) !=   defpencolours[colourset][i]
#endif
#ifdef AMIGA
            (pencolours[colourset][i].red   & 0xFF000000) != ((defpencolours[colourset][i] & 0x00FF0000) <<  8)
         || (pencolours[colourset][i].green & 0xFF000000) != ((defpencolours[colourset][i] & 0x0000FF00) << 16)
         || (pencolours[colourset][i].blue  & 0xFF000000) != ((defpencolours[colourset][i] & 0x000000FF) << 24)
#endif
        )
        {   resetdisabled = FALSE;
            return; // for speed
}   }   }

EXPORT void play_bell(int kind)
{   // kind is 0 for machine bell, 1 for Centronics Model 306C printer bell

    if (kind == 0)
    {   belling[0] =   5; // 0.1 seconds (5 frames) (Radio Bulletin VDU)
    } else
    {   belling[1] = 120; // 2 seconds (120 frames) (Centronics Model 306C)
    }
    playsound(FALSE);
}

EXPORT void set_filename(void)
{   switch (memmap)
    {
    case  MEMMAP_ASTROWARS:                          changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "AstroWars.cos");
    acase MEMMAP_GALAXIA:                            changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "Galaxia.cos");
    acase MEMMAP_LASERBATTLE:                        changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "LaserBattle.cos");
    acase MEMMAP_LAZARIAN:                           changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "Lazarian.cos");
    acase MEMMAP_MALZAK1:                            changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "Malzak1.cos");
    acase MEMMAP_MALZAK2:                            changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "Malzak2.cos");
    acase MEMMAP_8550:        if (pong_machine == 0) changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "AY-3-8500.cos");
                              else                   changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "AY-3-8550.cos");
    acase MEMMAP_8600:                               changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "AY-3-8600.cos");
    acase MEMMAP_TYPERIGHT:                          changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "Type-right.cos");
    adefault:                                        changefilepart((STRPTR) paths[PATHS_GAMES].filename, (STRPTR) paths[PATHS_GAMES].path, (STRPTR) file_game, "");
}   }

EXPORT void expect_cpu(int expected)
{   FAST UBYTE t;
    FAST UWORD tt;
    FAST int   i;

    if (whichcpu != expected)
    {   for (i = 0; i <= 6; i++)
        {   t = r[i]; r[i] = other_r[i]; other_r[i] = t;
        }
        t  = psu; psu = other_psu; other_psu = t;
        t  = psl; psl = other_psl; other_psl = t;
        for (i = 0; i <= 6; i++)
        {   tt = ras[i]; ras[i] = other_ras[i]; other_ras[i] = tt;
        }
        tt = iar; iar = other_iar; other_iar = tt;
}   }

EXPORT void configure(void)
{   int i;

    switch (machine)
    {
    case INTERTON:
        if
        (   whichgame == I_TETRISPOS1
         || whichgame == I_TETRISPOS2
         || whichgame == I_TETRISPOS3
        )
        {   machines[machine].digipos[0] = 0x0C;
            machines[machine].digipos[1] = 0x34;
            machines[machine].digipos[2] = 0x58;
        } else
        {   machines[machine].digipos[0] =    1;
            machines[machine].digipos[1] =  112;
            machines[machine].digipos[2] =  225;
        }
    acase ELEKTOR:
        if
        (   whichgame == ENTERPRISE1POS1
         || whichgame == ENTERPRISE1POS2
         || whichgame == HAMISH1POS1
         || whichgame == HAMISH1POS2
         || whichgame == HAMISH1POS3
         || whichgame == LAUNCHINGPOS1
         || whichgame == LAUNCHINGPOS2
        )
        {   machines[machine].digipos[0] =   0;
            machines[machine].digipos[1] =   1;
         // machines[machine].digipos[2] = 225;
        } else
        {   machines[machine].digipos[0] =   1;
            machines[machine].digipos[1] = 111;
         // machines[machine].digipos[2] = 225;
    }   }

    ppc = machines[machine].ppc;
    if (whichgame == -1)
    {   if (machine == ARCADIA || machine == INTERTON)
        {   cpl = 227;
        } elif (machine == ELEKTOR)
        {   cpl = 226;
        }
        for (i = 0; i < 6; i++)
        {   p1sprcol[i] =
            p2sprcol[i] = 0;
        }
        for (i = 0; i < 4; i++)
        {   p1bgcol[i]  =
            p2bgcol[i]  = 0;
        }
        key1            = GUESTKEY_2;
        key2            = GUESTKEY_1;
        key3            = GUESTKEY_3;
        key4            = GUESTKEY_0;
        sensitivity[0]  =
        sensitivity[1]  = SENSITIVITY_DEFAULT;
        firstrow        = 26;
        lastrow         = -1;
        udgflips        =
        spriteflips     = 0;
        for (i = 0; i < 4; i++)
        {   protect[    i] =
            multisprite[i] = FALSE;
        }
        pipbug_periph   = PERIPH_PRINTER;
        whichoverlay    = memmapinfo[memmap].overlay;
        /* We don't set these:
            elektor_biosver
            pipbug_biosver
            pipbug_baudrate
            pipbug_vdu
            binbug_biosver
            binbug_baudrate
            cpb
            cd2650_biosver
            cd2650_vdu
            phunsy_biosver
            selbst_biosver
            region
            flagline
            darkenbg
            si50_io
            si50_is
            si50_id
            fastselbst */
    } else
    {   switch (machine)
        {
        case ARCADIA:
            if (known[whichgame].bios != REGION_ANY)
            {   region    = (ULONG) known[whichgame].bios;
            }
            flagline      =         known[whichgame].flagline;
        acase INTERTON:
            darkenbg      =         known[whichgame].flagline;
        acase ELEKTOR:
            elektor_biosver =       known[whichgame].bios;
            darkenbg      =         known[whichgame].flagline;
            if (whichgame == SUBMARINESRACINGPOS)
            {   ppc       = 2;
            }
        acase PIPBUG: pipbug_biosver  = known[whichgame].bios;
                      if (known[whichgame].swapped == PIPBUG_BAUDRATE_ANY)
                      {   switch (pipbug_biosver)
                          {
                          case  PIPBUG_ARTEMIS:     pipbug_baudrate = PIPBUG_BAUDRATE_4800;
                          acase PIPBUG_HYBUG:       pipbug_baudrate = PIPBUG_BAUDRATE_300;
                          acase PIPBUG_PIPBUG1BIOS: pipbug_baudrate = BAUDRATE_DEFAULTPIPBUG1;
                          acase PIPBUG_PIPBUG2BIOS: pipbug_baudrate = BAUDRATE_DEFAULTPIPBUG2;
                      }   }
                      else
                      {   pipbug_baudrate = known[whichgame].swapped;
                      }
                      if (known[whichgame].flagline != VDU_ANY)
                      {   pipbug_vdu      = known[whichgame].flagline;
                      }
                      switch (pipbug_vdu)
                      {
                      case  VDU_ELEKTERMINAL:  docommand2(MENUOPT_ELEKTERMINAL);
                      acase VDU_LCVDU_NARROW:  docommand2(MENUOPT_LCVDU_NARROW);
                      acase VDU_LCVDU_WIDE:    docommand2(MENUOPT_LCVDU_WIDE);
                      acase VDU_RADIOBULLETIN: docommand2(MENUOPT_RADIOBULLETIN);
                      acase VDU_SVT100:        docommand2(MENUOPT_SVT100);
                      acase VDU_VT100:         docommand2(MENUOPT_VT100);
                      }
                      switch (whichgame)
                      {
                      case  FURNACEPOS1:
                      case  FURNACEPOS2:
                      case  FURNACEPOS3:      pipbug_periph = PERIPH_FURNACE;
                      acase LINEARISATIEPOS1:
                      case  LINEARISATIEPOS2: pipbug_periph = PERIPH_LINEARISATIE;
                      acase MAGNETOMETERPOS:  pipbug_periph = PERIPH_MAGNETOMETER;
                      adefault:               pipbug_periph = PERIPH_PRINTER;
                      }
        acase BINBUG: binbug_biosver  = known[whichgame].bios;
                      if (known[whichgame].swapped == BINBUG_BAUDRATE_ANY)
                      {   switch (binbug_biosver)
                          {
                          case BINBUG_61:  binbug_baudrate = BINBUG_BAUDRATE_150;
                                           cpb             = 6667; // 6666.6' CPU cycles per teletype bit (150 baud at 1 MHz or 300 baud at 2 MHz)
                          adefault:        binbug_baudrate = BINBUG_BAUDRATE_300;
                                           cpb             = 3333; // 3333.3' CPU cycles per teletype bit (300 baud at 1 MHz or 600 baud at 2 MHz)
                      }   }
                      else
                      {   binbug_baudrate = known[whichgame].swapped;
                      }
        acase INSTRUCTOR:
            si50_id        = (int)    known[whichgame].spriteflips;
            si50_is        = (int)    known[whichgame].udgflips;
            si50_io        =          known[whichgame].flagline;
        acase CD2650:
            cd2650_biosver =          known[whichgame].bios;
            cd2650_vdu     =          known[whichgame].flagline;
        acase PHUNSY:
            phunsy_biosver =          known[whichgame].bios;
            startaddr_h    = (UBYTE) (known[whichgame].startaddr / 256);
            startaddr_l    = (UBYTE) (known[whichgame].startaddr % 256);
        acase SELBST:
            selbst_biosver =          known[whichgame].bios;
            fastselbst     =          known[whichgame].flagline ? FALSE : TRUE;
            machines[SELBST].cpf = fastselbst ? 20000.0 : 0.02;
            update_speed();
        }
        sensitivity[0]    =
        sensitivity[1]    = (int)   known[whichgame].sensitivity;
        analog            = (ULONG) known[whichgame].analog;
        if (machine != PIPBUG)
        {   swapped       = (ULONG) known[whichgame].swapped;
        }
        key1              = (int)   known[whichgame].key1;
        key2              = (int)   known[whichgame].key2;
        key3              = (int)   known[whichgame].key3;
        key4              = (int)   known[whichgame].key4;
        for (i = 0; i < 4; i++)
        {   p1bgcol[i]    = (int)   known[whichgame].p1bgcol[i];
            p2bgcol[i]    = (int)   known[whichgame].p2bgcol[i];
        }
        for (i = 0; i < 6; i++)
        {   p1sprcol[i]   = (int)   known[whichgame].p1sprcol[i];
            p2sprcol[i]   = (int)   known[whichgame].p2sprcol[i];
        }
        if (known[whichgame].firstcodecomment != -1)
        {   // assert(known[whichgame].lastcodecomment != -1);
            for (i = known[whichgame].firstcodecomment; i <= known[whichgame].lastcodecomment; i++)
            {   memflags[codecomment[i].address] |= COMMENTED;
        }   }
        whichoverlay      = (int)   known[whichgame].whichoverlay;
        if ((machine == ARCADIA || machine == INTERTON || machine == ELEKTOR) && known[whichgame].cpl)
        {   cpl           = (int)   known[whichgame].cpl;
        } else
        {   cpl           = 227;
        }

        if (machine != PIPBUG && machine != INSTRUCTOR) // because these machines use these known[] structure fields for other purposes
        {   if (known[whichgame].demultiplex || known[whichgame].spriteflips || known[whichgame].udgflips)
            {   firstrow    =  known[whichgame].firstrow;
                lastrow     =  known[whichgame].lastrow;
                udgflips    =  known[whichgame].udgflips;
                spriteflips =  known[whichgame].spriteflips;
                if (machine == INTERTON || machine == ELEKTOR)
                {   multisprite[0] = (known[whichgame].demultiplex & 0x80) ? TRUE : FALSE;
                    multisprite[1] = (known[whichgame].demultiplex & 0x40) ? TRUE : FALSE;
                    multisprite[2] = (known[whichgame].demultiplex & 0x20) ? TRUE : FALSE;
                    multisprite[3] = (known[whichgame].demultiplex & 0x10) ? TRUE : FALSE;
                    protect[    0] = (known[whichgame].demultiplex & 0x08) ? FALSE : TRUE;
                    protect[    1] = (known[whichgame].demultiplex & 0x04) ? FALSE : TRUE;
                    protect[    2] = (known[whichgame].demultiplex & 0x02) ? FALSE : TRUE;
                    protect[    3] = (known[whichgame].demultiplex & 0x01) ? FALSE : TRUE;
                } elif (machine == ARCADIA)
                {   protect[0]     = (known[whichgame].demultiplex & 0x08) ? TRUE : FALSE;
                    protect[1]     = (known[whichgame].demultiplex & 0x04) ? TRUE : FALSE;
                    protect[2]     = (known[whichgame].demultiplex & 0x02) ? TRUE : FALSE;
                    protect[3]     = (known[whichgame].demultiplex & 0x01) ? TRUE : FALSE;
            }   }
            else
            {   spriteflips = 0;
                udgflips = 0;
}   }   }   }
