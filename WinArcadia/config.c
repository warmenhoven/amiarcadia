// INCLUDES---------------------------------------------------------------

#include <stdio.h>
#include <string.h>

#ifdef WIN32
    #include "ibm.h"
#endif
#ifdef AMIGA
    #include "amiga.h"
#endif
#include "aa.h"

// DEFINES----------------------------------------------------------------

// INI files
#define NEWER  0
#define OLDER  1
#define OLDEST 2

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT     FLAG  loadedconfig          = FALSE;
EXPORT     TEXT  fn_config[MAX_PATH + 1];
EXPORT     UBYTE button[2][8]          = { { 1,2,3,4,5,6,7,8 }, { 1,2,3,4,5,6,7,8 } },
                 tapeskewage           = 0x80;
EXPORT     UWORD netport               = 6666;
// variables which correspond to ReAction gadgets must be ULONGs
EXPORT     ULONG arcadia_bigctrls      = TRUE,
                 arcadia_viewcontrolsas = 1, // means MPT-03
                 autofire[2]           = { FALSE, FALSE },
                 autoframeskip         = FALSE,
                 binbug_interface      = EA77CC4,
                 collisions            = TRUE,
#ifdef RELEASING
                 confirmable           = TRUE,
#else
                 confirmable           = FALSE,
#endif
                 declinate             = TRUE,
                 eachpage              = FALSE,
                 elektor_bigctrls      = TRUE,
                 interton_bigctrls     = TRUE,
                 inverttape            = FALSE,
                 mikit_bigctrls        = FALSE,
                 narrowprinter         = 1,
                 papertapeprotect[2]   = { FALSE, FALSE },
                 pong_machine          = PONGMACHINE_8550,
                 pong8550_viewcontrolsas = 1, // means Sheen
                 pong8600_viewcontrolsas = 1, // means Telejogo
                 showpalladiumkeys1    = FALSE,
                 showpalladiumkeys2    = FALSE,
                 si50_bigctrls         = FALSE,
                 tapewriteprotect      = FALSE,
                 verbosedisk           = FALSE,
                 verbosetape           = FALSE,
                 viewdiskas            = 0, // means hex
                 viewpadsas            = 2, // means overlays
                 viewmemas             = 0, // means hex
                 viewmemas2            = 0; // means contents
EXPORT     int   aifffile              = FALSE,
                 ambient               = TRUE,
                 apnganims             = FALSE,
                 autocoin              = TRUE,
                 autopause             = FALSE,
                 bezel                 = FALSE,
                 binbug_biosver        = BINBUG_61,
                 binbug_dos            = DOS_VHSDOS,
                 bitrate               = 8,
                 confine               = FALSE,
                 debugdrive            = 0,
                 dejitter              = FALSE,
#ifdef WIN32
                 demultiplex           = 1, // transparent
#endif
#ifdef AMIGA
                 demultiplex           = 2, // opaque
#endif
                 drawcorners           = FALSE,
                 drawunlit             = TRUE,
                 echoconsole           = FALSE,
                 elektor_biosver       = ELEKTOR_PHILIPS,
                 esvxfile              = FALSE,
                 filter                = FILTER_NONE,
                 frameskip             = FRAMESKIP_MIN,
                 fujinet               = FALSE,
                 fullscreen            = FALSE,
                 generate              = FALSE,
                 gifanims              = FALSE,
                 guestrmb              = FALSE,
                 iffanims              = FALSE,
                 inverse               = FALSE,
                 limitrefreshes        = TRUE,
                 logfile               = LOGFILE_IGNORE,
                 log_illegal           = FALSE,
                 loginefficient        = FALSE,
                 log_interrupts        = FALSE,
                 logreadwrites         = FALSE,
                 log_sprites           = FALSE,
                 logsubroutines        = FALSE,
                 loop                  = TRUE,
                 midifile              = FALSE,
                 mnganims              = FALSE,
                 nexttod               = 0,
                 pausebreak            = TRUE,
                 pauselog              = FALSE,
                 pipbug_baudrate       = PIPBUG_BAUDRATE_110,
                 post                  = TRUE,
                 psgfile               = FALSE,
                 randomizememory       = FALSE,
                 recentgame[8],
                 recents               = 0,
                 regionstart           = 0x1800,
                 requirebutton[2]      = { FALSE, FALSE },
                 rotate                = TRUE,
                 samplerate            = 11025,
                 scanlines             = FALSE,
                 sensegame             = TRUE,
                 showbuiltin           = TRUE,
                 showdebugger[2]       = { TRUE, FALSE },
                 showleds              = TRUE,
                 showmenubars[2]       = { TRUE, FALSE },
                 showpointers[2]       = { TRUE, FALSE },
                 showpositions         = FALSE,
                 showtitlebars[2]      = { TRUE, FALSE },
                 showtoolbars[2]       = { TRUE, FALSE },
                 smusfile              = FALSE,
                 sortby                = SORTBYNAME,
                 startupupdates        = FALSE,
                 timeunit              = TIMEUNIT_CLOCKS,
                 trainer_invincibility = FALSE,
                 trainer_lives         = FALSE,
                 trainer_time          = FALSE,
                 undither              = FALSE,
                 useff[2]              = { TRUE, TRUE },
                 useguideray           = TRUE,
                 usemargins            = FALSE,
                 usespeech             = FALSE,
                 usestubs              = TRUE,
                 verbosity             = 2,
                 watchreads            = TRUE,
                 watchwrites           = WATCH_ALL,
                 warn                  = TRUE,
                 wavfile               = FALSE,
                 ymfile                = FALSE;
#ifdef WIN32
    EXPORT TEXT  fn_bkgrnd[MAX_PATH + 1] = "";
    EXPORT ULONG viewkybdas2           = 0; // means desktop
    EXPORT int   candy[CANDIES]        = { TRUE, TRUE, TRUE, FALSE, TRUE },
                 colourlog             = TRUE,
                 consolebg             = 1, // white
                 enhancestars          = FALSE,
                 stretching            = STRETCHING_TOFIT;
#endif
#ifdef AMIGA
    EXPORT ULONG viewkybdas2           = A600, // fits better on low-res screens than A4000 does
                 viewpadsas2           = 0; // means CD32
    EXPORT int   icons                 = FALSE;
#endif
#ifdef RELEASING
    EXPORT int   showtod               = TRUE;
#else
    EXPORT int   showtod               = FALSE;
#endif

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT     UBYTE                    aw_dips1, aw_dips2,
                                    ga_dips,
                                    lb_dips,
                                    lz_dips2, lz_dips3,
                                    si50_toggles;
IMPORT     TEXT                     path_disks[MAX_PATH + 1],
                                    path_games[MAX_PATH + 1],
                                    path_projects[MAX_PATH + 1],
                                    path_screenshots[MAX_PATH + 1],
                                    path_scripts[MAX_PATH + 1],
                                    path_tapes[MAX_PATH + 1],
                                    recent[8][MAX_PATH + 1];
IMPORT     UWORD                    console[4];
IMPORT     ULONG                    analog,
                                    keymap,
                                    paused,
                                    region,
                                    sound,
                                    swapped,
                                    turbo;
IMPORT     int                      angles,
                                    autosave,
                                    base,
                                    batvalue,
                                    binbug_baudrate,
                                    binbug_dosver,
                                    binbug_userdrives,
                                    blink,
                                    cd2650_biosver,
                                    cd2650_dosver,
                                    cd2650_userdrives,
                                    cd2650_vdu,
                                    colourset,
                                    coomer,
                                    darkenbg,
                                    emuid,
                                    erasedel,
                                    exactspeed,
                                    fastbinbug,
                                    fastcd2650,
                                    fastpipbug,
                                    fastselbst,
                                    flagline,
                                    hostcontroller[2],
                                    hostvolume,
                                    lockhoriz,
                                    logbios,
                                    lowercase,
                                    machine,
                                    memmap,
                                    offset,
                                    phunsy_biosver,
                                    pipbug_biosver,
                                    pipbug_periph,
                                    pipbug_vdu,
                                    playerid,
                                    players,
                                    pongspeed,
                                    pong_variant,
                                    prtunit,
                                    queuekeystrokes,
                                    recentmemmap[8],
                                    retune,
                                    robotspeed[2],
                                    selbst_biosver,
                                    sensitivity[2],
                                    serializemode,
                                    serving,
                                    showsidebars[2],
                                    showstatusbars[2],
                                    sidebarwidth,
                                    si50_io,
                                    si50_id,
                                    si50_is,
                                    size,
                                    speedup,
                                    springloaded,
                                    stretch43,
                                    style,
                                    supercpu,
                                    twin_biosver,
                                    twin_dosver,
                                    viewkybdas,
                                    viewspeedas,
                                    wide,
                                    winleftx,
                                    wintopy;
IMPORT     UBYTE*                   IOBuffer;
IMPORT     struct DriveStruct       drive[DRIVES_MAX];
IMPORT     struct KeyTableStruct    keytable[NUMKEYS];
IMPORT     struct MemMapInfoStruct  memmapinfo[MEMMAPS];
IMPORT     struct PrinterStruct     printer[2];
#ifdef WIN32
    IMPORT TEXT                     fujinethost[255 + 1];
    IMPORT ULONG                    speech_rate;
    IMPORT int                      cheevos,
                                    fujinetport,
                                    language,
                                    priority,
                                    reassociate,
                                    viewpadsas2[2];
    IMPORT WCHAR                    voicename[80 + 1];
    IMPORT struct AssociationStruct assoc[ASSOCIATIONS];
#endif
#ifdef AMIGA
    IMPORT TEXT                     speech_race,
                                    speech_sex;
    IMPORT ULONG                    clipunit,
                                    speech_articulation,
                                    speech_centralizenum,
                                    speech_centralizeto,
                                    speech_enthusiasm,
                                    speech_frication,
                                    speech_perturbation,
                                    speech_pitch,
                                    speech_voicing,
                                    speech_wpm;
    IMPORT int                      led,
                                    soundoutput,
                                    windowed_size,
                                    windowed_wide,
                                    wsm;
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE     int  configmachine;
#ifdef WIN32
    MODULE TEXT asciivoice[80 + 1] = "";
#endif

// MODULE FUNCTIONS-------------------------------------------------------

MODULE void aserialize_bool(STRPTR label, int* value);
MODULE void aserialize_int(STRPTR label, int* value, int lowest, int highest);
MODULE void aserialize_uword(STRPTR label, UWORD* value, int lowest, int highest);
MODULE void aserialize_ubyte(STRPTR label, UBYTE* value);
MODULE void aserialize_colours(STRPTR label, UBYTE* red, UBYTE* green, UBYTE* blue);
MODULE void aserialize_str(STRPTR label, STRPTR contents);
MODULE void serializeconfig(void);

// EXPORTED CODE----------------------------------------------------------

EXPORT void loadconfig(void)
{   ULONG thesize;
    FILE* TheLocalHandle /* = NULL */ ; // LocalHandle is a variable of winbase.h

    thesize = getsize((STRPTR) fn_config);
    if (thesize)
    {
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "Attempting to read config file \"%s\" of size %d...\n", fn_config, thesize);
#endif
        alloc_iobuffer(thesize); // should check return code
        // assert(IOBuffer);
        if ((TheLocalHandle = fopen((const char*) fn_config, "rb")))
        {   if (fread(IOBuffer, thesize, 1, TheLocalHandle) == 1)
            {   serializemode = SERIALIZE_READ;
                serializeconfig();
#ifdef AMIGA
                amiga_loadedconfig();
#endif
                loadedconfig = TRUE;
                // zprintf(TEXTPEN_VERBOSE, "Read config!\n");
            }
            DISCARD fclose(TheLocalHandle);
            // TheLocalHandle = NULL;
        }
        free_iobuffer();
    }
#ifdef VERBOSE
    else
    {   zprintf(TEXTPEN_VERBOSE, "Config file \"%s\" doesn't exist or is zero-sized.\n", fn_config);
    }
#endif

#ifndef _WIN64
    fujinet = FALSE;
#endif
}

EXPORT void saveconfig(void)
{   FILE* TheLocalHandle /* = NULL */ ;

#ifdef AMIGA
    configmachine = CONFIGMACHINE_AMIGA;
#endif
#ifdef WIN32
    configmachine = CONFIGMACHINE_IBM;
#endif
    serializemode = SERIALIZE_WRITE;
    alloc_iobuffer(16 * KILOBYTE); // should check return code
    // assert(IOBuffer);
    serializeconfig();
    cd_progdir(); // because FujiNet fucks up our current directory
    if ((TheLocalHandle = fopen((const char*) fn_config, "wb")))
    {   DISCARD fwrite(IOBuffer, offset, 1, TheLocalHandle);
        DISCARD fclose(TheLocalHandle);
        // TheLocalHandle = NULL;
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "Wrote config file \"%s\".\n", fn_config);
#endif
    }
    free_iobuffer();
}

MODULE void serializeconfig(void)
{   TEXT  tempstring[80 + 1];
    UBYTE red,
          green,
          blue;
    int   configversion = NEWER,
          i, j;

    offset = 0;

    if (serializemode == SERIALIZE_WRITE)
    {   strcpy((char*) tempstring, NEWERCONFIGVERSION);
    }
    aserialize_str( "version"             , (STRPTR) tempstring);
    if (serializemode == SERIALIZE_READ)
    {   if     (!strcmp((char*) tempstring, NEWERCONFIGVERSION))
        {
#ifdef WIN32
            configversion = NEWER;
#else
            ;
#endif
        } elif (!strcmp((char*) tempstring, OLDERCONFIGVERSION))
        {
#ifdef WIN32
            configversion = OLDER;
#else
            ;
#endif
        } elif (!strcmp((char*) tempstring, OLDESTCONFIGVERSION))
        {
#ifdef WIN32
            configversion = OLDEST;
#else
            ;
#endif
        } else
        {   zprintf(TEXTPEN_ERROR, "Wrong INI file version (obsolete/future)!\n");
            return;
    }   }
    aserialize_int( "host"                , &configmachine, 0, 1); // amiga, ibm
    if (serializemode == SERIALIZE_READ &&
#ifdef WIN32
    configmachine != CONFIGMACHINE_IBM
#endif
#ifdef AMIGA
    configmachine != CONFIGMACHINE_AMIGA
#endif
    )
    {   zprintf(TEXTPEN_ERROR, "Foreign host INI file format!\n");
        return;
    }

    aserialize_bool("2650b"               , &supercpu          );
    aserialize_bool("analog"              , (int*) &analog     );
#ifdef WIN32
    if (configversion != OLDEST)
    {   for (i = 0; i <= 24; i++) // 0..24
        {   sprintf(tempstring, "associate_%d", i);
            aserialize_bool(tempstring    , &assoc[i].flag     );
    }   }
    else
    {   for (i = 0; i <= 17; i++) // 0..17
        {   sprintf(tempstring, "associate_%d", i);
            aserialize_bool(tempstring    , &assoc[i].flag     );
        }
        for (i = 18; i <= 23; i++) // 18..23 -> 19..24
        {   sprintf(tempstring, "associate_%d", i);
            aserialize_bool(tempstring    , &assoc[i + 1].flag );
    }   }
#endif
    aserialize_bool("artefacts"           , &undither          );
    aserialize_bool("autocoin"            , &autocoin          );
    aserialize_bool("autofire_left"       , (int*) &autofire[0]);
    aserialize_bool("autofire_right"      , (int*) &autofire[1]);
    aserialize_bool("autoframeskip"       , (int*) &autoframeskip);
    aserialize_bool("autopause"           , &autopause         );
    aserialize_bool("autosave"            , &autosave          );
#ifdef WIN32
    aserialize_bool("bezel"               , (int*) &bezel      );
#endif
    aserialize_bool("bigcontrols_arcadia" , (int*) &arcadia_bigctrls);
    aserialize_bool("bigcontrols_interton", (int*) &interton_bigctrls);
    aserialize_bool("bigcontrols_elektor" , (int*) &elektor_bigctrls);
    aserialize_bool("bigcontrols_mikit"   , (int*) &mikit_bigctrls);
    aserialize_bool("bigcontrols_si50"    , (int*) &si50_bigctrls);
    aserialize_bool("blankingareas"       , &usemargins        );
    aserialize_bool("blink"               , &blink             );
#ifdef WIN32
    aserialize_bool("candy_tapedeck_phunsy",&candy[1 - 1]      );
    aserialize_bool("candy_hostkybd"      , &candy[2 - 1]      );
    aserialize_bool("candy_printer"       , &candy[3 - 1]      );
    aserialize_bool("candy_hostpads"      , &candy[5 - 1]      );
#endif
    aserialize_bool("collisions"          , (int*) &collisions );
#ifdef WIN32
    aserialize_bool("colourlog"           , &colourlog         );
#endif
    aserialize_bool("confinepointer"      , &confine           );
    aserialize_bool("confirmquit"         , (int*) &confirmable);
#ifdef AMIGA
    aserialize_bool("createicons"         , &icons             );
#endif
    aserialize_bool("darkenbg"            , &darkenbg          );
    aserialize_bool("declinate"           , (int*) &declinate  );
    aserialize_bool("dejitter"            , &dejitter          );
    aserialize_bool("drawcorners"         , &drawcorners       );
    aserialize_bool("drawunlit"           , &drawunlit         );
    aserialize_bool("eachpage"            , (int*) &eachpage   );
    aserialize_bool("echoconsole"         , &echoconsole       );
#ifdef WIN32
    aserialize_bool("enhanceskies"        , &enhancestars      );
#endif
    aserialize_bool("erasedeleted"        , &erasedel          );
    aserialize_bool("exactspeed"          , &exactspeed        );
    aserialize_bool("identifyemulator"    , &emuid             );
    aserialize_bool("fastbinbug"          , &fastbinbug        );
    aserialize_bool("fastcd2650"          , &fastcd2650        );
    aserialize_bool("fastpipbug"          , &fastpipbug        );
    aserialize_bool("fastselbstbaucomputer",&fastselbst        );
    aserialize_bool("flagline"            , (int*) &flagline   );
#ifdef WIN32
    if (configversion != OLDEST)
    {   aserialize_bool("fujinet"         , &fujinet           );
    }
#endif
    aserialize_bool("invertflashed"       , &coomer            );
    aserialize_bool("forcefeedback_left"  , &useff[0]          );
    aserialize_bool("forcefeedback_right" , &useff[1]          );
    aserialize_bool("fullscreen"          , &fullscreen       );
#ifdef WIN32
    aserialize_bool("fullscreen_debugger" , &showdebugger[  1]);
    aserialize_bool("fullscreen_menubar"  , &showmenubars[  1]);
    aserialize_bool("fullscreen_pointer"  , &showpointers[  1]);
    aserialize_bool("fullscreen_sidebar"  , &showsidebars[  1]);
    aserialize_bool("fullscreen_statusbar", &showstatusbars[1]);
    aserialize_bool("fullscreen_titlebar" , &showtitlebars[ 1]);
    aserialize_bool("fullscreen_toolbar"  , &showtoolbars[  1]);
#endif
    aserialize_bool("generate"            , &generate          );
    aserialize_bool("generateanim"        , &iffanims          );
    aserialize_bool("generategif"         , &gifanims          );
    aserialize_bool("generatemng"         , &mnganims          );
    aserialize_bool("generatepng"         , &apnganims         );
    aserialize_bool("generatepsg"         , &psgfile           );
    aserialize_bool("generate8svx"        , &esvxfile          );
    aserialize_bool("generateaiff"        , &aifffile          );
    aserialize_bool("generatemidi"        , &midifile          );
    aserialize_bool("generatesmus"        , &smusfile          );
    aserialize_bool("generatewav"         , &wavfile           );
    aserialize_bool("generateym"          , &ymfile            );
    aserialize_bool("guestrmb"            , &guestrmb          );
    aserialize_bool("guidepixel"          , &useguideray       );
    aserialize_bool("inversevideo"        , &inverse           );
    aserialize_bool("inverttape"          , (int*) &inverttape );
#ifdef AMIGA
    aserialize_bool("ledfilter"           , &led               );
#endif
    aserialize_bool("limitrefreshes"      , &limitrefreshes    );
    aserialize_bool("logbios"             , &logbios           );
    aserialize_bool("loginefficient"      , &loginefficient    );
    aserialize_bool("logillegal"          , &log_illegal       );
    aserialize_bool("loginterrupts"       , &log_interrupts    );
    aserialize_bool("logreadwrites"       , &logreadwrites     );
    aserialize_bool("logsprites"          , &log_sprites       );
    aserialize_bool("logsubroutines"      , &logsubroutines    );
    aserialize_bool("loop"                , &loop              );
    aserialize_bool("lowercase"           , &lowercase         );
    aserialize_bool("paused"              , (int*) &paused     );
    aserialize_bool("pausebreak"          , &pausebreak        );
    aserialize_bool("pauselog"            , &pauselog          );
    aserialize_bool("palladium_gameinfo"  , (int*) &showpalladiumkeys1);
    aserialize_bool("palladium_redefinekeys", (int*) &showpalladiumkeys2);
    if (configversion != NEWER)
    {   aserialize_bool("pipbug_blink"    , &blink             );
    }
    aserialize_bool("pong_lockhorizontal" , &lockhoriz         );
    aserialize_bool("pong_playerid"       , &playerid          );
    aserialize_bool("post"                , &post              );
    aserialize_bool("queuekeystrokes"     , &queuekeystrokes   );
    aserialize_bool("randomizememory"     , &randomizememory   );
#ifdef WIN32
    aserialize_bool("reassociate"         , &reassociate       );
#endif
    aserialize_bool("requirebutton_left"  , &requirebutton[0]  );
    aserialize_bool("requirebutton_right" , &requirebutton[1]  );
#ifdef WIN32
    aserialize_bool("retroachievements"   , &cheevos           );
#endif
    aserialize_bool("retune"              , &retune            );
    aserialize_bool("rotatescreen"        , &rotate            );
    aserialize_bool("scanlines"           , &scanlines         );
    aserialize_bool("showpositions"       , &showpositions     );
    aserialize_bool("showtips"            , &showtod           );
    aserialize_bool("sensegame"           , &sensegame         );
    aserialize_bool("showleds"            , &showleds          );
    aserialize_bool("sound"               , (int*) &sound      );
    aserialize_bool("speech"              , &usespeech         );
    aserialize_bool("springloaded"        , &springloaded      );
    aserialize_bool("startupupdates"      , &startupupdates    );
#ifdef WIN32
    aserialize_bool("stretchntsc"         , &stretch43         );
#endif
    aserialize_bool("stubprograms"        , &usestubs          );
    aserialize_bool("swapped"             , (int*) &swapped    );
    aserialize_bool("teletypesounds"      , &ambient           );
    aserialize_bool("trainer_lives"       , &trainer_lives     );
    aserialize_bool("trainer_time"        , &trainer_time      );
    aserialize_bool("trainer_invincibility",&trainer_invincibility);
    aserialize_bool("turbo"               , (int*) &turbo      );
    aserialize_bool("verbosedisk"         , (int*) &verbosedisk);
    aserialize_bool("verbosetape"         , (int*) &verbosetape);
    aserialize_bool("viewbuiltin"         , &showbuiltin       );
    aserialize_bool("warn"                , (int*) &warn       );
    aserialize_bool("watchreads"          , &watchreads        );
    aserialize_int( "watchwrites"         , &watchwrites, 0, 2 );
    aserialize_bool("windowed_debugger"   , &showdebugger[  0] );
#ifdef WIN32
    aserialize_bool("windowed_menubar"    , &showmenubars[  0] );
#endif
    aserialize_bool("windowed_pointer"    , &showpointers[  0] );
    aserialize_bool("windowed_titlebar"   , &showtitlebars[ 0] );
    aserialize_bool("windowed_toolbar"    , &showtoolbars[  0] );
    aserialize_bool("windowed_sidebar"    , &showsidebars[  0] );
    aserialize_bool("windowed_statusbar"  , &showstatusbars[0] );
    aserialize_bool("writeprotect_floppy0"   , (int*) &drive[0].writeprotect);
    aserialize_bool("writeprotect_floppy1"   , (int*) &drive[1].writeprotect);
    aserialize_bool("writeprotect_floppy2"   , (int*) &drive[2].writeprotect);
    aserialize_bool("writeprotect_floppy3"   , (int*) &drive[3].writeprotect);
    aserialize_bool("writeprotect_papertape0", (int*) &papertapeprotect[0]);
    aserialize_bool("writeprotect_papertape1", (int*) &papertapeprotect[1]);
    aserialize_bool("writeprotect_tape"      , (int*) &tapewriteprotect);

    for (i = 0; i < 24; i++)
    {   for (j = 0; j < COLOURSETS; j++)
        {   sprintf((char*) tempstring, "colour_%02d_%d", i, j);
            if (serializemode == SERIALIZE_WRITE)
            {   red   = getred(  j, i);
                green = getgreen(j, i);
                blue  = getblue( j, i);
            }
#ifdef __GNUC__
            else
            {   red = green = blue = 0; // otherwise GCC emits a spurious warning about these being uninitialized
            }
#endif
            aserialize_colours((STRPTR) tempstring, &red, &green, &blue);
            if (serializemode == SERIALIZE_READ)
            {   setred(  j, i, red);
                setgreen(j, i, green);
                setblue( j, i, blue);
    }   }   }

#ifdef WIN32
    if (configversion == NEWER)
    {   aserialize_str("fujinethost" , (STRPTR) fujinethost);
    }
#endif
    aserialize_str("path_disks"      , (STRPTR) path_disks);
    aserialize_str("path_games"      , (STRPTR) path_games);
    aserialize_str("path_projects"   , (STRPTR) path_projects);
    aserialize_str("path_screenshots", (STRPTR) path_screenshots);
    aserialize_str("path_scripts"    , (STRPTR) path_scripts);
    aserialize_str("path_tapes"      , (STRPTR) path_tapes);
#ifdef WIN32
    aserialize_str("file_bkgrnd"     , (STRPTR) fn_bkgrnd);
#endif

    for (i = 0; i < 8; i++)
    {   sprintf((char*) tempstring, "recent_%d", i);
        aserialize_str((STRPTR) tempstring, (STRPTR) &recent[i][3]);
    }
    if (serializemode == SERIALIZE_READ)
    {   if   (recent[7][3]) recents = 8;
        elif (recent[6][3]) recents = 7;
        elif (recent[5][3]) recents = 6;
        elif (recent[4][3]) recents = 5;
        elif (recent[3][3]) recents = 4;
        elif (recent[2][3]) recents = 3;
        elif (recent[1][3]) recents = 2;
        elif (recent[0][3]) recents = 1;
        else                recents = 0;
    }

    aserialize_int(  "base"               , &base                   ,             0, 3); // binary, octal, decimal, hex
    aserialize_int(  "binbug_baudrate"    , &binbug_baudrate        ,             0, 3); // 150, 300, 1200, 2400
    aserialize_int(  "binbug_biosversion" , &binbug_biosver         ,             0, 5); // binbug 3.5, binbug 3.6, binbug 6.1, gbug, mikebug, mybug
    aserialize_int(  "binbug_dosversion"  , &binbug_dosver          ,             0, 2); // microdos, vhs dos, none
    aserialize_int(  "binbug_interface"   , (int*) &binbug_interface,             0, 1); // EA77CC4, ACOS
    aserialize_int(  "binbug_userdrives"  , (int*) &binbug_userdrives,            1, 2);
#ifdef WIN32
    aserialize_int(  "bitrate"            , &bitrate                ,             8, 16); // 8, 16
#endif
    aserialize_int(  "cd2650_biosversion" , &cd2650_biosver         ,             0, 3); // IPL 1.0, IPL 1.1, POPMON, Supervisor
    aserialize_int(  "cd2650_dosversion"  , &cd2650_dosver          ,             0, 2); // Central Data DOS, P1 DOS, None
    aserialize_int(  "cd2650_userdrives"  , (int*) &cd2650_userdrives,            1, 4);
    aserialize_int(  "cd2650_vdu"         , &cd2650_vdu             ,             0, 2); // ASCII, chessmen, lowercase
#ifdef AMIGA
    aserialize_int(  "clipunit"           , (int*) &clipunit        ,             0, 255);
#endif
    aserialize_int(  "colourset"          , &colourset              ,             0, 5); // amber, green, greyscale, pure colours, PVI colours, UVI colours
#ifdef WIN32
    aserialize_int(  "consolebg"          , &consolebg              ,             0, 1); // black, white
#endif
    aserialize_int(  "controller_left"    , &hostcontroller[0]      ,             0, 8); // host-specific
    aserialize_int(  "controller_right"   , &hostcontroller[1]      ,             0, 8); // host-specific
    aserialize_int(  "debugger_drive"     , &debugdrive             ,             0, 3);
    aserialize_int(  "demultiplex"        , &demultiplex            ,             0, 2); // off, transparent, opaque
#ifdef AMIGA
    if (demultiplex == 1)
    {   demultiplex = 2;
    }
#endif
    aserialize_ubyte("dips_astrowars"     , &aw_dips1);
    aserialize_ubyte("dips_astrowars_2"   , &aw_dips2);
    aserialize_ubyte("dips_galaxia"       , &ga_dips);
    aserialize_ubyte("dips_laserbattle"   , &lb_dips);
    aserialize_ubyte("dips_lazarian_2"    , &lz_dips2);
    aserialize_ubyte("dips_lazarian_3"    , &lz_dips3);
    aserialize_int(  "elektor_biosversion", &elektor_biosver        ,             0, 1); // Philips, Hobby Module
    aserialize_int(  "filter"             , &filter                 ,             0, 3); // 3D, HQx, Scale2x, none
#ifdef AMIGA
    if (filter == FILTER_3D || filter == FILTER_HQX)
    {   filter = FILTER_NONE;
    }
#endif
    aserialize_int(  "frameskipping"      , &frameskip              , FRAMESKIP_MIN, FRAMESKIP_INFINITE);
#ifdef WIN32
    if (configversion == NEWER)
    {   aserialize_int("fujinetport"      , &fujinetport            ,             1, 65535);
    }
    aserialize_int("language"             , &language               ,             0, LANGUAGES - 1);
#endif
    aserialize_int("logtofile"            , &logfile                ,             0, 2); // append, ignore, replace
#ifdef WIN32
    aserialize_int("keyboardtype"         , (int*) &viewkybdas2     ,             0, 1); // desktop, netbook. Host-specific
#endif
#ifdef AMIGA
    aserialize_int("keyboardtype"         , (int*) &viewkybdas2     ,             0, 2); // a600, a1000, other amiga. Host-specific
#endif
    aserialize_int("keymap"               , (int*) &keymap          ,             0, 2); // host, ea, tt
    aserialize_int("memorymap"            , &memmap                 ,             0, MEMMAPS - 1);
    if (serializemode == SERIALIZE_READ)
    {   machine = memmapinfo[memmap].machine;
    }
    aserialize_uword("netport"            , &netport                ,             1, 65535);
    aserialize_int("nexttip"              , &nexttod                ,             0, TIPSOFDAYS - 1);
    aserialize_int("notation"             , &style                  ,             0, 4); // non-extended, extended, old calm, new calm, ieee
    aserialize_int("phunsy_biosversion"   , &phunsy_biosver         ,             0, 1); // mini-monitor, phunsy
    aserialize_int("pipbug_baudrate"      , &pipbug_baudrate        ,             0, 2); // 110, 300, 4800
    aserialize_int("pipbug_biosversion"   , &pipbug_biosver         ,             0, 3); // Artemis, HYBUG, PIPBUG 1, PIPBUG 2
    aserialize_int("pipbug_peripheral"    , &pipbug_periph          ,             0, 4); // EA printer, Linearization, Tasman Turtle, VM, WFC
    aserialize_int("pipbug_vdu"           , &pipbug_vdu             ,             0, 5); // elekterminal, narrow lcvdu, wide lcvdu, rb, svt-100, vt100
    aserialize_int("pong_angles"          , &angles                 ,             0, 2); // 2, 4, random
    aserialize_int("pong_batsizes"        , &batvalue               ,             0, 3); // short+short, tall+tall, short+tall, tall+short
    aserialize_int("pong_machine"         , (int*) &pong_machine    ,             0, 2); // AY-3-8500 (1976), AY-3-8500 (1977), AY-3-8550
    aserialize_int("pong_players"         , &players                ,             0, 3); // 2, 3 (left team), 3 (right team), 4
    aserialize_int("pong_serving"         , &serving                ,             0, 1); // auto, manual
    aserialize_int("pong_speed"           , &pongspeed              ,             0, 2); // slow, fast, random
    aserialize_int("pong_variant"         , &pong_variant           ,             0, VARIANTS - 1);
#ifdef WIN32
    aserialize_int("priority"             , &priority               ,             0, 2); // high, normal, low
#endif
    for (i = 0; i < 8; i++)
    {   sprintf((char*) tempstring, "recentmemmap_%d", i);
        aserialize_int((char*) tempstring , &recentmemmap[i]        ,            -1, MEMMAPS    - 1); // -1..30
        sprintf((char*) tempstring, "recentgame_%d", i);
        aserialize_int((char*) tempstring , &recentgame[i]          ,            -1, KNOWNGAMES - 1); // -1..KNOWNGAMES-1
    }
    aserialize_int("region"               , (int*) &region          ,             0, 1); // ntsc, pal
    aserialize_int("regionstart"          , &regionstart            ,             0, 32768 - 256);
    aserialize_int("robot_left"           , &robotspeed[0]          ,             0, ROBOTSPEED_INFINITE);
    aserialize_int("robot_right"          , &robotspeed[1]          ,             0, ROBOTSPEED_INFINITE);
#ifdef WIN32
    aserialize_int("samplerate"           , &samplerate             ,         11025, 44100); // 11025, 22050, 44100
#endif
#ifdef AMIGA
    aserialize_int("samplerate"           , &samplerate             ,         11025, 22050); // 11025, 22050
#endif
    aserialize_int("selbst_biosversion"   , &selbst_biosver         ,             0, 3); // none, 0.9, 1.0, 2.0
    aserialize_int("sensitivity_left"     , &sensitivity[0]         ,             1, 5); // very low, low, medium, high, very high
    aserialize_int("sensitivity_right"    , &sensitivity[1]         ,             1, 5); // very low, low, medium, high, very high
    aserialize_int("sidebarwidth"         , &sidebarwidth           ,             0, 65535);
    aserialize_int("si50_intselector"     , &si50_is                ,             0, 1); // AC line, keyboard
    aserialize_int("si50_interrupts"      , &si50_id                ,             0, 1); // direct, indirect
    aserialize_int("si50_parallelio"      , &si50_io                ,             0, 2); // memory mapped, extended, non-extended
    aserialize_ubyte("si50_toggles"       , &si50_toggles);
#ifdef AMIGA
    if (serializemode == SERIALIZE_WRITE && wsm == 1)
    {   aserialize_int("size"             , &windowed_size          ,             1, 6); // 1..6
    } else
#endif
        aserialize_int("size"             , &size                   ,             1, 6); // 1..6
    aserialize_int("sortby"               , &sortby                 ,             0, 1); // game name, machine
#ifdef AMIGA
    aserialize_int("soundoutput"          , &soundoutput            ,             0, 1); // AHI V4+, audio.device
#endif
#ifdef WIN32
    aserialize_int("speech_rate"          , &speech_rate            ,             0, 20); // 0..20 (ie. -10..+10)
    if (serializemode == SERIALIZE_WRITE)
    {   WideCharToMultiByte // fag to normal
        (   CP_ACP,
            0,
            voicename,
            -1,
            asciivoice,
            80, // not including terminator
            NULL,
            NULL
        );
    }
    aserialize_str("speech_voice"     ,  asciivoice);
    if (serializemode == SERIALIZE_READ)
    {   MultiByteToWideChar // normal to fag
        (   CP_ACP,
            0,
            asciivoice,
            -1,
            voicename,
            80 // not including terminator
        );
    }
#endif
#ifdef AMIGA
    aserialize_int("speech_pitch"         , (int*) &speech_pitch    ,            65, 320);
    aserialize_ubyte("speech_race"        , (UBYTE*) &speech_race);
    aserialize_ubyte("speech_sex"         , (UBYTE*) &speech_sex);
    aserialize_int("speech_wpm"           , (int*) &speech_wpm      ,            40, 400);
    aserialize_int("speech_articulation"  , (int*) &speech_articulation,          0, 255);
    aserialize_int("speech_centralization", (int*) &speech_centralizenum,         0, 100);
    aserialize_int("speech_centralizeto"  , (int*) &speech_centralizeto,          0,  10);
    aserialize_int("speech_enthusiasm"    , (int*) &speech_enthusiasm,            0, 255);
    aserialize_int("speech_frication"     , (int*) &speech_frication,           -32,  31);
    aserialize_int("speech_perturbation"  , (int*) &speech_perturbation,          0, 255);
    aserialize_int("speech_voicing"       , (int*) &speech_voicing,             -32,  31);
#endif
    aserialize_int("speed"                , &speedup                ,     SPEED_MIN, SPEED_MAX);
#ifdef WIN32
    aserialize_int("stretch"              , &stretching             ,             0, 2); // unstretched, stretch 4:3, stretch to fit
#endif
    aserialize_ubyte("tapeskewage"        , &tapeskewage);
    aserialize_int("timeunit"             , &timeunit               ,             0, 2); // cycles, clocks, pixels
    if (configversion != OLDEST)
    {   aserialize_int("twin_biosversion" , &twin_biosver         ,               0, 1); // old boot rom, new boot rom
    }
    aserialize_int("twin_dosversion"      , &twin_dosver            ,             0, 6); // EXOS, SDOS 2.0, SDOS 4.0, SDOS 4.2, TOS, UDOS, None
    aserialize_int("twin_printerunit"     , &prtunit                ,             0, 1); // 1st, 2nd
    for (i = 0; i < 2; i++)
    {   sprintf((char*) tempstring, "twin_ribbon_%d", i);
        aserialize_int((STRPTR) tempstring, &(printer[i].ribbon)    ,             0, 3); // black, red, green, blue

        sprintf((char*) tempstring, "twin_condensed_%d", i);
        aserialize_int((STRPTR) tempstring, &(printer[i].condensed) ,             0, 1); // normal, condensed
    }
    aserialize_int("verbosity"            , &verbosity              ,             0, 2); // VERBOSITY_MINIMUM/TABLE/MAXIMUM
    aserialize_int("viewctrlsas_arcadia"  , (int*) &arcadia_viewcontrolsas ,      0, 2); // Emerson, MPT-03, Palladium
    aserialize_int("viewctrlsas_8550"     , (int*) &pong8550_viewcontrolsas,      0, 1); // Interton 3000, Sheen
    aserialize_int("viewctrlsas_8600"     , (int*) &pong8600_viewcontrolsas,      0, 1); // Telstar, Telejogo
    aserialize_int("viewdiskas"           , (int*) &viewdiskas      ,             0, 1); // hex, characters
    aserialize_int("viewkybdas"           , (int*) &viewkybdas      ,             0, 2); // guest, host, overlays
    aserialize_int("viewmemoryas"         , (int*) &viewmemas       ,             0, 1); // hex, characters
    aserialize_int("viewmemorymapas"      , (int*) &viewmemas2             ,      0, 2); // contents, memory map, coverage report
    aserialize_int("viewpadsas"           , (int*) &viewpadsas      ,             0, 2); // guest, host, overlays
#ifdef WIN32
    aserialize_int("viewpadsas2_1st"      , (int*) &viewpadsas2[0]  ,             0, 1); // Gameware, Logitech
    aserialize_int("viewpadsas2_2nd"      , (int*) &viewpadsas2[1]  ,             0, 1); // Gameware, Logitech
#endif
#ifdef AMIGA
    aserialize_int("viewpadsas2"          , (int*) &viewpadsas2     ,             0, 1); // CD32, Megadrive
#endif
    aserialize_int("viewspeedas"          , &viewspeedas            ,             0, 2); // fps, khz, percents
    aserialize_int("volume"               , &hostvolume             ,HOSTVOLUME_MIN, HOSTVOLUME_MAX);
    aserialize_int("narrowprinter"        , (int*) &narrowprinter   ,             0, 1); // 0, 1
#ifdef AMIGA
    if (serializemode == SERIALIZE_WRITE && wsm == 1)
    {   aserialize_int("width"            , &windowed_wide          ,             1, 2); // 1..2
    } else
#endif
        aserialize_int("width"            , &wide                   ,             1, 2); // 1, 2
    aserialize_int("winleftx"             , &winleftx               ,        -32768, 32767);
    aserialize_int("wintopy"              , &wintopy                ,        -32768, 32767);
    aserialize_uword("console_start"      , &console[0]             ,             0, SCANCODES - 1); // host-specific
    aserialize_uword("console_a"          , &console[1]             ,             0, SCANCODES - 1); // host-specific
    aserialize_uword("console_b"          , &console[2]             ,             0, SCANCODES - 1); // host-specific
    aserialize_uword("console_reset"      , &console[3]             ,             0, SCANCODES - 1); // host-specific
    for (i = 0; i < 28; i++)
    {   sprintf((char*) tempstring, "left_%02d", i);
        aserialize_uword((STRPTR) tempstring, &keytable[i].keypads[0],            0, SCANCODES - 1); // host-specific
    }
    for (i = 0; i < 28; i++)
    {   sprintf((char*) tempstring, "right_%02d", i);
        aserialize_uword((STRPTR) tempstring, &keytable[i].keypads[1],            0, SCANCODES - 1); // host-specific
    }
#ifdef WIN32
    for (i = 0; i < 8; i++)
    {   sprintf(tempstring, "leftbutton_%d", i);
        aserialize_ubyte(         tempstring, &button[0][i]);
    }
    for (i = 0; i < 8; i++)
    {   sprintf(tempstring, "rightbutton_%d", i);
        aserialize_ubyte(         tempstring, &button[1][i]);
    }
#endif
#ifdef AMIGA
    for (i = 0; i < 4; i++)
    {   sprintf((char*) tempstring, "leftbutton_%d", i);
        aserialize_ubyte((STRPTR) tempstring, &button[0][i]);
    }
    for (i = 0; i < 4; i++)
    {   sprintf((char*) tempstring, "rightbutton_%d", i);
        aserialize_ubyte((STRPTR) tempstring, &button[1][i]);
    }
#endif
}

// MODULE CODE------------------------------------------------------------

MODULE void aserialize_str(STRPTR label, STRPTR contents)
{   int i,
        length;

    length = (int) strlen(label);
    if (serializemode == SERIALIZE_READ)
    {   if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   offset += length + 1;
            i = 0;
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   contents[i++] = IOBuffer[offset++];
            }
            contents[i] = EOS;
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        for (i = 0; i < length; i++)
        {   IOBuffer[offset++] = label[i];
        }
        IOBuffer[offset++] = '=';
        length = (int) strlen(contents);
        for (i = 0; i < length; i++)
        {   IOBuffer[offset++] = contents[i];
        }
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }

MODULE void aserialize_colours(STRPTR label, UBYTE* red, UBYTE* green, UBYTE* blue)
{   TEXT formatstring[80 + 1];
    int  length,
         tempred,
         tempgreen,
         tempblue;

    strcpy((char*) formatstring, label);
    strcat((char*) formatstring, "=$%02X%02X%02X");
    if (serializemode == SERIALIZE_READ)
    {   length = (int) strlen(label);
        if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   sscanf((char*) &IOBuffer[offset], (const char*) formatstring, &tempred, &tempgreen, &tempblue);
            *red   = (UBYTE) tempred;
            *green = (UBYTE) tempgreen;
            *blue  = (UBYTE) tempblue;
            offset += length + 1;
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   offset++;
            }
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        offset += sprintf((char*) &IOBuffer[offset], (const char*) formatstring, *red, *green, *blue);
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }

MODULE void aserialize_int(STRPTR label, int* value, int lowest, int highest)
{   TEXT formatstring[80 + 1];
    int  length,
         temp; // must be signed!

    strcpy((char*) formatstring, label);
    strcat((char*) formatstring, "=%d");
    if (serializemode == SERIALIZE_READ)
    {   length = (int) strlen(label);
        if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   sscanf((char*) &IOBuffer[offset], (const char*) formatstring, &temp);
            if (temp >= lowest && temp <= highest)
            {   *value = temp;
            } else
            {   zprintf(TEXTPEN_ERROR, "%s: integer value of %d is out of range! (Range is %d..%d. Defaulting to %d.)\n", label, temp, lowest, highest, *value);
            }
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   offset++;
            }
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        offset += sprintf((char*) &IOBuffer[offset], (const char*) formatstring, *value);
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }

MODULE void aserialize_uword(STRPTR label, UWORD* value, int lowest, int highest)
{   TEXT formatstring[80 + 1];
    int  length,
         temp; // must be signed!

    strcpy((char*) formatstring, label);
    strcat((char*) formatstring, "=%d");
    if (serializemode == SERIALIZE_READ)
    {   length = (int) strlen(label);
        if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   sscanf((char*) &IOBuffer[offset], (const char*) formatstring, &temp);
            if (temp >= lowest && temp <= highest)
            {   *value = (UWORD) temp;
            } else
            {   zprintf(TEXTPEN_ERROR, "%s: unsigned word value of %d is out of range! (Range is %d..%d.)\n", label, temp, lowest, highest);
            }
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   offset++;
            }
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        temp = (int) *value;
        offset += sprintf((char*) &IOBuffer[offset], (const char*) formatstring, temp);
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }

MODULE void aserialize_ubyte(STRPTR label, UBYTE* value)
{   TEXT formatstring[80 + 1];
    int  length,
         temp; // must be signed!

    strcpy((char*) formatstring, label);
    strcat((char*) formatstring, "=%d");
    if (serializemode == SERIALIZE_READ)
    {   length = (int) strlen(label);
        if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   sscanf((char*) &IOBuffer[offset], (const char*) formatstring, &temp);
            if (temp >= 0 && temp <= 255)
            {   *value = (UBYTE) temp;
            } else
            {   zprintf(TEXTPEN_ERROR, "%s: unsigned byte value of %d is out of range!\n", label, temp);
            }
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   offset++;
            }
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        temp = (int) *value;
        offset += sprintf((char*) &IOBuffer[offset], (const char*) formatstring, temp);
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }

MODULE void aserialize_bool(STRPTR label, int* value)
{   int i,
        length;

    length = (int) strlen(label);
    if (serializemode == SERIALIZE_READ)
    {   if
        (   !strnicmp((char*) &IOBuffer[offset], label, length)
         && IOBuffer[offset + length] == '='
        )
        {   offset += length + 1;
            if     (!strnicmp((char*) &IOBuffer[offset], "true" , 4))
            {   *value = TRUE;
                offset += 4;
            } elif (!strnicmp((char*) &IOBuffer[offset], "false", 5))
            {   *value = FALSE;
                offset += 5;
            } else
            {   zprintf(TEXTPEN_ERROR, "%s: invalid boolean!\n", label);
            }
            while (IOBuffer[offset] != CR && IOBuffer[offset] != LF)
            {   offset++;
            }
            while (IOBuffer[offset] == CR || IOBuffer[offset] == LF)
            {   offset++;
    }   }   }
    else
    {   // assert(serializemode == SERIALIZE_WRITE);
        for (i = 0; i < length; i++)
        {   IOBuffer[offset++] = label[i];
        }
        IOBuffer[offset++] = '=';
        if (*value)
        {   strcpy((char*) &IOBuffer[offset], "true" );
            offset += 4;
        } else
        {   strcpy((char*) &IOBuffer[offset], "false");
            offset += 5;
        }
#ifdef WIN32
        IOBuffer[offset++] = CR;
#endif
        IOBuffer[offset++] = LF;
}   }
