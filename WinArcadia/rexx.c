// INCLUDES---------------------------------------------------------------

#include <stdio.h>
#include <string.h>

#define INCL_RXFUNC
#define INCL_RXSUBCOM
#define INCL_RXSYSEXIT
#include "rexxsaa.h"

#include "ibm.h"
#define EXEC_TYPES_H
#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT FLAG   skiphostname            = FALSE;
EXPORT int    quiet                   = FALSE;
EXPORT STRPTR rexxwhere;

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                 forcepause,
                                  iconified,
                                  pausing,
                                  rexx;
IMPORT       TEXT                 autotext[GAMEINFOLINES][80 + 1],
                                  hostname[256 + 1],
                                  thearg[7][MAX_PATH + 80 + 1],
                                  userinput[MAX_PATH + 80 + 1];
IMPORT       UBYTE                memory[32 * KILOBYTE];
IMPORT       UWORD                netport;
IMPORT       ULONG                turbo;
IMPORT       int                  CatalogPtr, // APTR doesn't work
                                  crippled,
                                  game,
                                  machine,
                                  memmap,
                                  showdebugger[2],
                                  speedup,
                                  whichgame,
                                  winleftx,
                                  wintopy,
                                  wsm;
IMPORT       HWND                 MainWindowPtr;
IMPORT const struct KnownStruct   known[KNOWNGAMES];
IMPORT       struct MachineStruct machines[MACHINES];
IMPORT const struct MenuStruct    menuinfo1[MENUITEMS],
                                  menuinfo2[MENUOPTS];
IMPORT       struct PathStruct    paths[PATHS];

// NODULE VARIABLES-------------------------------------------------------

MODULE STRPTR error;

// MODULE FUNCTIONS-------------------------------------------------------

APIRET APIENTRY rexx_activate(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_activatewindow(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_clear(           CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_client(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closecontrols(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closedips(       CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closediskdrive(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closegameinfo(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closegamepads(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closekeyboard(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closememory(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closemonitor(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closemusic(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closeopcodes(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closepalette(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closesprites(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_closetapedeck(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_cmdshell(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_copy(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_copytext(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_deactivate(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_debugger(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getattr(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getcredits(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_gethostname(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getmachine(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getmemmap(       CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getname(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getport(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getreference(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_getversion(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_help(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_jumptomonitor(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_menu(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_movewindow(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_new(             CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_open(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opencontrols(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opendips(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opendiskdrive(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opengamepads(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opengameinfo(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openkeyboard(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openmemory(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openmonitor(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openmusic(       CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openopcodes(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_openpalette(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opensprites(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_opentapedeck(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_paste(           CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_pause(           CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_peek(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_quit(            CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_revert(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_runmachine(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_saveacbm(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_saveas(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_savebmp(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_savegif(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_saveilbm(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_savepcx(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_savepng(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_savetiff(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_server(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_setmachine(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_setport(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_setspeed(        CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_turbo(           CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_unpause(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_viewhighscores(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_windowtoback(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
APIRET APIENTRY rexx_windowtofront(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr);
LONG   APIENTRY rexx_rxsio(LONG ExitNumber, LONG Subfunction, PEXIT ParmBlock);
ULONG  APIENTRY rexx_any(PRXSTRING command, PUSHORT flags, PRXSTRING retstr);

// EXPORTED CODE----------------------------------------------------------

EXPORT void register_rexx(void)
{   if
    (   RexxRegisterFunctionExe("ACTIVATE"        , (RexxFunctionHandler*) rexx_activate        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("ACTIVATEWINDOW"  , (RexxFunctionHandler*) rexx_activatewindow  ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLEAR"           , (RexxFunctionHandler*) rexx_clear           ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLIENT"          , (RexxFunctionHandler*) rexx_client          ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSECONTROLS"   , (RexxFunctionHandler*) rexx_closecontrols   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEDIPS"       , (RexxFunctionHandler*) rexx_closedips       ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEDISKDRIVE"  , (RexxFunctionHandler*) rexx_closediskdrive  ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEGAMEINFO"   , (RexxFunctionHandler*) rexx_closegameinfo   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEGAMEPADS"   , (RexxFunctionHandler*) rexx_closegamepads   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEKEYBOARD"   , (RexxFunctionHandler*) rexx_closekeyboard   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEMEMORY"     , (RexxFunctionHandler*) rexx_closememory     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEMONITOR"    , (RexxFunctionHandler*) rexx_closemonitor    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEMUSIC"      , (RexxFunctionHandler*) rexx_closemusic      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEOPCODES"    , (RexxFunctionHandler*) rexx_closeopcodes    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSEPALETTE"    , (RexxFunctionHandler*) rexx_closepalette    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSESPRITES"    , (RexxFunctionHandler*) rexx_closesprites    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CLOSETAPEDECK"   , (RexxFunctionHandler*) rexx_closetapedeck   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("CMDSHELL"        , (RexxFunctionHandler*) rexx_cmdshell        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("COPY"            , (RexxFunctionHandler*) rexx_copy            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("COPYTEXT"        , (RexxFunctionHandler*) rexx_copytext        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("DEACTIVATE"      , (RexxFunctionHandler*) rexx_deactivate      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("DEBUGGER"        , (RexxFunctionHandler*) rexx_debugger        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETATTR"         , (RexxFunctionHandler*) rexx_getattr         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETCREDITS"      , (RexxFunctionHandler*) rexx_getcredits      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETHOSTNAME"     , (RexxFunctionHandler*) rexx_gethostname     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETMACHINE"      , (RexxFunctionHandler*) rexx_getmachine      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETMEMMAP"       , (RexxFunctionHandler*) rexx_getmemmap       ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETNAME"         , (RexxFunctionHandler*) rexx_getname         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETPORT"         , (RexxFunctionHandler*) rexx_getport         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETREFERENCE"    , (RexxFunctionHandler*) rexx_getreference    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("GETVERSION"      , (RexxFunctionHandler*) rexx_getversion      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("HELP"            , (RexxFunctionHandler*) rexx_help            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("HIDE"            , (RexxFunctionHandler*) rexx_deactivate      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("JUMPTOMONITOR"   , (RexxFunctionHandler*) rexx_jumptomonitor   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("NEW"             , (RexxFunctionHandler*) rexx_new             ) != RXFUNC_OK
     || RexxRegisterFunctionExe("MENU"            , (RexxFunctionHandler*) rexx_menu            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("MOVEWINDOW"      , (RexxFunctionHandler*) rexx_movewindow      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPEN"            , (RexxFunctionHandler*) rexx_open            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENCONTROLS"    , (RexxFunctionHandler*) rexx_opencontrols    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENDIPS"        , (RexxFunctionHandler*) rexx_opendips        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENDISKDRIVE"   , (RexxFunctionHandler*) rexx_opendiskdrive   ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENGAMEPADS"    , (RexxFunctionHandler*) rexx_opengamepads    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENGAMEINFO"    , (RexxFunctionHandler*) rexx_opengameinfo    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENKEYBOARD"    , (RexxFunctionHandler*) rexx_openkeyboard    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENMEMORY"      , (RexxFunctionHandler*) rexx_openmemory      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENMONITOR"     , (RexxFunctionHandler*) rexx_openmonitor     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENMUSIC"       , (RexxFunctionHandler*) rexx_openmusic       ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENOPCODES"     , (RexxFunctionHandler*) rexx_openopcodes     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENPALETTE"     , (RexxFunctionHandler*) rexx_openpalette     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENSPRITES"     , (RexxFunctionHandler*) rexx_opensprites     ) != RXFUNC_OK
     || RexxRegisterFunctionExe("OPENTAPEDECK"    , (RexxFunctionHandler*) rexx_opentapedeck    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("PASTE"           , (RexxFunctionHandler*) rexx_paste           ) != RXFUNC_OK
     || RexxRegisterFunctionExe("PAUSE"           , (RexxFunctionHandler*) rexx_pause           ) != RXFUNC_OK
     || RexxRegisterFunctionExe("PEEK"            , (RexxFunctionHandler*) rexx_peek            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("QUIT"            , (RexxFunctionHandler*) rexx_quit            ) != RXFUNC_OK
     || RexxRegisterFunctionExe("RELOAD"          , (RexxFunctionHandler*) rexx_revert          ) != RXFUNC_OK
     || RexxRegisterFunctionExe("REVERT"          , (RexxFunctionHandler*) rexx_revert          ) != RXFUNC_OK
     || RexxRegisterFunctionExe("RUNMACHINE"      , (RexxFunctionHandler*) rexx_runmachine      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEACBM"        , (RexxFunctionHandler*) rexx_saveacbm        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEAS"          , (RexxFunctionHandler*) rexx_saveas          ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEBMP"         , (RexxFunctionHandler*) rexx_savebmp         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEGIF"         , (RexxFunctionHandler*) rexx_savegif         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEILBM"        , (RexxFunctionHandler*) rexx_saveilbm        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEPCX"         , (RexxFunctionHandler*) rexx_savepcx         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVEPNG"         , (RexxFunctionHandler*) rexx_savepng         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SAVETIFF"        , (RexxFunctionHandler*) rexx_savetiff        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SERVER"          , (RexxFunctionHandler*) rexx_server          ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SETMACHINE"      , (RexxFunctionHandler*) rexx_setmachine      ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SETPORT"         , (RexxFunctionHandler*) rexx_setport         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SETSPEED"        , (RexxFunctionHandler*) rexx_setspeed        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("SHOW"            , (RexxFunctionHandler*) rexx_activate        ) != RXFUNC_OK
     || RexxRegisterFunctionExe("TURBO"           , (RexxFunctionHandler*) rexx_turbo           ) != RXFUNC_OK
     || RexxRegisterFunctionExe("UNPAUSE"         , (RexxFunctionHandler*) rexx_unpause         ) != RXFUNC_OK
     || RexxRegisterFunctionExe("VIEWHIGHSCORES"  , (RexxFunctionHandler*) rexx_viewhighscores  ) != RXFUNC_OK
     || RexxRegisterFunctionExe("WINDOWTOBACK"    , (RexxFunctionHandler*) rexx_windowtoback    ) != RXFUNC_OK
     || RexxRegisterFunctionExe("WINDOWTOFRONT"   , (RexxFunctionHandler*) rexx_windowtofront   ) != RXFUNC_OK
    )
    {   zprintf(TEXTPEN_ERROR, LLL(MSG_REXXERROR1, "Can't register REXX function(s)!\n\n"));
    }
    if (RexxRegisterSubcomExe("WINARCADIA", rexx_any, NULL) != RXEXIT_OK)
    {   zprintf(TEXTPEN_ERROR, LLL(MSG_REXXERROR2, "Can't register REXX command handler!\n\n"));
    }
    if (RexxRegisterExitExe("RXSIO", rexx_rxsio, NULL) != RXEXIT_OK)
    {   zprintf(TEXTPEN_ERROR, LLL(MSG_REXXERROR2, "Can't register REXX I/O handler!\n\n"));
}   }

EXPORT void deregister_rexx(void)
{   RexxDeregisterSubcom("WINARCADIA", NULL); // must be done before deregistering any of the functions

    RexxDeregisterFunction("ACTIVATE");
    RexxDeregisterFunction("ACTIVATEWINDOW");
    RexxDeregisterFunction("CLEAR");
    RexxDeregisterFunction("CLIENT");
    RexxDeregisterFunction("CLOSECONTROLS");
    RexxDeregisterFunction("CLOSEDIPS");
    RexxDeregisterFunction("CLOSEDISKDRIVE");
    RexxDeregisterFunction("CLOSEGAMEINFO");
    RexxDeregisterFunction("CLOSEGAMEPADS");
    RexxDeregisterFunction("CLOSEKEYBOARD");
    RexxDeregisterFunction("CLOSEMEMORY");
    RexxDeregisterFunction("CLOSEMONITOR");
    RexxDeregisterFunction("CLOSEMUSIC");
    RexxDeregisterFunction("CLOSEOPCODES");
    RexxDeregisterFunction("CLOSEPALETTE");
    RexxDeregisterFunction("CLOSESPRITES");
    RexxDeregisterFunction("CLOSETAPEDECK");
    RexxDeregisterFunction("CMDSHELL");
    RexxDeregisterFunction("COPY");
    RexxDeregisterFunction("COPYTEXT");
    RexxDeregisterFunction("DEACTIVATE");
    RexxDeregisterFunction("DEBUGGER");
    RexxDeregisterFunction("GETATTR");
    RexxDeregisterFunction("GETCREDITS");
    RexxDeregisterFunction("GETHOSTNAME");
    RexxDeregisterFunction("GETMACHINE");
    RexxDeregisterFunction("GETMEMMAP");
    RexxDeregisterFunction("GETNAME");
    RexxDeregisterFunction("GETPORT");
    RexxDeregisterFunction("GETREFERENCE");
    RexxDeregisterFunction("GETVERSION");
    RexxDeregisterFunction("HELP");
    RexxDeregisterFunction("HIDE");
    RexxDeregisterFunction("JUMPTOMONITOR");
    RexxDeregisterFunction("MENU");
    RexxDeregisterFunction("MOVEWINDOW");
    RexxDeregisterFunction("NEW");
    RexxDeregisterFunction("OPEN");
    RexxDeregisterFunction("OPENCONTROLS");
    RexxDeregisterFunction("OPENDIPS");
    RexxDeregisterFunction("OPENDISKDRIVE");
    RexxDeregisterFunction("OPENGAMEPADS");
    RexxDeregisterFunction("OPENGAMEINFO");
    RexxDeregisterFunction("OPENKEYBOARD");
    RexxDeregisterFunction("OPENMEMORY");
    RexxDeregisterFunction("OPENMONITOR");
    RexxDeregisterFunction("OPENMUSIC");
    RexxDeregisterFunction("OPENOPCODES");
    RexxDeregisterFunction("OPENPALETTE");
    RexxDeregisterFunction("OPENSPRITES");
    RexxDeregisterFunction("OPENTAPEDECK");
    RexxDeregisterFunction("PASTE");
    RexxDeregisterFunction("PAUSE");
    RexxDeregisterFunction("PEEK");
    RexxDeregisterFunction("QUIT");
    RexxDeregisterFunction("RELOAD");
    RexxDeregisterFunction("REVERT");
    RexxDeregisterFunction("SAVEACBM");
    RexxDeregisterFunction("SAVEAS");
    RexxDeregisterFunction("SAVEBMP");
    RexxDeregisterFunction("SAVEGIF");
    RexxDeregisterFunction("SAVEILBM");
    RexxDeregisterFunction("SAVEPCX");
    RexxDeregisterFunction("SAVEPNG");
    RexxDeregisterFunction("SAVETIFF");
    RexxDeregisterFunction("SERVER");
    RexxDeregisterFunction("SETMACHINE");
    RexxDeregisterFunction("SETPORT");
    RexxDeregisterFunction("SETSPEED");
    RexxDeregisterFunction("SHOW");
    RexxDeregisterFunction("TURBO");
    RexxDeregisterFunction("UNPAUSE");
    RexxDeregisterFunction("VIEWHIGHSCORES");
    RexxDeregisterFunction("WINDOWTOBACK");
    RexxDeregisterFunction("WINDOWTOFRONT");

    RexxDeregisterExit("WINARCADIA", "RXSIO");
}

EXPORT void macro_rexx(FLAG wantasl, FLAG startup)
{   TRANSIENT APIRET    rc1;
    TRANSIENT SWORD     rc2;
    TRANSIENT RXSTRING  rc3;
    TRANSIENT RXSYSEXIT rxexits[2];
    PERSIST   TEXT      rc3buffer[256 + 1];

    if (wantasl && asl
    (   LLL(MSG_HAIL_AREXX, "Run REXX Script"),
        "*.RX|*.REX|*.REXX",
        FALSE,
        paths[PATHS_SCRIPTS].path,
        paths[PATHS_SCRIPTS].filename, // this fortunately doesn't contain the path right now
        paths[PATHS_SCRIPTS].filename
    ) != EXIT_SUCCESS)
    {   return;
    }
#ifdef SETPATHS
    if (!startup)
    {   break_pathname(paths[PATHS_SCRIPTS].filename, paths[PATHS_SCRIPTS].path, NULL);
    }
#endif

    zprintf(TEXTPEN_REXX, "Running REXX script \"%s\"...\n", paths[PATHS_SCRIPTS].filename);

    rc3.strptr              = rc3buffer;
    rc3.strlength           = sizeof(rc3buffer);
    rxexits[0].sysexit_name = "RXSIO";
    rxexits[0].sysexit_code = RXSIO;
    rxexits[1].sysexit_name = NULL;
    rxexits[1].sysexit_code = RXENDLST;

    rc1 = RexxStart
    (   0,            // LONG       ArgCount
        NULL,         // PRXSTRING  ArgList
        paths[PATHS_SCRIPTS].filename, // PCSZ       ProgramName
        NULL,         // PRXSTRING  Instore
        "WINARCADIA", // PCSZ       EnvName
        RXSUBROUTINE, // LONG       CallType
        rxexits,      // PRXSYSEXIT Exits
        &rc2,         // PSHORT     ReturnCode
        &rc3          // PRXSTRING  Result
    );
    if (rc1 == RX_START_OK)
    {   zprintf(TEXTPEN_REXX, "REXX script returned %d", (int) rc2);
        if (rc3.strptr) // because it can be NULL
        {   zprintf(TEXTPEN_REXX, " and %s", rc3.strptr);
        }
        zprintf(TEXTPEN_REXX, ".\n\n");
    } else
    {   zprintf(TEXTPEN_REXX, "REXX script failed (error %d)!\n\n", rc1);
    }

    updatemenu(MENUITEM_REPEATREXX);
}

// MODULE CODE------------------------------------------------------------

APIRET APIENTRY rexx_activate(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { if (iconified) uniconify(FALSE);              return RXFUNC_OK; }
APIRET APIENTRY rexx_activatewindow(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { SetActiveWindow(MainWindowPtr);               return RXFUNC_OK; }
APIRET APIENTRY rexx_closecontrols( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_CONTROLS);          return RXFUNC_OK; }
APIRET APIENTRY rexx_closedips(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_DIPS);              return RXFUNC_OK; }
APIRET APIENTRY rexx_closediskdrive(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_FLOPPYDRIVE);       return RXFUNC_OK; }
APIRET APIENTRY rexx_closegameinfo( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_GAMEINFO);          return RXFUNC_OK; }
APIRET APIENTRY rexx_closegamepads( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_HOSTPADS);          return RXFUNC_OK; }
APIRET APIENTRY rexx_closekeyboard( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_HOSTKYBD);          return RXFUNC_OK; }
APIRET APIENTRY rexx_closememory(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_MEMORY);            return RXFUNC_OK; }
APIRET APIENTRY rexx_closemusic(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_MUSIC);             return RXFUNC_OK; }
APIRET APIENTRY rexx_closeopcodes(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_OPCODES);           return RXFUNC_OK; }
APIRET APIENTRY rexx_closepalette(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_PALETTE);           return RXFUNC_OK; }
APIRET APIENTRY rexx_closesprites(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_SPRITES);           return RXFUNC_OK; }
APIRET APIENTRY rexx_closetapedeck( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { close_subwindow(SUBWINDOW_TAPEDECK);          return RXFUNC_OK; }
APIRET APIENTRY rexx_copy(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { savescreenshot(KIND_BMP, FALSE, TRUE, FALSE); return RXFUNC_OK; }
APIRET APIENTRY rexx_copytext(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { edit_savetext(TRUE, FALSE, -1, FALSE);        return RXFUNC_OK; }
APIRET APIENTRY rexx_deactivate(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { if (!iconified) iconify();                    return RXFUNC_OK; }
APIRET APIENTRY rexx_opencontrols(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { view_controls();                              return RXFUNC_OK; }
APIRET APIENTRY rexx_opendips(      CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { edit_dips();                                  return RXFUNC_OK; }
APIRET APIENTRY rexx_opendiskdrive( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { open_floppydrive(TRUE);                       return RXFUNC_OK; }
APIRET APIENTRY rexx_opengamepads(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { help_hostpads();                              return RXFUNC_OK; }
APIRET APIENTRY rexx_openkeyboard(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { help_hostkybd();                              return RXFUNC_OK; }
APIRET APIENTRY rexx_openmemory(    CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { edit_memory();                                return RXFUNC_OK; }
APIRET APIENTRY rexx_openmusic(     CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { tools_music();                                return RXFUNC_OK; }
APIRET APIENTRY rexx_openopcodes(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { help_opcodes();                               return RXFUNC_OK; }
APIRET APIENTRY rexx_openpalette(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { edit_palette();                               return RXFUNC_OK; }
APIRET APIENTRY rexx_opensprites(   CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { open_spriteeditor();                          return RXFUNC_OK; }
APIRET APIENTRY rexx_opentapedeck(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { open_tapedeck();                              return RXFUNC_OK; }
APIRET APIENTRY rexx_paste(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { edit_pastetext();                             return RXFUNC_OK; }
APIRET APIENTRY rexx_pause(         CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { forcepause = TRUE; emu_pause(); forcepause = FALSE; return RXFUNC_OK; }
APIRET APIENTRY rexx_quit(          CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { cleanexit(EXIT_SUCCESS);                      return RXFUNC_OK; }
APIRET APIENTRY rexx_unpause(       CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { forcepause = TRUE; emu_unpause(); forcepause = FALSE; return RXFUNC_OK; }
APIRET APIENTRY rexx_viewhighscores(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { view_hiscores();                              return RXFUNC_OK; }
APIRET APIENTRY rexx_windowtoback(  CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { SetWindowPos(MainWindowPtr, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); return RXFUNC_OK; }
APIRET APIENTRY rexx_windowtofront( CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr) { SetWindowPos(MainWindowPtr, HWND_TOP,    0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); return RXFUNC_OK; }

APIRET APIENTRY rexx_clear(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (crippled)
    {   errno = 10;
        error = "CLEAR is unavailable during the frame\n";
    } else
    {   project_reset(FALSE);
    }

    // CLEAR doesn't return anything (unlike NEW)

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_client(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if
    (   !crippled
     && (   machine == ARCADIA
         || machine == INTERTON
         || machine == ELEKTOR
    )   )
    {   if (numargs >= 1)
        {   DISCARD strcpy(hostname, args[0].strptr);
            skiphostname = TRUE;
            docommand(MENUITEM_CLIENT);
            skiphostname = FALSE;
        } else
        {   docommand(MENUITEM_CLIENT);
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_closemonitor(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   close_subwindow(SUBWINDOW_MONITOR_CPU);
    close_subwindow(SUBWINDOW_MONITOR_XVI);
    close_subwindow(SUBWINDOW_MONITOR_PSGS);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_cmdshell(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   if (!stricmp(args[0].strptr, "OPEN"))
        {   showdebugger[wsm] = TRUE;
            docommand(MENUITEM_VIEWDEBUGGER);
        } elif (!stricmp(args[0].strptr, "CLOSE"))
        {   showdebugger[wsm] = FALSE;
            docommand(MENUITEM_VIEWDEBUGGER);
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_debugger(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int i;

    if (numargs == 0)
    {   return RXFUNC_OK;
    }

    for (i = 0; i < 7; i++)
    {   thearg[i][0] = EOS;
    }

    if (!stricmp(args[0].strptr, "QUIET"))
    {   if (numargs == 1)
        {   return RXFUNC_OK;
        }
        quiet = TRUE;
        if (numargs >= 8) strcpy(thearg[6], args[7].strptr);
        if (numargs >= 7) strcpy(thearg[5], args[6].strptr);
        if (numargs >= 6) strcpy(thearg[4], args[5].strptr);
        if (numargs >= 5) strcpy(thearg[3], args[4].strptr);
        if (numargs >= 4) strcpy(thearg[2], args[3].strptr);
        if (numargs >= 3) strcpy(thearg[1], args[2].strptr);
                          strcpy(thearg[0], args[1].strptr);
    } else
    {   if (numargs >= 7) strcpy(thearg[6], args[6].strptr);
        if (numargs >= 6) strcpy(thearg[5], args[5].strptr);
        if (numargs >= 5) strcpy(thearg[4], args[4].strptr);
        if (numargs >= 4) strcpy(thearg[3], args[3].strptr);
        if (numargs >= 3) strcpy(thearg[2], args[2].strptr);
        if (numargs >= 2) strcpy(thearg[1], args[1].strptr);
                          strcpy(thearg[0], args[0].strptr);
    }

    sprintf
    (   userinput,
        "%s %s %s %s %s %s %s\n",
        thearg[0],
        thearg[1],
        thearg[2],
        thearg[3],
        thearg[4],
        thearg[5],
        thearg[6]
    );
    rexx = TRUE;
    debug_command();
    rexx = quiet = FALSE;

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getattr(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   if   (!stricmp(args[0].strptr, "APPLICATION.PORT"   )) sprintf(retstr->strptr, "%d", (int) netport);
        elif (!stricmp(args[0].strptr, "APPLICATION.VERSION")) strcpy( retstr->strptr, DECIMALVERSION);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getcredits(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (whichgame >= 0 && whichgame < KNOWNGAMES)
    {   strcpy(retstr->strptr, known[whichgame].credits);
    } else
    {   strcpy(retstr->strptr, "?");
    }
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_gethostname(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   strcpy(retstr->strptr, hostname);
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getmachine(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   strcpy(retstr->strptr, machines[machine].cli);
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getmemmap(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   retstr->strptr[0] = 'A' + memmap;
    retstr->strptr[1] = EOS;
    retstr->strlength = 1;

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getname(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (whichgame >= 0 && whichgame < KNOWNGAMES)
    {   strcpy(retstr->strptr, known[whichgame].name);
    } else
    {   strcpy(retstr->strptr, "?");
    }
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getport(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   sprintf(retstr->strptr, "%d", (int) netport);
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getreference(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (whichgame >= 0 && whichgame < KNOWNGAMES)
    {   strcpy(retstr->strptr, known[whichgame].reference);
    } else
    {   strcpy(retstr->strptr, "?");
    }
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_getversion(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   if (!stricmp(args[0].strptr, "DECIMAL"))
        {   strcpy(retstr->strptr, DECIMALVERSION);
            retstr->strlength = (ULONG) strlen(retstr->strptr);
        } elif (!stricmp(args[0].strptr, "INTEGER"))
        {   strcpy(retstr->strptr, INTEGERVERSION);
            retstr->strlength = (ULONG) strlen(retstr->strptr);
    }   }
    else
    {   strcpy(retstr->strptr, DECIMALVERSION);
        retstr->strlength = (ULONG) strlen(retstr->strptr);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_help(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   // The maximum length of retstr->strptr is 255 characters (+ NUL terminator).
    // Therefore we zprintf() this text instead of returning it as the result string.

    zprintf(TEXTPEN_REXX,
"ACTIVATE|SHOW\n"    \
"ACTIVATEWINDOW\n"   \
"CLEAR\n"            \
"CLIENT\n"           \
"CLOSECONTROLS\n"    \
"CLOSEDIPS\n"        \
"CLOSEDISKDRIVE\n"   \
"CLOSEGAMEINFO\n"    \
"CLOSEGAMEPADS\n"    \
"CLOSEKEYBOARD\n"    \
"CLOSEMEMORY\n"      \
"CLOSEMUSIC\n"       \
"CLOSEMONITOR\n"     \
"CLOSEOPCODES\n"     \
"CLOSEPALETTE\n"     \
"CLOSESPRITES\n"     \
"CLOSETAPEDECK\n"    \
"CMDSHELL\n"         \
"COPY\n"             \
"COPYTEXT\n"         \
"DEACTIVATE|HIDE\n"  \
"DEBUGGER\n"         \
"GETATTR\n"          \
"GETCREDITS\n"       \
"GETHOSTNAME\n"      \
"GETMACHINE\n"       \
"GETMEMMAP\n"        \
"GETNAME\n"          \
"GETPORT\n"          \
"GETREFERENCE\n"     \
"GETVERSION\n"       \
"HELP\n"             \
"JUMPTOMONITOR\n"    \
"MENU\n"             \
"MOVEWINDOW\n"       \
"NEW\n"              \
"OPEN\n"             \
"OPENCONTROLS\n"     \
"OPENDIPS\n"         \
"OPENDISKDRIVE\n"    \
"OPENGAMEINFO\n"     \
"OPENGAMEPADS\n"     \
"OPENKEYBOARD\n"     \
"OPENMEMORY\n"       \
"OPENMONITOR\n"      \
"OPENMUSIC\n"        \
"OPENOPCODES\n"      \
"OPENPALETTE\n"      \
"OPENSPRITES\n"      \
"OPENTAPEDECK\n"     \
"PASTE\n"            \
"PAUSE\n"            \
"PEEK\n"             \
"QUIT\n"             \
"RELOAD|REVERT\n"    \
"SAVEACBM\n"         \
"SAVEAS\n"           \
"SAVEBMP\n"          \
"SAVEGIF\n"          \
"SAVEILBM\n"         \
"SAVEPCX\n"          \
"SAVEPNG\n"          \
"SAVETIFF\n"         \
"SERVER\n"           \
"SETMACHINE\n"       \
"SETPORT\n"          \
"SETSPEED\n"         \
"TURBO\n"            \
"UNPAUSE\n"          \
"VIEWHIGHSCORES\n"   \
"WINDOWTOBACK\n"     \
"WINDOWTOFRONT\n"    );

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_jumptomonitor(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if
    (   !crippled
     && (   machine == ELEKTOR
         || machine == PIPBUG
         || machine == BINBUG
         || machine == INSTRUCTOR
         || machine == CD2650
         || machine == PHUNSY
         || machine == SELBST
         || machine == MIKIT
    )   )
    {   docommand(MENUITEM_RESETTOMONITOR);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_menu(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int i;

    if (numargs >= 1)
    {   if (iconified)
        {   if (!stricmp(args[0].strptr, menuinfo1[MENUITEM_UNICONIFY].rexx))
            {   handle_menu(MENUITEM_UNICONIFY);
            }
            return RXFUNC_OK;
        }
        for (i = 0; i < MENUITEMS; i++)
        {   if (menuinfo1[i].rexx[0] != EOS && !stricmp(args[0].strptr, menuinfo1[i].rexx))
            {   handle_menu(i);
                return RXFUNC_OK;
        }   }
        for (i = 0; i < MENUOPTS; i++)
        {   if (menuinfo2[i].rexx[0] != EOS && !stricmp(args[0].strptr, menuinfo2[i].rexx))
            {   handle_menu2(i);
                return RXFUNC_OK;
    }   }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_movewindow(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int number1, number2;

    if (!iconified && numargs >= 2)
    {   // We could do bounds checking on these input values
        // and return an error if value(s) is/are inappropriate
        if (numargs >= 4)
        {   number1 = (SLONG) atoi(args[1].strptr);
            number2 = (SLONG) atoi(args[3].strptr);
        } else
        {   number1 = (SLONG) atoi(args[0].strptr);
            number2 = (SLONG) atoi(args[1].strptr);
        }
        if (number1 == -1) number1 = winleftx;
        if (number2 == -1) number2 = wintopy;
        SetWindowPos(MainWindowPtr, 0, number1, number2, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_new(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   // Our implementation of NEW doesn't support changing the portname
    if (!crippled)
    {   project_reset(FALSE);
    }

    strcpy(retstr->strptr, "WINARCADIA");
    retstr->strlength = (ULONG) strlen(retstr->strptr);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_open(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (!crippled)
    {   if (numargs >= 1)
        {   macro_stop();
            strcpy(paths[PATHS_GAMES].filename, args[0].strptr);
            DISCARD engine_load(FALSE);
        } else
        {   project_open();
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_opengameinfo(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (game && autotext[AUTOLINE_GAMENAME][0] != EOS)
    {   help_gameinfo();
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_openmonitor(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   view_monitor(SUBWINDOW_MONITOR_CPU);
    view_monitor(SUBWINDOW_MONITOR_XVI);
    view_monitor(SUBWINDOW_MONITOR_PSGS);

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_peek(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int address;

    if (numargs >= 1)
    {   address = atoi(args[0].strptr);
        if (address >= 0 && address <= 32767)
        {   sprintf(args[0].strptr, "%d", memory[address]);
            retstr->strlength = (ULONG) strlen(retstr->strptr);
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_revert(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (!crippled)
    {   macro_stop();
        DISCARD engine_load(FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_saveacbm(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_ACBM, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_ACBM, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_saveas(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (!crippled)
    {   if (numargs >= 1)
        {   macro_stop();
            strcpy(paths[PATHS_GAMES].filename, args[0].strptr);
            engine_save(KIND_COS, TRUE);
        } else
        {   project_save(KIND_COS);
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_savebmp(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_BMP, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_BMP, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_savegif(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_GIF, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_GIF, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_saveilbm(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_ILBM, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_ILBM, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_savepcx(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_PCX, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_PCX, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_savepng(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_PNG, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_PNG, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_savetiff(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   DISCARD strcpy(paths[PATHS_SCREENSHOTS].filename, args[0].strptr);
        savescreenshot(KIND_TIFF, FALSE, FALSE, FALSE);
    } else
    {   savescreenshot(KIND_TIFF, TRUE, FALSE, FALSE);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_server(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if
    (   !crippled
     && (   machine == ARCADIA
         || machine == INTERTON
         || machine == ELEKTOR
    )   )
    {   docommand(MENUITEM_SERVER);
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_setmachine(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int i;

    if (numargs >= 1)
    {   for (i = 0; i < MACHINES; i++)
        {   if (!stricmp(args[0].strptr, machines[i].cli))
            {   change_machine(i, machines[i].memmap, TRUE);
                break;
    }   }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_setport(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   int number1;

    if (numargs >= 1)
    {   number1 = atoi(args[0].strptr);
        if (number1 >= 0 && number1 <= 65535)
        {   netport = (UWORD) number1;
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_setspeed(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   if   (!strcmp(args[0].strptr,  "25")) speedup = 0;
        elif (!strcmp(args[0].strptr,  "50")) speedup = 1;
        elif (!strcmp(args[0].strptr,  "75")) speedup = 2;
        elif (!strcmp(args[0].strptr, "100")) speedup = 3;
        elif (!strcmp(args[0].strptr, "125")) speedup = 4;
        elif (!strcmp(args[0].strptr, "150")) speedup = 5;
        elif (!strcmp(args[0].strptr, "200")) speedup = 6;
        elif (!strcmp(args[0].strptr, "400")) speedup = 7;
        elif (!strcmp(args[0].strptr, "800")) speedup = 8;
        update_speed();
    }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_turbo(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (numargs >= 1)
    {   if (!stricmp(args[0].strptr, "ON"))
        {   turbo = TRUE;
            updatemenu(MENUITEM_TURBO);
            updatesmlgad(GADPOS_TURBO, turbo, TRUE);
        } elif (!stricmp(args[0].strptr, "OFF"))
        {   turbo = FALSE;
            updatemenu(MENUITEM_TURBO);
            updatesmlgad(GADPOS_TURBO, turbo, TRUE);
    }   }

    return RXFUNC_OK;
}

APIRET APIENTRY rexx_runmachine(CONST CHAR* name, ULONG numargs, RXSTRING args[], CONST UCHAR* queuename, RXSTRING* retstr)
{   if (!allowable(FALSE))
    {   return RXFUNC_OK;
    }
    
    rexx = TRUE;
    while (!pausing)
    {   switch (machine)
        {
        case  ARCADIA:                 while (!pausing)       arcadia_anypixel();
        acase INTERTON: case ELEKTOR:  while (!pausing)        newpvi_anypixel();
        acase PIPBUG:                  while (!pausing) pipbug_one_instruction();
        acase BINBUG:                  while (!pausing)        binbug_anypixel();
        acase INSTRUCTOR:              while (!pausing)   si50_one_instruction();
        acase TWIN:                    while (!pausing)   twin_one_instruction();
        acase CD2650:                  while (!pausing)        cd2650_anypixel();
        acase PHUNSY:                  while (!pausing)        phunsy_anypixel();
        acase SELBST:                  while (!pausing) selbst_one_instruction();
        acase MIKIT:                   while (!pausing)  mikit_one_instruction();
        acase MALZAK:   case ZACCARIA: while (!pausing)        oldpvi_anypixel();
    }   }
    pausing = FALSE;
    emu_pause();
    rexx = FALSE;

    return RXFUNC_OK;
}

LONG APIENTRY rexx_rxsio(LONG ExitNumber, LONG Subfunction, PEXIT ParmBlock)
{   RXSTRING* rxstring;

    if (ExitNumber != RXSIO)
    {   return RXEXIT_NOT_HANDLED;
    }

    rxstring = (RXSTRING*) ParmBlock;

    switch (Subfunction)
    {
    case RXSIOSAY:
        zprintf(TEXTPEN_REXX, "%s\n", rxstring->strptr);
    acase RXSIOTRD:
        rexxwhere = rxstring->strptr;
        rexx_input();
        rxstring->strlength = (ULONG) strlen(rxstring->strptr);
    adefault:
        return RXEXIT_NOT_HANDLED;
    }

    return RXEXIT_HANDLED;
}

ULONG APIENTRY rexx_any(PRXSTRING command, PUSHORT flags, PRXSTRING retstr)
{   RXSTRING args[32];
    ULONG    numargs = 0;
    char    *p,
            *start;
    char     buffer[1024];

    if (command->strlength >= sizeof(buffer))
    {   *flags = RXSUBCOM_ERROR;
        return 0;
    }

    memcpy(buffer, command->strptr, command->strlength);
    buffer[command->strlength] = 0;

    p = buffer;
    while (*p && numargs < 32)
    {   while (*p == ' ' || *p == '\t')
        {   p++;
        }
        if (!*p)
        {   break;
        }
        start = p;
        while (*p && *p != ' ' && *p != '\t')
        {   p++;
        }
        if (*p)
        {   *p = 0;
            p++;
        }
        args[numargs].strptr = start;
        args[numargs].strlength = (ULONG) strlen(start);
        numargs++;
    }

    if (numargs == 0)
    {   return RXFUNC_OK;
    }

    if (!stricmp(args[0].strptr, "ACTIVATE"      )) return rexx_activate(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "ACTIVATEWINDOW")) return rexx_activatewindow(args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLEAR"         )) return rexx_clear(         args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLIENT"        )) return rexx_client(        args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSECONTROLS" )) return rexx_closecontrols( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEDIPS"     )) return rexx_closedips(     args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEDISKDRIVE")) return rexx_closediskdrive(args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEGAMEINFO" )) return rexx_closegameinfo( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEGAMEPADS" )) return rexx_closegamepads( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEKEYBOARD" )) return rexx_closekeyboard( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEMEMORY"   )) return rexx_closememory(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEMONITOR"  )) return rexx_closemonitor(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEMUSIC"    )) return rexx_closemusic(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEOPCODES"  )) return rexx_closeopcodes(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSEPALETTE"  )) return rexx_closepalette(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSESPRITES"  )) return rexx_closesprites(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CLOSETAPEDECK" )) return rexx_closetapedeck( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "CMDSHELL"      )) return rexx_cmdshell(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "COPY"          )) return rexx_copy(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "COPYTEXT"      )) return rexx_copytext(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "DEACTIVATE"    )) return rexx_deactivate(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "DEBUGGER"      )) return rexx_debugger(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETATTR"       )) return rexx_getattr(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETCREDITS"    )) return rexx_getcredits(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETHOSTNAME"   )) return rexx_gethostname(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETMACHINE"    )) return rexx_getmachine(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETMEMMAP"     )) return rexx_getmemmap(     args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETNAME"       )) return rexx_getname(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETPORT"       )) return rexx_getport(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETREFERENCE"  )) return rexx_getreference(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "GETVERSION"    )) return rexx_getversion(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "HELP"          )) return rexx_help(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "HIDE"          )) return rexx_deactivate(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "JUMPTOMONITOR" )) return rexx_jumptomonitor( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "NEW"           )) return rexx_new(           args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "MENU"          )) return rexx_menu(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "MOVEWINDOW"    )) return rexx_movewindow(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPEN"          )) return rexx_open(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENCONTROLS"  )) return rexx_opencontrols(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENDIPS"      )) return rexx_opendips(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENDISKDRIVE" )) return rexx_opendiskdrive( args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENGAMEPADS"  )) return rexx_opengamepads(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENGAMEINFO"  )) return rexx_opengameinfo(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENKEYBOARD"  )) return rexx_openkeyboard(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENMEMORY"    )) return rexx_openmemory(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENMONITOR"   )) return rexx_openmonitor(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENMUSIC"     )) return rexx_openmusic(     args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENOPCODES"   )) return rexx_openopcodes(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENPALETTE"   )) return rexx_openpalette(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENSPRITES"   )) return rexx_opensprites(   args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "OPENTAPEDECK"  )) return rexx_opentapedeck(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "PASTE"         )) return rexx_paste(         args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "PAUSE"         )) return rexx_pause(         args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "PEEK"          )) return rexx_peek(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "QUIT"          )) return rexx_quit(          args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "RELOAD"        )) return rexx_revert(        args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "REVERT"        )) return rexx_revert(        args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "RUNMACHINE"    )) return rexx_runmachine(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEACBM"      )) return rexx_saveacbm(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEAS"        )) return rexx_saveas(        args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEBMP"       )) return rexx_savebmp(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEGIF"       )) return rexx_savegif(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEILBM"      )) return rexx_saveilbm(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEPCX"       )) return rexx_savepcx(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVEPNG"       )) return rexx_savepng(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SAVETIFF"      )) return rexx_savetiff(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SERVER"        )) return rexx_server(        args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SETMACHINE"    )) return rexx_setmachine(    args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SETPORT"       )) return rexx_setport(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SETSPEED"      )) return rexx_setspeed(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "SHOW"          )) return rexx_activate(      args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "TURBO"         )) return rexx_turbo(         args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "UNPAUSE"       )) return rexx_unpause(       args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "VIEWHIGHSCORES")) return rexx_viewhighscores(args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "WINDOWTOBACK"  )) return rexx_windowtoback(  args[0].strptr, numargs - 1, &args[1], NULL, retstr);
    if (!stricmp(args[0].strptr, "WINDOWTOFRONT" )) return rexx_windowtofront( args[0].strptr, numargs - 1, &args[1], NULL, retstr);

    return RXFUNC_OK;
}
