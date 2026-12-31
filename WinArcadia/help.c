// INCLUDES---------------------------------------------------------------

#include <stdio.h>
#include <string.h>

#ifdef WIN32
    #include "ibm.h"
    #define EXEC_TYPES_H
    #include "resource.h"
    #include <commctrl.h>
#endif
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"
#ifdef AMIGA
    #include <intuition/intuition.h>
    #include <intuition/gadgetclass.h>
    #include "amiga.h"
    #include <proto/intuition.h>
    #include <proto/locale.h> // GetCatalogStr()
#endif
#include "aa.h"

#include "overlays.h"

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT TEXT  autotext[GAMEINFOLINES][80 + 1],
             pgmtext[6 * KILOBYTE];
EXPORT ULONG keymap     = KEYMAP_HOST;
EXPORT int   key1       = GUESTKEY_2,
             key2       = GUESTKEY_1,
             key3       = GUESTKEY_3,
             key4       = GUESTKEY_0,
             viewkybdas = 2, // means overlays
             whichoverlay,
             whose[2]   = { 3, 3 }, // probably don't need...
             whosemouse = 3;        // ...to initialize these

EXPORT const STRPTR pongvarname[VARIANTS] =
{ "AY-3-8500/8550: Tennis",
  "AY-3-8500/8550: Soccer/Hockey",
  "AY-3-8500/8550: Handicap",
  "AY-3-8500/8550: Squash/Handball",
  "AY-3-8500/8550: Practice",
  "AY-3-8500/8550: Rifle #1",
  "AY-3-8500/8550: Rifle #2",
  "AY-3-8600: Tennis",
  "AY-3-8600: Hockey",
  "AY-3-8600: Soccer",
  "AY-3-8600: Squash",
  "AY-3-8600: Practice",
  "AY-3-8600: Gridball",
  "AY-3-8600: Basketball",
  "AY-3-8600: Basketball Practice",
  "AY-3-8600: 1 Player Target",
  "AY-3-8600: 2 Player Target"
};

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                    allglyphs;
IMPORT       TEXT                    asciiname_long[259][9 + 1],
                                     asciiname_short[259][3 + 1];
IMPORT       UBYTE                   button[2][8],
                                     memory[32768],
                                     r[7],
                                     startaddr_h,
                                     startaddr_l;
IMPORT       UWORD                   console[4];
IMPORT       ULONG                   swapped,
                                     viewpadsas;
IMPORT       int                     guestrmb,
                                     machine,
                                     memmap,
                                     phunsy_biosver, // needed by ISQWERTY
                                     pong_variant,
                                     selbst_biosver, // needed by ISQWERTY
                                     showstatusbars[2],
                                     whichgame,
                                     wsm;
IMPORT const struct KeyHelpStruct    keyhelp[40];
IMPORT       struct KeyNameStruct    keyname[SCANCODES];
IMPORT       struct KeyTableStruct   keytable[NUMKEYS];
IMPORT const struct KnownStruct      known[KNOWNGAMES];
IMPORT       struct MachineStruct    machines[MACHINES];
IMPORT       struct MemMapInfoStruct memmapinfo[MEMMAPS];
IMPORT       struct SubWindowStruct  subwin[SUBWINDOWS];
#ifdef WIN32
    IMPORT   int                     CatalogPtr, // APTR doesn't work
                                     joys,
                                     language;
    IMPORT   HICON                   smlicon;
    IMPORT   HWND                    hStatusBar,
                                     MainWindowPtr;
#endif
#ifdef AMIGA
    IMPORT   ULONG                   viewpadsas2;
    IMPORT   struct Catalog*         CatalogPtr;
    IMPORT   struct Gadget*          gadgets[GIDS];
    IMPORT   struct Window*          MainWindowPtr;
    IMPORT   Object*                 images[IMAGES];
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE const STRPTR varianthelp[VARIANTS] = {
// VARIANT_8550_TENNIS
"The ball will serve automatically towards the side which has just missed." \
" This sequence is repeated until a score of 15 is reached by one side, whereupon the game is stopped." \
" The ball will still bounce around but no further 'hits' or 'scores' can be made."
, // VARIANT_8550_SOCCER
"With this game each participant has a 'goalkeeper' and a 'forward'." \
" The layout is such that the 'goalkeeper' is in his normal position and the 'forward' can be positioned in any part of the playing area."
, // VARIANT_8550_HANDICAP
""
, // VARIANT_8550_SQUASH
"There are two players who alternately hit the ball into the court." \
" The right hand player is the one that hits first; it is then the left hand player's turn." \
" Each player is enabled alternately to ensure that the proper sequence of play is followed." \
" The ball is coloured to the colour of the bat of the next player who's to hit the ball."
, // VARIANT_8550_PRACTICE
"This game is similar to squash except that there is only one player." \
" The left score counts misses; the right score counts hits." \
" The game ends when either 15 misses occur or when 15 consecutive hits are made without a miss." \
" The right score is reset if it is not 15 and a miss occurs."
, // VARIANT_8550_RIFLE1
"This game has a large target which bounces randomly about the screen." \
" A photocell in the rifle is aimed at the target." \
" When the trigger is pulled, the shot counter is incremented and, if the rifle is on target, the hit counter is incremented, a hit noise is generated and the target is blanked for a short period." \
" After 15 shots the score appears but the game can still continue without additional scoring."
, // VARIANT_8550_RIFLE2
"In this game, the ball traverses the screen from left to right under control of the manual serve button." \
" Otherwise the game is as described for rifle game #1."
, // VARIANT_8600_TENNIS
"Each player can only move around his side of the court." \
" The game will start when the player whose turn it is to serve, depresses his service button." \
" The service will automatically change every 5 points scored." \
" At service the ball will move away from the service point with a random angle but always toward the net."
, // VARIANT_8600_HOCKEY
"The forwards of both sides have feedom to move over the entire playing area." \
" The goal keepers will be locked in the horizontal axis in front of their respective goals but will move in the vertical axis in the same manner as the forwards.\r\n" \
"  The game starts when both players have depressed their service buttons." \
" The ball will move away from the face off point with a randomly selected angle in either direction."
, // VARIANT_8600_SOCCER
"The motion of the players is as in the hockey game." \
" The game will start when the loser of the previous goal depresses his service button." \
" The ball will move away from the kickoff point with a randomly selected angle but always towards the goal of the winner of the previous goal."
, // VARIANT_8600_SQUASH
"Each player can move over the whole court." \
" The game will start when the player whose service it is, depresses his service button." \
" The ball moves off with a random angle toward the front wall." \
" The colour of the ball will change to the colour code of the next player to hit the ball." \
" Should the wrong player intercept or be hit by the ball it will be considered a fault." \
" Points will only be given if won on player's own service." \
" Points won on opponent's serve will only cause a service change."
, // VARIANT_8600_PRACTICE
"This game is a single player squash." \
" The right score counts the number of successive hits in the current game (to a maximum of 15), the left score the number of volleys played."
, // VARIANT_8600_GRIDBALL
"Each player has 3 sets of vertically moving barriers to block the ball from approaching his end and opening in the barriers to permit the ball to advance toward the opponent's end."
" The game starts when both players have depressed their service buttons." \
" The ball moves away from the face off point with a random angle in either direction."
, // VARIANT_8600_BASKETBALL
"The players must deflect the ball and cause it to enter the top of the goal to score." \
" The game starts when both players depress the service buttons." \
" The ball moves from the serve point with a random angle in either direction."
, // VARIANT_8600_BBPRACTICE
"The right counter displays the number of hits the player makes without scoring while the left counter shows the number of baskets made." \
" Play starts when the right serve button is depressed."
, // VARIANT_8600_TARGET1
"The single player target game is a game in which the player moves a cursor displayed on the TV screen over a moving target and depresses the serve button for shots to be taken." \
" The player has only one \"shot\" for each traversal of the screen by the target." \
" Additional \"shots\" are ignored after the first shot on each traverse." \
" The right score indicates the number of hits made and the left score indicates the misses." \
" A count is made on either score on each traverse of the target across the screen." \
" The target disappears when hit and the game ends when either of the scores displayed reaches 15."
, // VARIANT_8600_TARGET2
"The two player target game follows the same rules as the single player game except that both players control their own cursors and shot buttons." \
" The left score displayed is for the left player and the right score displayed is for the right player." \
" The target can only be shot at once on each traverse by either player but only recognizes the first hit." \
" The first player to reach a score of 15 wins the game."
}, hypergates[4] =
{ "Hyperspace and gates",
  "Hyperspace only",
  "Gates only",
  "Neither feature"
}, openings[4] =
{ "both openings",
  "top opening",
  "bottom opening",
  "neither opening"
}, mines[9] =
{ "blocked by obstacles",
  "go over obstacles",
  "destroy obstacles",
  "blckd by obstcls and vis mines",
  "blckd by obstcls but dstry vis mines",
  "go over obstacls but dstry vis mines",
  "blckd by obstcls and invis mines",
  "blckd by obstcls but dstry invis mines",
  "go over obstcls but dstry invis mines",
}, players[4] =
{ "human only",
  "human vs. human",
  "human vs. cnsle",
  "human vs. human"
}, balls[4] =
{ "normal",
  "guided",
  "catch",
  "pntrtng"
}, numplayers[3] =
{ "Human vs. console game",
  "Human vs. human game",
  "Console vs. console demo"
}, airseaattack[5] =
{ "Ship vs. large submarine",
  "Ship vs. small submarine",
  "Submarine vs. aeroplane",
  "Shooting gallery",
  "Shooting gallery"
}, airseabattle[5] =
{ "Ship vs. large submarine",
  "Ship vs. small submarine",
  "Rocket launcher vs. aeroplane",
  "Shooting gallery",
  "Shooting gallery"
}, carraces[5] =
{ "Grand prix",
  "Rally",
  "Slalom (1st track)",
  "Slalom (2nd track)",
  "Slalom (3rd track)"
}, features[20] =
{ "no features",
  "no features",
  "controlled depth charge",
  "controlled depth charge",
  "no features",
  "no features",
  "controlled depth charge",
  "controlled depth charge",
  "no features",
  "controlled speed",
  "controlled missiles",
  "controlled speed and missiles",
  "no features",
  "no features",
  "controlled missiles",
  "controlled missiles",
  "rebounding missiles",
  "rebounding missiles",
  "controlled rebounding missiles",
  "controlled rebounding missiles",
}, headon[9] =
{ "Black human vs. 1 purple console. Avoid car",
  "Black human vs. 2 purple consoles. Avoid cars",
  "Red human vs. 1 purple console. Hit car",
  "Red human vs. 2 purple consoles. Hit cars",
  "Red hmn vs. 1 ylw cnsle, then grn hmn vs. 1 ylw cnsle. Avoid car",
  "Red hmn vs. 2 ylw cnsls, then grn hmn vs. 2 ylw cnsls. Avoid cars",
  "Red hmn vs. 1 blue cnsle, then grn hmn vs. 1 blue cnsle. Hit car",
  "Red hmn vs. 2 blue cnsls, then grn hmn vs. 2 blue cnsls. Hit cars",
  "Black human vs. blue human. Alternating"
}, hunting1[4] =
{ "No movement",
  "Move bullet",
  "Move man",
  "Turn man"
}, hunting2[8] =
{ "unltd normal shots + time",
  "unltd normal shots + time",
  "unltd normal shots + time",
  "unltd rflcting shots + time",
  "unltd normal shots, ltd time",
  "20 normal shots, unltd time",
  "20 normal shots, ltd time",
  "20 rflctng shots, ltd time"
}, shootgal[4] =
{ "unlimited normal shots",
  "unlimited normal shots",
  "20 normal shots",
  "20 reflecting shots"
}, invaders[4] =
{ "blue",
  "black",
  "red",
  "purple"
}, olympics1[12] =
{ "tennis singles",
  "tennis doubles",
  "football",
  "ice hockey",
  "table tennis",
  "volleyball",
  "basketball 1",
  "basketball 2",
  "pinball",
  "wipe-out",
  "pinball",
  "wipe-out"
}, olympics2[5] =
{ "amateur",
  "progress",
  "professional",
  "trick 1",
  "trick 2"
}, planetdefender[4] =
{ "Yellow",
  "Red",
  "Green",
  "White"
}, superinvaders[15] =
{ "auto launching + detonation",
  "auto launching + detonation",
  "mnl launching but auto detonation",
  "mnl launching but auto detonation",
  "auto launching but mnl detonation",
  "auto launching but mnl detonation",
  "auto launching + detonation",
  "auto launching + detonation",
  "mnl launching but auto detonation",
  "mnl launching but auto detonation",
  "auto launching but mnl detonation",
  "auto launching but mnl detonation",
  "auto launching + detonation",
  "mnl launching but auto detonation",
  "auto launching but mnl detonation"
}, i_combat[26] =
{ "Tanks, day, clear, long range",              // game  1
  "Tanks, day, absrbnt brcds #2, long range",
  "Tanks, day, absrbnt brcds #3, long range",
  "Tanks, day, absrbnt brcds #4, long range",
  "Tanks, day, minefields #5, long range",      // game  5
  "Tanks, day, minefields #6, long range",
  "Tanks, day, rbndng brcds #2, long range",
  "Tanks, day, rbndng brcds #4, long range",
  "Tanks, night, clear, long range",
  "Tanks, night, absrbnt brcds #2, long range", // game 10
  "Tanks, night, absrbnt brcds #3, long range",
  "Tanks, night, absrbnt brcds #4, long range",
  "Tanks, night, rbndng brcds #2, long range",
  "Tanks, night, rbndng brcds #4, long range",
  "Tanks, day, clear, short range",             // game 15
  "Tanks, night, clear, short range",
  "Single biplanes, clouds #5, long range",
  "Double biplanes, clouds #5, long range",
  "Single biplanes, clouds #6, long range",
  "Double biplanes, clouds #6, long range",     // game 20
  "Single biplanes, clouds #5, short range",
  "Single jets, clouds #5, long range",
  "Double jets, clouds #5, long range",
  "Single jets, clouds #6, long range",
  "Double jets, clouds #6, long range",         // game 25
  "Single jets, clouds #6, short range"         // game 26
}, musicalgames[8] =
{ "Free play",
  "Plays \"When the Saints Go Marching In\"",
  "Simon, 1 human copying console, 4 notes",
  "Simon, 2 humans copying console, 4 notes",
  "Simon, 1 human copying console, 6 notes",
  "Simon, 2 humans copying console, 6 notes",
  "Simon, 2 humans copying 2 humans, 4 notes",
  "Simon, 2 humans copying 2 humans, 6 notes"
}, wintersports[8] =
{ "Ski jump, no wind, 1 player",
  "Ski jump, no wind, 2 players",
  "Ski jump, steady wind force from varying direction, 1 player",
  "Ski jump, steady wind force from varying direction, 2 players",
  "Ski jump, varying wind force + direction, 1 player",
  "Ski jump, varying wind force + direction, 2 players",
  "Slalom, 1 player",
  "Slalom, 1 player", // this is no mistake
}, treasurehunt[4] =
{ "Normal",
  "Normal",
  "Pictorial symbols",
  "Arrows + numerals"
}, challenge[7] =
{ "left human vs. right human",
  "easy console vs. human",
  "normal console vs. human",
  "hard console vs. human",
  "human vs. easy console",
  "human vs. normal console",
  "human vs. hard console"
}, spacewar[4] =
{ "Enemy attack",
  "Space docking manoeuvre",
  "Duel in outer space",
  "Double attack"
}, monsterman[3] =
{ "easy",
  "normal",
  "hard"
}, supermaze[6] =
{ "Normal maze",
  "Hidden maze",
  "Invisible maze",
  "Changing maze",
  "Moving maze",
  "Cat and mouse"
}, i_bowling[16] =
{ "Toppling in Twos, 2 alternating players, 9 pins",
  "Toppling with Figures, 2 alternating players, 1/3/4/1/2/3 pins",
  "Foxhunting, 2 alternating players, 9 pins",
  "Foxhunting with Figures, 2 alternating players, 1/3/4/1/2/3 pins",
  "Headpin, 2 alternating players, 9 pins",
  "Bowling, 2 alternating players, 10 pins",
  "Tandem, 2 simultaneous players, 9 pins",
  "Toppling with Figures, 2 simultaneous players, 1/3/4/1/2/3 pins",
  "Foxhunting, 2 simultaneous players, 9 pins",
  "Foxhunting with Figures, 2 simultaneous players, 1/3/4/1/2/3 pins",
  "Headpin Simultaneous, 2 simultaneous players, 9 pins",
  "Tandem Bowling, 2 simultaneous players, 10 pins",
  "Toppling, 1 player, 9 pins",
  "Toppling with Figures, 1 player, 1/3/4/1/2/3 pins",
  "Headpin, 1 player, 9 pins",
  "Bowling, 1 player, 10 pins"
}, shootout[3] =
{ "2 players, unlimited",
  "2 players, 6",
  "1 player, 99"
}, casino[3] =
{ "Roulette, 1/2 players",
  "One-Armed Bandit, 1 player",
  "One-Armed Bandit, 2 players",
}, draughts[15] =
{ "Normal rules, human vs. human, must take men",
  "Normal rules, human vs. human, can take men",
  "Normal rules, human vs. easy console, must take men",
  "Normal rules, human vs. easy console, can take men",
  "Normal rules, human vs. normal console, must take men",
  "Normal rules, human vs. normal console, can take men",
  "Normal rules, human vs. hard console, must take men",
  "Normal rules, human vs. hard console, can take men",
  "Inverted rules, human vs. easy console, must take men",
  "Inverted rules, human vs. easy console, can take men",
  "Inverted rules, human vs. normal console, must take men",
  "Inverted rules, human vs. normal console, can take men",
  "Inverted rules, human vs. hard console, must take men",
  "Inverted rules, human vs. hard console, can take men",
  "Board editor"
}, backgammon[4] =
{ "Human (rolled by console) vs. human (rolled by console)",   // "4"
  "Human (rolled by console) vs. console (rolled by console)", // "1"
  "Human (rolled by human) vs. console (rolled by console)",   // "2"
  "Human (rolled by human) vs. console (rolled by human)"      // "3"
}, horseracing[4] =
{ "no obstacles",
  "water jump",
  "double oxer",
  "changing obstacles"
}, i_capture[3] =
{ "human vs. human",
  "human vs. console",
  "console vs. human"
}, chess[4] =
{ "normal",
  "random",
  "forwards",
  "backwards"
}, testcart[15] =
{ "Left controller and console keys",             // "01"
  "Right controller and console keys",            // "02"
  "Analog paddles",                               // "03"
  "Background",                                   // "04"
  "Normal checkerboard",                          // "05"
  "Inverted checkerboard",                        // "06"
  "Border",                                       // "07"
  "Score display (top, 2 groups of 2 digits)",    // "08"
  "Score display (bottom, 2 groups of 2 digits)", // "09"
  "Score display (top, 1 groups of 4 digits)",    // "10"
  "Score display (bottom, 1 groups of 4 digits)", // "11"
  "4 sprites",                                    // "12"
  "1 sprite in various sizes",                    // "13"
  "Tones",                                        // "14"
  "Explosions"                                    // "15"
};

// MODULE FUNCTIONS-------------------------------------------------------

MODULE int buttontranslate(int player, int which);

// EXPORTED CODE----------------------------------------------------------

EXPORT void generate_autotext(void)
{   int i, j,
        thesize = 0; // initialized to avoid spurious SAS/C compiler warnings
#ifdef AMIGA
    int theimage;
#endif

    strcpy((char*) autotext[AUTOLINE_MACHINE], memmapinfo[memmap].name);

    if (machines[machine].coinop || machine == PONG || machine == TYPERIGHT)
    {   strcpy((char*) autotext[AUTOLINE_GAMENAME ], memmapinfo[memmap].name);
        strcpy((char*) autotext[AUTOLINE_CREDITS  ], memmapinfo[memmap].credits);
        strcpy((char*) autotext[AUTOLINE_REFERENCE], "-");
        strcpy((char*) autotext[AUTOLINE_CRC32    ], LLL(MSG_ENGINE_NOTAPPLICABLE, "n/a"));
        if (machines[machine].coinop)
        {   strcpy
            (   (char*) autotext[AUTOLINE_COMPLANG],
                LLL(
                    MSG_MACHINECODE, "Machine code"
            )   );
            thesize = memmapinfo[memmap].thesize;
        } elif (machine == PONG)
        {   strcpy((char*) autotext[AUTOLINE_COMPLANG], "Microcode");
        } elif (machine == TYPERIGHT)
        {   strcpy((char*) autotext[AUTOLINE_COMPLANG], LLL(MSG_ENGINE_NOTAPPLICABLE, "n/a"));
    }   }
    elif (whichgame == -1)
    {   strcpy((char*) autotext[AUTOLINE_GAMENAME ], "-");
        strcpy((char*) autotext[AUTOLINE_CREDITS  ], "?");
        strcpy((char*) autotext[AUTOLINE_REFERENCE], "?");
        strcpy((char*) autotext[AUTOLINE_SIZE     ], "?");
        strcpy((char*) autotext[AUTOLINE_CRC32    ], "?");
        strcpy((char*) autotext[AUTOLINE_COMPLANG ], "?");
    } else
    {
#ifdef WIN32
        if (language == LANGUAGE_RUS && whichgame == TETRISPOS)
        {   strcpy((char*) autotext[AUTOLINE_GAMENAME], "ÊÕò¡Ì±");
        } else
#endif
        strcpy((char*) autotext[AUTOLINE_GAMENAME ], known[whichgame].name);
        strcpy((char*) autotext[AUTOLINE_CREDITS  ], known[whichgame].credits);
        strcpy((char*) autotext[AUTOLINE_REFERENCE], known[whichgame].reference);
        thesize = known[whichgame].size;
        sprintf
        (   (char*) autotext[AUTOLINE_CRC32],
            "$%08lX/$%08lX%08lX", // MorphOS version apparently needs %lX not %X
            known[whichgame].crc32,
            known[whichgame].crc64_h,
            known[whichgame].crc64_l
        );
        switch (known[whichgame].complang)
        {
        case CL_MISC:
            strcpy
            (   (char*) autotext[AUTOLINE_COMPLANG],
                LLL(
                    MSG_MISCELLANEOUS, "Miscellaneous"
            )   );
        acase CL_MC:
            strcpy
            (   (char*) autotext[AUTOLINE_COMPLANG],
                LLL(
                    MSG_MACHINECODE,   "Machine code"
            )   );
        acase CL_TEXT:  strcpy((char*) autotext[AUTOLINE_COMPLANG], "ASCII text");
        acase CL_MWB:   strcpy((char*) autotext[AUTOLINE_COMPLANG], "MicroWorld BASIC");
        acase CL_FORTH: strcpy((char*) autotext[AUTOLINE_COMPLANG], "FORTH");
        acase CL_12KB:  strcpy((char*) autotext[AUTOLINE_COMPLANG], "12K BASIC");
        acase CL_MB:    strcpy((char*) autotext[AUTOLINE_COMPLANG], "2650 Micro BASIC");
        acase CL_C2001: strcpy((char*) autotext[AUTOLINE_COMPLANG], "Compiler 2001");
        acase CL_8KB13: strcpy((char*) autotext[AUTOLINE_COMPLANG], "8K BASIC 1.3");
        acase CL_TCT:   strcpy((char*) autotext[AUTOLINE_COMPLANG], "TCT BASIC");
        acase CL_ZUG:   strcpy((char*) autotext[AUTOLINE_COMPLANG], "Zug (compiled)");
        adefault: // should never happen
            strcpy((char*) autotext[AUTOLINE_COMPLANG], "?");
    }   }

    if (machine == PONG || machine == TYPERIGHT)
    {   strcpy((char*) autotext[AUTOLINE_SIZE     ], LLL(MSG_ENGINE_NOTAPPLICABLE, "n/a"));
        strcpy((char*) autotext[AUTOLINE_STARTADDR], LLL(MSG_ENGINE_NOTAPPLICABLE, "n/a"));
    } else
    {   if (whichgame != -1 || machines[machine].coinop)
        {   if (thesize % 256)
            {   sprintf
                (   (char*) autotext[AUTOLINE_SIZE],
                    LLL(
                        MSG_ENGINE_BYTES,
                        "%d bytes"
                    ),
                    thesize
                );
            } else
            {   if (thesize / KILOBYTE >= 1 || thesize == 0)
                {   sprintf((char*) autotext[AUTOLINE_SIZE], "%ld", (long int) (thesize / KILOBYTE));
                } else
                {   autotext[AUTOLINE_SIZE][0] = EOS;
                }
                switch (thesize % KILOBYTE)
                {
                case  256: strcat((char*) autotext[AUTOLINE_SIZE], allglyphs ? "¼" : ".25");
                acase 512: strcat((char*) autotext[AUTOLINE_SIZE], allglyphs ? "½" : ".5" ); // English (1252 or 28605) and Greek (1253) have ½ (at $BD) but Polish (1250) and Russian (1251) don't
                acase 768: strcat((char*) autotext[AUTOLINE_SIZE], allglyphs ? "¾" : ".75");
                }
                strcat((char*) autotext[AUTOLINE_SIZE], LLL(MSG_ENGINE_KILOBYTES, "K"));
        }   }

        sprintf
        (   (char*) autotext[AUTOLINE_STARTADDR],
            "$%X",
            (unsigned int) ((startaddr_h * 256) + startaddr_l)
        );
    }

    j = 0;
    for (i = 0; i <= (int) strlen(overlays[whichoverlay][32]); i++)
    {
#ifdef WIN32
        if (overlays[whichoverlay][32][i] == '\n')
        {   pgmtext[j++] = '\r';
        }
#endif
        pgmtext[j++] = overlays[whichoverlay][32][i];
    }

    if (memmap == MEMMAP_8550 || memmap == MEMMAP_8600)
    {
#ifdef AMIGA
        strcat((char*) pgmtext, "\n\n");
#endif
#ifdef WIN32
        strcat(        pgmtext, "\r\n\r\n");
#endif
        strcat((char*) pgmtext, varianthelp[pong_variant]);
    }

    if (showstatusbars[wsm] && MainWindowPtr)
    {
#ifdef AMIGA
        theimage = getsmallimage1(whichgame, memmap);
        if (!images[theimage])
        {   load_images(theimage, theimage, FALSE);
        }
        SetGadgetAttrs(gadgets[GID_MA_BU1], MainWindowPtr, NULL, GA_Image, images[theimage], TAG_DONE); // this autorefreshes
#endif
#ifdef WIN32
        if (hStatusBar)
        {   SendMessage(hStatusBar, SB_SETICON, 0, (LPARAM) smlicon);
        }
#endif
        dogamename();
}   }

EXPORT void update_variant(FLAG force)
{   FAST    int    val;
    FAST    STRPTR digits;
    PERSIST UBYTE  t1, t2;
    PERSIST TEXT   thestring[80 + 1];

    if
    (   !subwin[SUBWINDOW_GAMEINFO].hwnd
     || (   machine != ARCADIA
         && machine != INTERTON
         && machine != ELEKTOR
         && machine != PONG
    )   )
    {   return;
    }

    if (machine == PONG)
    {   if (!force && t1 == (UBYTE) pong_variant)
        {   return;
        }
        t1 = (UBYTE) pong_variant;
        st_set2(SUBWINDOW_GAMEINFO, IDC_AUTOSENSE9, pongvarname[pong_variant]);
        return;
    }

    switch (whichgame)
    {
    // ARCADIA games------------------------------------------------------
    case BREAKAWAYPOS: // game-1 is $1AFC, opt-1 is $1AFD
        if (!force && t1 == memory[0x1AFC] && t2 == memory[0x1AFD])
        {   return;
        }
        t1 = memory[0x1AFC];
        t2 = memory[0x1AFD];
        sprintf
        (   thestring,
            "%s, %s %s paddle(s), %s, %s ball, %s walls",
            ( memory[0x1AFC] <=  3) ? "6 balls" : "5 mins",
            ( memory[0x1AFC] <= 11) ? "normal"  : "shrinking",
            ((memory[0x1AFD] &   3) <= 1) ? "long"  : "short",
            players[(memory[0x1AFC] & 15) / 4],
            balls[   memory[0x1AFC] &  3     ],
            ( memory[0x1AFD] &   1      ) ? "invis" : "vis"        );
    acase CATTRAXPOS: // game-1 is $18FB, opt-1 is $1AF5
        if (!force && t1 == memory[0x18FB] && t2 == memory[0x1AF5])
        {   return;
        }
        t1 = memory[0x18FB];
        t2 = memory[0x1AF5];
        sprintf
        (   thestring,
            "%s, %s red dog, %s",
            hypergates[memory[0x18FB] & 3],
            (memory[0x1AF5] > 3) ? "fast" : "slow",
            openings[memory[0x1AF5] & 3]
        );
    acase A_CIRCUSPOS: // game is $1AE4, player is bit 4 of $18DF
        if (!force && t1 == memory[0x1AE4] && t2 == (memory[0x18DF] & 0x10))
        {   return;
        }
        t1 = memory[0x1AE4];
        t2 = memory[0x18DF] & 0x10;
        sprintf
        (   thestring,
            "%s, %s balloons, %s platforms",
            (  memory[0x18DF]   & 0x10)       ? "2 players"  : "1 player",
            (((memory[0x1AE4] - 1) & 3) >= 2) ? "bounce off" : "pass through",
            (((memory[0x1AE4] - 1) & 7) >= 4) ? "has"        : "lacks"
        );
    acase A_COMBATPOS: // game is $18E6 (actual value rather than BCD)
    case A_COMBATODPOS:
        if (!force && t1 == memory[0x18E6])
        {   return;
        }
        t1 = memory[0x18E6];
        if (memory[0x18E6] >= 1 && memory[0x18E6] <= 72)
        {   sprintf
            (   thestring,
                "Tanks, %s %s %s missiles %s",
                (((memory[0x18E6] - 1) & 7) >= 4) ? "fast"  : "slow",
                (((memory[0x18E6] - 1) & 3) >= 2) ? "short" : "long",
                (((memory[0x18E6] - 1) & 3) >= 2) ? "bendy" : "strght",
                mines[((memory[0x18E6] - 1) / 8)]
            );
        } elif (memory[0x18E6] >= 73 && memory[0x18E6] <= 88)
        {   sprintf
            (   thestring,
                "Planes %c, %s %s %s missiles %s",
                (memory[0x18E6] >= 81) ? 'B' : 'A',
                (((memory[0x18E6] - 1) & 7) >= 4) ? "fast"  : "slow",
                (((memory[0x18E6] - 1) & 3) >= 2) ? "short" : "long",
                (((memory[0x18E6] - 1) & 3) >= 2) ? "bendy" : "strght",
                mines[1]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase ESCAPEPOS: // game-1 is $18FB, opt-1 is $1AF4
        if (!force && t1 == memory[0x18FB] && t2 == memory[0x1AF4])
        {   return;
        }
        t1 = memory[0x18FB];
        t2 = memory[0x1AF4];
        sprintf
        (   thestring,
            "%d bullet(s), %d robots",
            memory[0x18FB] & 3,
            8 + ((memory[0x1AF4] & 3) * 4)
        );
    acase JUNGLERPOS: // game-1 is r5, opt-1 is r6
        if (!force && t1 == r[5] && t2 == r[6])
        {   return;
        }
        t1 = r[5];
        t2 = r[6];
        sprintf
        (   thestring,
            "%s mode, maze #%d, %d enemy/ies, %s speed",
            (r[5] <= 7) ? "Game" : "Demo",
            1 + (r[5] % 8),
            (r[6] >= 4) ? 2 : 1,
            ((r[6] & 3) >= 2) ? "fast" : "slow"
        );
    acase NIBBLEMENPOS: // game-1 is $18FB, opt-1 is $1AF5
    case SUPERGOBBLERPOS:
        if (!force && t1 == memory[0x18FB] && t2 == memory[0x1AF5])
        {   return;
        }
        t1 = memory[0x18FB];
        t2 = memory[0x1AF5];
        sprintf
        (   thestring,
            "%s, %s red ghost, %s",
            hypergates[memory[0x18FB] & 3],
            (memory[0x1AF5] > 3) ? "fast" : "slow",
            openings[memory[0x1AF5] & 3]
        );
    acase R2DTANKPOS: // game+$10 is $18EA, opt+$10 is $18E9
        if (!force && t1 == memory[0x18EA] && t2 == memory[0x18E9])
        {   return;
        }
        t1 = memory[0x18EA];
        t2 = memory[0x18E9];
        sprintf
        (   thestring,
            "%s, %d fences",
            (memory[0x18EA] >= 0x11 && memory[0x18EA] <= 0x13) ? (char*) numplayers[memory[0x18EA] - 0x11]      : "?",
            (memory[0x18E9] >= 0x11 && memory[0x18E9] <= 0x13) ?                  ((memory[0x18E9] - 0x11) * 2) : 0
        );
    acase ROBOTKILLERPOS: // game-1 is $18FB, opt-1 is $1AF4
        if (!force && t1 == memory[0x18FB] && t2 == memory[0x1AF4])
        {   return;
        }
        t1 = memory[0x18FB];
        t2 = memory[0x1AF4];
        sprintf
        (   thestring,
            "%d bullet(s), %s difficulty, %d robots",
             memory[0x18FB] & 3,
            (memory[0x1AF4] <= 3) ? "easy" : "hard",
            8 + ((memory[0x1AF4] & 3) * 4)
        );
    acase SUPERBUG1POS:
    case SUPERBUG2POS:
        if (!force && t1 == memory[0x1A0E]) // level-1 is $1A0E
        {   return;
        }
        t1 = memory[0x1A0E];
        sprintf
        (   thestring,
            "%d seconds per stage",
            50 - (memory[0x1A0E] * 10)
        );
    acase TANKSALOTPOS: // game-1 is $18FB, opt-1 is $1AF5
        if (!force && t1 == memory[0x18FB] && t2 == memory[0x1AF5])
        {   return;
        }
        t1 = memory[0x18FB];
        t2 = memory[0x1AF5];
        sprintf
        (   thestring,
            "%s warp man, %s gates, %d warp base positions",
            ((memory[0x18FB] & 3) <= 1) ? "Can" : "Can't",
            ((memory[0x18FB] & 7) <= 3) ? "has" : "lacks",
            ((memory[0x1AF5] & 3) <= 2) ? (4 - (memory[0x1AF5] & 3)) : 0
        );
    acase A_CAPTUREPOS: // level and limited time flag are $18E0
        if (!force && t1 == memory[0x18E0])
        {   return;
        }
        t1 = memory[0x18E0];
        if
        (   (memory[0x18E0] & 0x70) >= 0x10
         && (memory[0x18E0] & 0x70) <= 0x60
        )
        {   sprintf
            (   thestring,
                "%s, %d advantage(s), %s time",
                ((memory[0x18E0] & 0x70) == 0x60) ? "2 players" : "1 player",
                ((memory[0x18E0] & 0x70) == 0x60) ? 0           : (((memory[0x18E0] & 0x70) >> 4) - 1),
                ( memory[0x18E0] & 0x02         ) ? "limited"   : "unlimited"
            );
        } else
        {   strcpy(thestring, "?");
        }
    // INTERTON and ELEKTOR games-----------------------------------------
    acase AIRSEAATTACKPOS: // game is $1F5C (in BCD format)
        if (!force && t1 == memory[0x1F5C])
        {   return;
        }
        t1 = memory[0x1F5C];
        if
        (    memory[0x1F5C]         <= 0x20
         && (memory[0x1F5C] & 0x0F) <= 0x09
        )
        {   val = (((memory[0x1F5C] & 0xF0) >> 4) * 10)
                +   (memory[0x1F5C] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s, %s",
                airseaattack[val / 4],
                features[    val    ],
                ((val & 1) || val == 8 || val == 10) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase AIRSEABATTLEPOS: // game is $1F5C (in BCD format)
        if (!force && t1 == memory[0x1F5C])
        {   return;
        }
        t1 = memory[0x1F5C];
        if
        (    memory[0x1F5C]         <= 0x20
         && (memory[0x1F5C] & 0x0F) <= 0x09
        )
        {   val = (((memory[0x1F5C] & 0xF0) >> 4) * 10)
                +   (memory[0x1F5C] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s, %s",
                airseabattle[val / 4],
                features[    val    ],
                ((val & 1) || val == 8 || val == 10) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase CARRACESPOS: // game-1 is $1F1E
    case GRANDPRIXPOS:
        if (!force && t1 == memory[0x1F1E])
        {   return;
        }
        t1 = memory[0x1F1E];
        if (memory[0x1F1E] <= 9)
        {   sprintf
            (   thestring,
                "%s, %s",
                carraces[memory[0x1F1E] / 2],
                (memory[0x1F1E] & 1) ? "1 player" : "2 players" 
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase HEADONPOS: // game-1 is $1F4E
        if (!force && t1 == memory[0x1F4E])
        {   return;
        }
        t1 = memory[0x1F4E];
        if (memory[0x1F4E] <= 8)
        {   sprintf
            (   thestring,
                "%s.",
                headon[memory[0x1F4E]]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase I_HUNTINGPOS: // game is $1F5C (in BCD format)
    case E_HUNTINGPOS:
        if (!force && t1 == memory[0x1F5C])
        {   return;
        }
        t1 = memory[0x1F5C];
        if
        (    memory[0x1F5C]         <= 0x64
         && (memory[0x1F5C] & 0x0F) <= 0x09
        )
        {   val = (((memory[0x1F5C] & 0xF0) >> 4) * 10)
                +   (memory[0x1F5C] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s, %s fish, %d trgts, %s",
                hunting1[ val / 16],
                hunting2[(val % 16) / 2],
                (val % 16 <= 3) ? "no"         : ((val      <= 15) ? "right" : "lt+rt"),
                (val % 16 <= 1) ? 8            : ((val % 16 <=  3) ? 12      : 16            ),
                (val %  2     ) ? "2 players"  : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase _4INAROWPOS: // game-1 is $1F0E
        if (!force && t1 == memory[0x1F0E])
        {   return;
        }
        t1 = memory[0x1F0E];
        if (memory[0x1F0E] <= 13)
        {   sprintf
            (   thestring,
                "%s, %s, %s",
                (memory[0x1F0E] <= 6) ? "7*6"      : "8*6",
                (memory[0x1F0E] %  7) ? "1 player" : "2 players",
                challenge[memory[0x1F0E] % 7]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase I_BOWLINGPOS: // game is $1F1E (in BCD format)
        if (!force && t1 == memory[0x1F1E])
        {   return;
        }
        t1 = memory[0x1F1E];
        if
        (   ( memory[0x1F1E]         <= 0x16)
         && ((memory[0x1F1E] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1F1E] & 0xF0) >> 4) * 10)
                +   (memory[0x1F1E] & 0x0F      )
                - 1;
            strcpy(thestring, i_bowling[val]);
        } else
        {   strcpy(thestring, "?");
        }
    acase CASINOPOS: // game is $1F6B
        if (!force && t1 == memory[0x1F6B])
        {   return;
        }
        t1 = memory[0x1F6B];
        if (memory[0x1F6B] >= 1 && memory[0x1F6B] <= 3)
        {   strcpy(thestring, casino[memory[0x1F6B] - 1]);
        } else
        {   strcpy(thestring, "?");
        }
    acase I_CIRCUSPOS: // game-1 is lower nybble of $1F1E
        if (!force && t1 == (memory[0x1F1E] & 0x0F))
        {   return;
        }
        t1 = memory[0x1F1E] & 0x0F;
        sprintf
        (   thestring,
            "%s, %s, %s, %s",
            ( memory[0x1F1E]      & 0x08) ? "Non-moving" : "Moving",
            ( memory[0x1F1E]      & 0x04) ? "strips"     : "balloons",
            ( memory[0x1F1E]      & 0x02) ? "fast"       : "slow",
            ((memory[0x1F1E] + 1) & 0x02) ? "2 players"  : "1 player"
        );
    acase I_COMBATAPOS: // game is $1F0E (in BCD format)
    case I_COMBATBPOS:
        if (!force && t1 == memory[0x1F0E])
        {   return;
        }
        t1 = memory[0x1F0E];
        if
        (   ( memory[0x1F0E]         <= 0x26)
         && ((memory[0x1F0E] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1F0E] & 0xF0) >> 4) * 10)
                +   (memory[0x1F0E] & 0x0F      )
                - 1;
            strcpy(thestring, i_combat[val]);
        } else
        {   strcpy(thestring, "?");
        }
    acase DRAUGHTSPOS: // game is $1F1E
        if (!force && t1 == memory[0x1F1E])
        {   return;
        }
        t1 = memory[0x1F1E];
        if (memory[0x1F1E] >= 1 && memory[0x1F1E] <= 15)
        {   strcpy(thestring, draughts[memory[0x1F1E] - 1]);
        } else
        {   strcpy(thestring, "?");
        }
    acase MASTERMINDPOS: // game is $1FA9 (in BCD format)
        if (!force && t1 == memory[0x1FA9])
        {   return;
        }
        t1 = memory[0x1FA9];
        if
        (   ( memory[0x1FA9]         <= 0x24)
         && ((memory[0x1FA9] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1FA9] & 0xF0) >> 4) * 10)
                +   (memory[0x1FA9] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s duplicates, range 1-%d, %s",
                ( val < 12     ) ? "Figures"   : "Symbols",
                ((val % 12) < 6) ? "has"       : "lacks",
                ((val %  6) / 2) + 6, // 6..8
                ( val &  1     ) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase INVADERAPOS: // game-1 is $1F0F
    case INVADERBPOS:
        if (!force && t1 == memory[0x1F0F])
        {   return;
        }
        t1 = memory[0x1F0F];
        if (memory[0x1F0F] <= 15)
        {   sprintf
            (   thestring,
                "%s bases, %s sky, %s, %s missiles, %s",
                (memory[0x1F0F] & 8) ? "Lacks"     : "Has",
                invaders[memory[0x1F0F] / 4],
                (memory[0x1F0F] & 4) ? "fast"      : "slow",
                (memory[0x1F0F] & 2) ? "guided"    : "unguided",
                (memory[0x1F0F] & 1) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase MONSTERMANPOS: // game is $1F0F-1
        if (!force && t1 == memory[0x1F0F])
        {   return;
        }
        t1 = memory[0x1F0F];
        if (memory[0x1F0F] <= 11)
        {   sprintf
            (   thestring,
                "Spider can%s leave, %s, %s, %d insect(s)",
                (memory[0x1F0F] >= 4 && memory[0x1F0F] <= 7) ? "not" : "",
                monsterman[memory[0x1F0F] / 4],
                (memory[0x1F0F] & 2) ? "fast" : "slow",
                (((memory[0x1F0F] % 4) / 2) * 2) + 1
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase MUSICALGAMESPOS: // game-1 is $1F1E
        if (!force && t1 == memory[0x1F1E])
        {   return;
        }
        t1 = memory[0x1F1E];
        if (memory[0x1F1E] <= 7)
        {   strcpy(thestring, musicalgames[memory[0x1F1E]]);
        } else
        {   strcpy(thestring, "?");
        }
    acase PADDLEGAMESPOS: // game is $1FAD (in BCD format)
        if (!force && t1 == memory[0x1FAD])
        {   return;
        }
        t1 = memory[0x1FAD];
        if
        (   ( memory[0x1FAD]         <= 0x60)
         && ((memory[0x1FAD] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1FAD] & 0xF0) >> 4) * 10)
                +   (memory[0x1FAD] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s, %s difficulty",
                (val >= 41 && val <= 50) ? "1 player" : "2 players",
                olympics1[val / 5],
                olympics2[val % 5]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase PINBALLAPOS: // game-1 is $1F50
    case PINBALLBPOS:
        if (!force && t1 == memory[0x1F50])
        {   return;
        }
        t1 = memory[0x1F50];
        if (memory[0x1F50] <= 7)
        {   sprintf
            (   thestring,
                "%s flippers, %s, %s",
                (memory[0x1F50] & 0x04) ? "Double"    : "Single",
                (memory[0x1F50] & 0x02) ? "fast"      : "slow",
                (memory[0x1F50] & 0x01) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase PLANETDEFENDERPOS: // game is $1F50 (in BCD format)
        if (!force && t1 == memory[0x1F50])
        {   return;
        }
        t1 = memory[0x1F50];
        if
        (   ( memory[0x1F50]         <= 0x16)
         && ((memory[0x1F50] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1F50] & 0xF0) >> 4) * 10)
                +   (memory[0x1F50] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s msls, firing rate %d, %s cruise msls, %s trgt ctrl",
                planetdefender[val / 4],
                (val / 4) + 1,
                (val & 2) ? "smart" : "dumb",
                (val & 1) ? "fast"  : "slow"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase SHOOTOUTPOS: // game-1 is $1F1E
        if (!force && t1 == memory[0x1F1E])
        {   return;
        }
        t1 = memory[0x1F1E];
        if (memory[0x1F1E] <= 23)
        {   sprintf
            (   thestring,
                "%s shots, can%s run after firing, %sdestructable %s",
                shootout[memory[0x1F1E] / 8],
                (memory[0x1F1E] & 4) ? ""      : "not",
                (memory[0x1F1E] & 2) ? ""      : "in",
                (memory[0x1F1E] & 1) ? "coach" : "cactus"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase SPACEWARPOS: // game is (($1F67-1)*2)+1+$1F68
        if (!force && t1 == memory[0x1F67] && t2 == memory[0x1F68])
        {   return;
        }
        t1 = memory[0x1F67];
        t2 = memory[0x1F68];
        if
        (   memory[0x1F67] >= 1
         && memory[0x1F67] <= 4
         && memory[0x1F68] <= 1
        )
        {   val = ((memory[0x1F67] - 1) * 2) + memory[0x1F68];
            sprintf
            (   thestring,
                "%s, %s, %s",
                spacewar[val / 2],
                (val <= 1) ? "1 player" : "2 players",
                (val &  1) ? "fast"     : "slow"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase SUPERINVPOS: // game is $1F6B (in BCD format)
        if (!force && t1 == memory[0x1F6B])
        {   return;
        }
        t1 = memory[0x1F6B];
        if
        (   ( memory[0x1F6B]         <= 0x15)
         && ((memory[0x1F6B] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1F6B] & 0xF0) >> 4) * 10)
                +   (memory[0x1F6B] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s scoring, %s, %s, %s",
                (val <= 11) ? "High"    : "Low",
                (val <=  5) ? "slow"    : "fast",
                superinvaders[val],
                (val &   1) ? "2 plyrs" : "1 plyr"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase SUPERKNOCKOUTPOS: // game-1 is $1F5A
        if (!force && t1 == memory[0x1F5A])
        {   return;
        }
        t1 = memory[0x1F5A];
        if (memory[0x1F5A] <= 127)
        {   sprintf
            (   thestring,
                "%d bls, %s w-out, %s obstcls, %s inv wl, %s ctch-it, %s pk-brk, %s",
                (memory[0x1F5A] & 0x40) ? 10        : 5,
                (memory[0x1F5A] & 0x20) ? "has"     : "lks",
                (memory[0x1F5A] & 0x10) ? "has"     : "lks",
                (memory[0x1F5A] & 0x08) ? "has"     : "lks",
                (memory[0x1F5A] & 0x04) ? "has"     : "lks",
                (memory[0x1F5A] & 0x02) ? "has"     : "lks",
                (memory[0x1F5A] & 0x01) ? "2 plyrs" : "1 plyr"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase SUPERMAZEPOS: // game-1 is $1F0F
        if (!force && t1 == memory[0x1F0F])
        {   return;
        }
        t1 = memory[0x1F0F];
        if (memory[0x1F0F] <= 23)
        {   sprintf
            (   thestring,
                "%s, %s, %s",
                supermaze[memory[0x1F0F] / 4],
                (memory[0x1F0F] & 2) ? "fast"      : "slow",
                (memory[0x1F0F] & 1) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase MEMORY1POS: // game is $1F1F (in BCD format)
        if (!force && t1 == memory[0x1F1F])
        {   return;
        }
        t1 = memory[0x1F1F];
        if
        (   ( memory[0x1F1F]         <= 0x16)
         && ((memory[0x1F1F] & 0x0F) <= 0x09)
        )
        {   val = (((memory[0x1F1F] & 0xF0) >> 4) * 10)
                +   (memory[0x1F1F] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s flag position, %d squares, %s",
                treasurehunt[val / 4],
                (val & 4) ? "variable"  : "fixed",
                (val & 2) ? 56          : 30,
                (val & 1) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase TESTCARTPOS: // stage-1 is $1F50
        if (!force && t1 == memory[0x1F50])
        {   return;
        }
        t1 = memory[0x1F50];
        if (memory[0x1F50] <= 14)
        {   strcpy(thestring, testcart[memory[0x1F50]]);
        } else
        {   strcpy(thestring, "?");
        }
    acase WINTERSPORTSPOS: // game-1 is $1F6B
        if (!force && t1 == memory[0x1F6B])
        {   return;
        }
        t1 = memory[0x1F6B];
        if (memory[0x1F6B] <= 7)
        {   strcpy(thestring, wintersports[memory[0x1F6B]]);
        } else
        {   strcpy(thestring, "?");
        }
    acase I_MATH1POS: // players and digits (and rows) are $1FAD, difficulty and operations and rows are $1FAC
    case E_MATH1POS:
        if (!force && t1 == memory[0x1FAD] && t2 == memory[0x1FAC])
        {   return;
        }
        t1 = memory[0x1FAD];
        t2 = memory[0x1FAC];
        sprintf
        (   thestring,
            "%s, ",
            (memory[0x1FAD] & 0x80) ? "2 players" : "1 player"
        );
        if
        (   (memory[0x1FAC] >=  4 && memory[0x1FAC] <=  5)
         || (memory[0x1FAC] >=  8 && memory[0x1FAC] <= 11)
         || (memory[0x1FAC] >= 16 && memory[0x1FAC] <= 23)
        )
        {   strcat(thestring, "easy, ");
        } elif
        (   (memory[0x1FAC] >=  6 && memory[0x1FAC] <=  7)
         || (memory[0x1FAC] >= 12 && memory[0x1FAC] <= 15)
         || (memory[0x1FAC] >= 24 && memory[0x1FAC] <= 31)
        )
        {   strcat(thestring, "hard, ");
        } else
        {   strcat(thestring, "?, ");
        }
        switch (memory[0x1FAD] & 0x7F) // 'Cl' key
        {
        case  0x23: case 0x2B: case 0x33: digits =   "1"; //   1+  1+  1+  1,   1+  1+  1,   1+  1
        acase 0x22: case 0x2A: case 0x32: digits =  "22"; //  22+ 22+ 22+ 22,  22+ 22+ 22,  22+ 22
        acase 0x21: case 0x29: case 0x31: digits = "333"; // 333+333+333+333, 333+333+333, 333+333
        adefault:                         digits =   "?";
        }
        switch (memory[0x1FAC]) // '0' key
        {
        case   4: case  6: sprintf(ENDOF(thestring), "%s+%s"      , digits, digits);
        acase  5: case  7: sprintf(ENDOF(thestring), "%s-%s"      , digits, digits);
        acase  8: case 12: sprintf(ENDOF(thestring), "%s+%s+%s"   , digits, digits, digits);
        acase  9: case 13: sprintf(ENDOF(thestring), "%s+%s-%s"   , digits, digits, digits);
        acase 10: case 14: sprintf(ENDOF(thestring), "%s-%s+%s"   , digits, digits, digits);
        acase 11: case 15: sprintf(ENDOF(thestring), "%s-%s-%s"   , digits, digits, digits);
        acase 16: case 24: sprintf(ENDOF(thestring), "%s+%s+%s+%s", digits, digits, digits, digits);
        acase 17: case 25: sprintf(ENDOF(thestring), "%s+%s+%s-%s", digits, digits, digits, digits);
        acase 18: case 26: sprintf(ENDOF(thestring), "%s+%s-%s+%s", digits, digits, digits, digits);
        acase 19: case 27: sprintf(ENDOF(thestring), "%s+%s-%s-%s", digits, digits, digits, digits);
        acase 20: case 28: sprintf(ENDOF(thestring), "%s-%s+%s+%s", digits, digits, digits, digits);
        acase 21: case 29: sprintf(ENDOF(thestring), "%s-%s+%s-%s", digits, digits, digits, digits);
        acase 22: case 30: sprintf(ENDOF(thestring), "%s-%s-%s+%s", digits, digits, digits, digits);
        acase 23: case 31: sprintf(ENDOF(thestring), "%s-%s-%s-%s", digits, digits, digits, digits);
        adefault:          strcat(thestring, "?");
        }
    acase I_MATH2POS:
        if (!force && t1 == memory[0x1FAD] && t2 == memory[0x1FAC])
        {   return;
        }
        t1 = memory[0x1FAD];
        t2 = memory[0x1FAC];
        sprintf
        (   thestring,
            "%s, ",
            (memory[0x1FAD] & 0x80) ? "2 players" : "1 player"
        );
        switch ((memory[0x1FAC] * 256) + (memory[0x1FAD] & 0x7F))
        {
        case  0x0431: strcat(thestring, "333*333");
        acase 0x0432: strcat(thestring, "22*22");
        acase 0x0433: strcat(thestring, "1*1");
        acase 0x0531: strcat(thestring, "333/333");
        acase 0x0532: strcat(thestring, "333/22");
        acase 0x0533: strcat(thestring, "22/1");
        acase 0x0629: strcat(thestring, "333+333*333");
        acase 0x062A: strcat(thestring, "22+22*22");
        acase 0x062B: strcat(thestring, "1+1*1");
        acase 0x0729: strcat(thestring, "333-333*333");
        acase 0x072A: strcat(thestring, "22-22*22");
        acase 0x072B: strcat(thestring, "1-1*1");
        acase 0x0829: strcat(thestring, "333*333+333");
        acase 0x082A: strcat(thestring, "22*22+22");
        acase 0x082B: strcat(thestring, "1*1+1");
        acase 0x0929: strcat(thestring, "333*333-333");
        acase 0x092A: strcat(thestring, "22*22-22");
        acase 0x092B: strcat(thestring, "1*1-1");
        acase 0x0A29: strcat(thestring, "333/333+333");
        acase 0x0A2A: strcat(thestring, "333/22+22");
        acase 0x0A2B: strcat(thestring, "22/1+1");
        acase 0x0B29: strcat(thestring, "333/333-333");
        acase 0x0B2A: strcat(thestring, "333/22-22");
        acase 0x0B2B: strcat(thestring, "22/1-1");
        acase 0x0C29: strcat(thestring, "333/333*333");
        acase 0x0C2A: strcat(thestring, "333/22*22");
        acase 0x0C2B: strcat(thestring, "22/1*1");
        acase 0x0D21: strcat(thestring, "333*333+333+333");
        acase 0x0D22: strcat(thestring, "22*22+22+22");
        acase 0x0D23: strcat(thestring, "1*1+1+1");
        acase 0x0E21: strcat(thestring, "333*333+333-333");
        acase 0x0E22: strcat(thestring, "22*22+22-22");
        acase 0x0E23: strcat(thestring, "1*1+1-1");
        acase 0x0F21: strcat(thestring, "333*333-333-333");
        acase 0x0F22: strcat(thestring, "22*22-22-22");
        acase 0x0F23: strcat(thestring, "1*1-1-1");
        acase 0x1021: strcat(thestring, "333/333+333+333");
        acase 0x1022: strcat(thestring, "333/22+22+22");
        acase 0x1023: strcat(thestring, "22/1+1+1");
        acase 0x1121: strcat(thestring, "333/333+333-333");
        acase 0x1122: strcat(thestring, "333/22+22-22");
        acase 0x1123: strcat(thestring, "22/1+1-1");
        acase 0x1221: strcat(thestring, "333/333+333*333");
        acase 0x1222: strcat(thestring, "333/22+22*22");
        acase 0x1223: strcat(thestring, "22/1+1*1");
        acase 0x1321: strcat(thestring, "333/333-333+333");
        acase 0x1322: strcat(thestring, "333/22-22+22");
        acase 0x1323: strcat(thestring, "22/1-1+1");
        acase 0x1421: strcat(thestring, "333/333-333*333");
        acase 0x1422: strcat(thestring, "333/22-22*22");
        acase 0x1423: strcat(thestring, "22/1-1*1");
        adefault:     strcat(thestring, "?");
        }
    acase SHOOTGALPOS: // game is $1F5C (in BCD format)
        if (!force && t1 == memory[0x1F5C])
        {   return;
        }
        t1 = memory[0x1F5C];
        if
        (    memory[0x1F5C]         <= 0x32
         && (memory[0x1F5C] & 0x0F) <= 0x09
        )
        {   val = (((memory[0x1F5C] & 0xF0) >> 4) * 10)
                +   (memory[0x1F5C] & 0x0F      )
                - 1;
            sprintf
            (   thestring,
                "%s, %s, %s fish, %d targets, %s",
                hunting1[ val / 8],
                shootgal[(val % 8) / 2],
                (val % 8 <= 1) ? "no" : ((val <= 7) ? "right" : "lt+rt"),
                (val % 8 <= 1) ? 8    : 16,
                (val % 2     ) ? "2 players" : "1 player"
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase BACKGAMMONPOS: // game is $1004 ("1".."3" are $01..$03, "4" is $00)
        if (!force && t1 == memory[0x1004])
        {   return;
        }
        t1 = memory[0x1004];
        if (memory[0x1004] <= 3)
        {   strcpy(thestring, backgammon[memory[0x1004]]);
        } else
        {   strcpy(thestring, "?");
        }
    acase I_CAPTUREPOS: // game is $1F6D ("01".."93" are $00..$1D)
        if (!force && t1 == memory[0x1F6D])
        {   return;
        }
        t1 = memory[0x1F6D];
        if (memory[0x1F6D] <= 0x1D)
        {   sprintf
            (   thestring,
                "%s time, %d advantage(s), %s",
                (memory[0x1F6D] <= 14) ? "Unlimited" : "Limited",
                (memory[0x1F6D] % 15) / 3,
                i_capture[memory[0x1F6D] % 3]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase CHESS1POS: // intelligence is high nybble of $13D1, game is high nybble of $13D2
        if (!force && t1 == memory[0x13D1] && t2 == memory[0x13D2])
        {   return;
        }
        t1 = memory[0x13D1];
        t2 = memory[0x13D2];
        if
        (   (memory[0x13D1] & 0xF0) >= 0x10
         && (memory[0x13D1] & 0xF0) <= 0x60
         && (memory[0x13D2] & 0xF0) >= 0x10
         && (memory[0x13D2] & 0xF0) <= 0x40
        )
        {   sprintf
            (   thestring,
                "Intelligence of %d, %s mode",
                       (memory[0x13D1] & 0xF0) >> 4,
                chess[((memory[0x13D2] & 0xF0) >> 4) - 1]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase CHESS2POS: // intelligence-1 is low nybble of $1B92, game is high nybble of $1B93
        if (!force && t1 == memory[0x1B92] && t2 == memory[0x1B93])
        {   return;
        }
        t1 = memory[0x1B92];
        t2 = memory[0x1B93];
        if
        (   (memory[0x1B92] & 0x0F) <= 0x08
         && (memory[0x1B93] & 0xF0) >= 0x10
         && (memory[0x1B93] & 0xF0) <= 0x40
        )
        {   sprintf
            (   thestring,
                "Intelligence of %d, %s mode",
                        (memory[0x1B92] & 0x0F)       + 1,
                chess[((memory[0x1B93] & 0xF0) >> 4) - 1]
            );
        } else
        {   strcpy(thestring, "?");
        }
    acase I_HORSERACINGPOS: // game is $1F65 ("1".."16" are $C1..$D0)
    case HIPPODROMEPOS:
        if (!force && t1 == memory[0x1F65])
        {   return;
        }
        t1 = memory[0x1F65];
        if (memory[0x1F65] >= 0xC1 && memory[0x1F65] <= 0xD0)
        {   sprintf
            (   thestring,
                "%s move, %s, %s",
                 (memory[0x1F65] <= 0xC8)      ? "Horses"   : "Obstacles",
                horseracing[((memory[0x1F65] - 0xC1) % 8) / 2],
                ((memory[0x1F65] -  0xC1) & 1) ? "1 player" : "2 players"
            );
        } else
        {   strcpy(thestring, "?");
        }
    adefault:
        if (!force)
        {   return;
        }
        strcpy(thestring, "-");
    }

    // zprintf(TEXTPEN_VERBOSE, "Variant text length is %d.\n", strlen(thestring));
    st_set2(SUBWINDOW_GAMEINFO, IDC_AUTOSENSE9, thestring);
}

EXPORT void make_overlaytip(int i, STRPTR stringptr)
{   int extrakey;

    if (i == 36 || i == 37)
    {   i = 0;
    } elif (i == 38 || i == 39)
    {   i = 1;
    }

    if   (keyhelp[i].seq == key1) extrakey = keytable[GUESTKEY_1ST].keypads[keyhelp[i].player];
    elif (keyhelp[i].seq == key2) extrakey = keytable[GUESTKEY_2ND].keypads[keyhelp[i].player];
    elif (keyhelp[i].seq == key3) extrakey = keytable[GUESTKEY_3RD].keypads[keyhelp[i].player];
    elif (keyhelp[i].seq == key4) extrakey = keytable[GUESTKEY_4TH].keypads[keyhelp[i].player];
    else                          extrakey = -1;

    if (extrakey == -1)
    {   sprintf
        (   stringptr,
            LLL(
                MSG_OVERLAYTIP1,
                "Overlay: %s\n"     \
                "Guest key: %s\n"   \
                "Host key: %s"
            ),
            overlays[whichoverlay][i],
            overlays[memmapinfo[memmap].overlay][i],
            keyname[keytable[keyhelp[i].seq].keypads[keyhelp[i].player]].name
        );
    } else
    {   sprintf
        (   stringptr,
            LLL(
                MSG_OVERLAYTIP2,
                "Overlay: %s\n"     \
                "Guest key: %s\n"   \
                "Host keys: %s, %s"
            ),
            overlays[whichoverlay][i],
            overlays[memmapinfo[memmap].overlay][i],
            keyname[keytable[keyhelp[i].seq].keypads[keyhelp[i].player]].name,
            keyname[extrakey].name
        );
}   }

EXPORT void make_overlayspecialtip(int left, int right, int id, STRPTR stringptr)
{   sprintf
    (   stringptr,
        LLL
        (   MSG_OVERLAYTIP3,
            "Guest key: %s\n\n"     \
            "Left player:\n"        \
            "Overlay: %s\n"         \
            "Host keys: %s, %s\n\n" \
            "Right player:\n"       \
            "Overlay: %s\n"         \
            "Host keys: %s, %s"
        ),
        overlays[memmapinfo[memmap].overlay][left],
        overlays[whichoverlay][left],
        keyname[keytable[keyhelp[left].seq].keypads[keyhelp[left].player]].name,
        keyname[keytable[id].keypads[0]].name,
        overlays[whichoverlay][right],
        keyname[keytable[keyhelp[right].seq].keypads[keyhelp[right].player]].name,
        keyname[keytable[id].keypads[1]].name
    );
}

EXPORT void keynames_from_overlay(void)
{   int i;

    for (i = 0; i < 32; i++)
    {   machines[machine].keynames[keyhelp[i].player][keyhelp[i].seq] = overlays[whichoverlay][i];
    }

    for (i = 0; i < 2; i++)
    {   machines[machine].keynames[i][GUESTKEY_1ST ] = LLL(MSG_1ST      , "1st" );
        machines[machine].keynames[i][GUESTKEY_UP  ] = LLL(MSG_KEY_UP   , "Up"  );
        machines[machine].keynames[i][GUESTKEY_DN  ] = LLL(MSG_KEY_DN   , "Dn"  );
        machines[machine].keynames[i][GUESTKEY_LT  ] = LLL(MSG_KEY_LT   , "Lt"  );
        machines[machine].keynames[i][GUESTKEY_RT  ] = LLL(MSG_KEY_RT   , "Rt"  );
        machines[machine].keynames[i][GUESTKEY_2ND ] = LLL(MSG_2ND      , "2nd" );
        machines[machine].keynames[i][GUESTKEY_3RD ] = LLL(MSG_3RD      , "3rd" );
        machines[machine].keynames[i][GUESTKEY_4TH ] = LLL(MSG_4TH      , "4th" );
        machines[machine].keynames[i][GUESTKEY_UPLT] = LLL(MSG_UPLEFT   , "UpLt");
        machines[machine].keynames[i][GUESTKEY_UPRT] = LLL(MSG_UPRIGHT  , "UpRt");
        machines[machine].keynames[i][GUESTKEY_DNLT] = LLL(MSG_DOWNLEFT , "DnLt");
        machines[machine].keynames[i][GUESTKEY_DNRT] = LLL(MSG_DOWNRIGHT, "DnRt");
}   }

EXPORT void update_hostkybd(void)
{   int   i, j, k,
          matches;
    ULONG finalswapped,
          maybeswapped;
    TEXT  tempstring[128 + 5 + 1];

    if (machines[machine].joystick)
    {   maybeswapped = swapped ? 1 : 0;
    } else
    {   maybeswapped = 0;
    }

    switch (viewkybdas)
    {
    case 0: // guest
    case 2: // overlays
        if (ISQWERTY)
        {   for (i = 0; i < SCANCODES; i++)
            {   if (keyname[i].gadget != -1)
                {   matches = 0;
                    if (i != SCAN_P && i != SCAN_TAB && (keyname[i].reserved || i == SCAN_LSHIFT || i == SCAN_RSHIFT))
                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, keyname[i].name);
                        matches = 1;
                    } elif (keyname[i].unshifted[keymap] == NC)
                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "");
                        // matches = 0;
                    } else
                    {   if (machine == TYPERIGHT)
                        {   if (keyname[i].tr_unshifted == NC)
                            {   setkybdtextandtips(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "", "");
                                matches = 0;
                            } else
                            {   sprintf
                                (   (char*) tempstring,
                                    LLL(
                                        MSG_QWERTYTOOLTIP,
                                        "Unshifted: %s\n" \
                                        "Shifted/Caps Lock: %s"
                                    ),
                                    asciiname_long[(keymap == KEYMAP_HOST) ?   keyname[i].unshifted[KEYMAP_HOST]
                                                                           :   keyname[i].tr_unshifted],
                                    asciiname_long[(keymap == KEYMAP_HOST) ? ((keyname[i].shifted[KEYMAP_HOST] == '^') ? '-' : keyname[i].shifted[KEYMAP_HOST])
                                                                           :   keyname[i].tr_shifted]
                                );
                                setkybdtextandtips(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, (STRPTR) asciiname_short[(keymap == KEYMAP_HOST) ? keyname[i].unshifted[KEYMAP_HOST] : keyname[i].tr_unshifted], (STRPTR) tempstring);
                                matches = 1;
                        }   }
                        else
                        {   j = scan_to_scan(i);
                            sprintf
                            (   (char*) tempstring,
                                LLL(
                                    MSG_QWERTYTOOLTIP,
                                    "Unshifted: %s\n" \
                                    "Caps Lock: %s\n" \
                                    "Shifted: %s\n" \
                                    "Ctrl: %s\n" \
                                    "Ctrl+Shift: %s"
                                ),
                                asciiname_long[keyname[i].unshifted[keymap]],
                                asciiname_long[keyname[i].capslock[keymap]],
                                asciiname_long[specialshift(keyname[i].shifted[keymap])],
                                asciiname_long[keyname[i].ctrl],
                                asciiname_long[keyname[i].ctrlshift]
                            );
                            setkybdtextandtips(j, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, (STRPTR) asciiname_short[keyname[j].unshifted[keymap]], (STRPTR) tempstring);
                            // matches = 1;
                    }   }
                    if (machine == TYPERIGHT)
                    {   k = -1;
                        for (j = 0; j < 4; j++)
                        {   if (console[j] == i)
                            {   k = j;
                                matches++;
                        }   }
                        if (k != -1)
                        {   if (matches >= 2)
                            {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
                            } else
                            {   // assert(matches == 1);
                                setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].consolekeyname[k]);
        }   }   }   }   }   }
        else
        {   for (i = 0; i < SCANCODES; i++)
            {   if (keyname[i].gadget != -1)
                {   matches = 0;
                    for (j = 0; j < 2; j++)
                    {   for (k = 0; k < NUMKEYS; k++)
                        {   if (keytable[k].keypads[j] == i && memmapinfo[memmap].keyused[k])
                            {   matches++;
                    }   }   }
                    for (j = 0; j < 4; j++)
                    {   if (console[j] == i && machine != SELBST)
                        {   matches++;
                    }   }

                    if (matches == 0)
                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, keyname[i].reserved ? keyname[i].name : (STRPTR) "");
                    } elif (matches == 1)
                    {   for (j = 0; j < NUMKEYS; j++)
                        {   if ((keytable[j].keypads[0] == i || keytable[j].keypads[1] == i) && memmapinfo[memmap].keyused[j]) // if either the p1 or p2 version of this guest key is assigned to this host key
                            {   if (keytable[j].keypads[0] == i)
                                {   finalswapped = maybeswapped ? 1 : 0;
                                } else
                                {   // assert(keytable[j].keypads[1] == i);
                                    finalswapped = maybeswapped ? 0 : 1;
                                }
                                switch (j)
                                {
                                case GUESTKEY_1ST:
                                    if (viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][key1]);
                                    } else
                                    {   // assert(viewkybdas == 2);
                                        setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, overlays[whichoverlay][keytable[key1].overlay[finalswapped]]);
                                    }
                                acase GUESTKEY_2ND:
                                    if (viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][key2]);
                                    } else
                                    {   // assert(viewkybdas == 2);
                                        setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, overlays[whichoverlay][keytable[key2].overlay[finalswapped]]);
                                    }
                                acase GUESTKEY_3RD:
                                    if (viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][key3]);
                                    } else
                                    {   // assert(viewkybdas == 2);
                                        setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, overlays[whichoverlay][keytable[key3].overlay[finalswapped]]);
                                    }
                                acase GUESTKEY_4TH:
                                    if (viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][key4]);
                                    } else
                                    {   // assert(viewkybdas == 2);
                                        setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, overlays[whichoverlay][keytable[key4].overlay[finalswapped]]);
                                    }
                                adefault:
                                    if     (j == GUESTKEY_UP && whichgame != -1 && known[whichgame].paddleup    != -1 && viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][known[whichgame].paddleup   ]);
                                    } elif (j == GUESTKEY_DN && whichgame != -1 && known[whichgame].paddledown  != -1 && viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][known[whichgame].paddledown ]);
                                    } elif (j == GUESTKEY_LT && whichgame != -1 && known[whichgame].paddleleft  != -1 && viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][known[whichgame].paddleleft ]);
                                    } elif (j == GUESTKEY_RT && whichgame != -1 && known[whichgame].paddleright != -1 && viewkybdas == 0)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][known[whichgame].paddleright]);
                                    }
                                    /* elif (j == GUESTKEY_UPLT && paddleup != -1 && paddleleft != -1)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
                                    } elif (j == GUESTKEY_UPRT && paddleup != -1 && paddleright != -1)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
                                    } elif (j == GUESTKEY_DNLT && paddledown != -1 && paddleleft != -1)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
                                    } elif (j == GUESTKEY_DNRT && paddledown != -1 && paddleright != -1)
                                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
                                    } */ else
                                    {   if (viewkybdas == 0 || keytable[j].overlay[finalswapped] == -1)
                                        {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].keynames[finalswapped][j]);
                                        } else
                                        {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, overlays[whichoverlay][keytable[j].overlay[finalswapped]]);
                                    }   }
                                    break; // for speed
                        }   }   }

                        for (j = 0; j < 4; j++)
                        {   if (console[j] == i)
                            {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, machines[machine].consolekeyname[j]);
                                break; // for speed
                    }   }   }
                    elif (matches >= 2)
                    {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, "#");
        }   }   }   }
    acase 1: // host
        for (i = 0; i < SCANCODES; i++)
        {   j = scan_to_scan(i);
            if (keyname[i].gadget != -1)
            {   setkybdtext(i, subwin[SUBWINDOW_HOSTKYBD].hwnd, keyname[i].gadget, keyname[j].name);
    }   }   }

#ifdef AMIGA
    updatekeycolours(subwin[SUBWINDOW_HOSTKYBD].hwnd);
#endif
}

EXPORT void changeconsolekeynames(void)
{   machines[ARCADIA   ].consolekeyname[0] = LLL(MSG_START,    "START");
    machines[INTERTON  ].consolekeyname[0] = LLL(MSG_START,    "START");
    machines[ELEKTOR   ].consolekeyname[0] = LLL(MSG_START,    "START");
    machines[INSTRUCTOR].consolekeyname[0] = LLL(MSG_SENS,     "SENS");
    machines[ZACCARIA  ].consolekeyname[0] = LLL(MSG_P1,       "1UP");
    machines[MALZAK    ].consolekeyname[0] = LLL(MSG_P1,       "1UP");
    machines[PONG      ].consolekeyname[0] = LLL(MSG_START,    "START");

 // machines[ARCADIA   ].consolekeyname[1] = "A";
    machines[INTERTON  ].consolekeyname[1] = LLL(MSG_SELECT,   "SELECT");
 // machines[ELEKTOR   ].consolekeyname[1] = "UC";
 // machines[INSTRUCTOR].consolekeyname[1] = "INT";
    machines[ZACCARIA  ].consolekeyname[1] = LLL(MSG_P2,       "2UP");
    machines[MALZAK    ].consolekeyname[1] = LLL(MSG_P2,       "2UP");
    machines[PONG      ].consolekeyname[1] = LLL(MSG_GAME2,    "Game");

 // machines[ARCADIA   ].consolekeyname[2] = "B";
 // machines[INTERTON  ].consolekeyname[2] = "-";
 // machines[ELEKTOR   ].consolekeyname[2] = "LC";
 // machines[INSTRUCTOR].consolekeyname[2] = "MON";
    machines[ZACCARIA  ].consolekeyname[2] = LLL(MSG_COIN_A,   "Coin A");
    machines[MALZAK    ].consolekeyname[2] = LLL(MSG_COIN_A,   "Coin A");
    machines[PONG      ].consolekeyname[2] = LLL(MSG_SERVE2,   "Serve");

 // machines[ARCADIA   ].consolekeyname[3] = "-";
 // machines[INTERTON  ].consolekeyname[3] = "-";
    machines[ELEKTOR   ].consolekeyname[3] = LLL(MSG_RESET,    "RESET");
    machines[INSTRUCTOR].consolekeyname[3] = LLL(MSG_RST,      "RST");
    machines[ZACCARIA  ].consolekeyname[3] = LLL(MSG_COIN_B,   "Coin B");
    machines[MALZAK    ].consolekeyname[3] = LLL(MSG_SWITCH2,  "Test switch");
    machines[PONG      ].consolekeyname[3] = LLL(MSG_BATSIZE2, "Bat size");
}

EXPORT void update_hostpads(void)
{   FAST int localmouse,
             localwhose[2];

    if (!subwin[SUBWINDOW_HOSTPADS].hwnd)
    {   return;
    }

    // For anything assigned to both players we currently show player 1's key names and overlays
    localwhose[0] = (whose[0]   == 2) ? 0 : whose[0];
    localwhose[1] = (whose[1]   == 2) ? 0 : whose[1];
    localmouse    = (whosemouse == 2) ? 0 : whosemouse;

    switch (viewpadsas)
    {
    case 0: // guest
    case 2: // overlays
#ifdef WIN32
        setpadtext(IDC_PADS_LT_AUP2, "");
        setpadtext(IDC_PADS_LT_ADN2, "");
        setpadtext(IDC_PADS_LT_ALT2, "");
        setpadtext(IDC_PADS_LT_ART2, "");
#endif

        if (whose[0] == 3)
        {   setpadtext(IDC_PADS_LT_DUP, "");
            setpadtext(IDC_PADS_LT_DDN, "");
            setpadtext(IDC_PADS_LT_DLT, "");
            setpadtext(IDC_PADS_LT_DRT, "");
#ifdef WIN32
            setpadtext(IDC_PADS_LT_A,   "");
            setpadtext(IDC_PADS_LT_B  , "");
            setpadtext(IDC_PADS_LT_1  , "");
            setpadtext(IDC_PADS_LT_2  , "");
            setpadtext(IDC_PADS_LT_3  , "");
            setpadtext(IDC_PADS_LT_4  , "");
            setpadtext(IDC_PADS_LT_5  , "");
            setpadtext(IDC_PADS_LT_6  , "");
            setpadtext(IDC_PADS_LT_7  , "");
            setpadtext(IDC_PADS_LT_8  , "");
            setpadtext(IDC_PADS_LT_11 , "");
            setpadtext(IDC_PADS_LT_12 , "");
            setpadtext(IDC_PADS_LT_AUP, "");
            setpadtext(IDC_PADS_LT_ADN, "");
            setpadtext(IDC_PADS_LT_ALT, "");
            setpadtext(IDC_PADS_LT_ART, "");
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_LT_START  , "");
            setpadtext(IDC_PADS_LT_REVERSE, "");
            setpadtext(IDC_PADS_LT_FORWARD, "");
            setpadtext(IDC_PADS_LT_RED    , "");
            setpadtext(IDC_PADS_LT_BLUE   , "");
            setpadtext(IDC_PADS_LT_GREEN  , "");
            setpadtext(IDC_PADS_LT_YELLOW , "");
#endif
        } else
        {
#ifdef WIN32
            setpadtext(IDC_PADS_LT_A  , machines[machine].consolekeyname[0]);
            setpadtext(IDC_PADS_LT_B  , "Reset");
            switch (button[localwhose[0]][4])
            {
            case  5: setpadtext(IDC_PADS_LT_5, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_LT_5, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_LT_5, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_LT_5, LLL(MSG_PAUSE   , "Pause"));
            }
            switch (button[localwhose[0]][5])
            {
            case  5: setpadtext(IDC_PADS_LT_6, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_LT_6, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_LT_6, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_LT_6, LLL(MSG_PAUSE   , "Pause"   ));
            }
            switch (button[localwhose[0]][6])
            {
            case  5: setpadtext(IDC_PADS_LT_7, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_LT_7, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_LT_7, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_LT_7, LLL(MSG_PAUSE   , "Pause"   ));
            }
            switch (button[localwhose[0]][7])
            {
            case  5: setpadtext(IDC_PADS_LT_8, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_LT_8, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_LT_8, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_LT_8, LLL(MSG_PAUSE   , "Pause"   ));
            }
#endif

            if (viewpadsas == 0 || whichoverlay == -1)
            {
#ifdef WIN32
                setpadtext(IDC_PADS_LT_1     , machines[machine].keynames[localwhose[0]][buttontranslate(0, 0)]);
                setpadtext(IDC_PADS_LT_2     , machines[machine].keynames[localwhose[0]][buttontranslate(0, 1)]);
                setpadtext(IDC_PADS_LT_3     , machines[machine].keynames[localwhose[0]][buttontranslate(0, 2)]);
                setpadtext(IDC_PADS_LT_4     , machines[machine].keynames[localwhose[0]][buttontranslate(0, 3)]);
                setpadtext(IDC_PADS_LT_11    , machines[machine].keynames[localwhose[0]][key1]);
                setpadtext(IDC_PADS_LT_12    , machines[machine].keynames[localwhose[0]][key1]);
#endif
#ifdef AMIGA
                setpadtext(IDC_PADS_LT_RED   , machines[machine].keynames[localwhose[0]][buttontranslate(0, 0)]);
                setpadtext(IDC_PADS_LT_BLUE  , machines[machine].keynames[localwhose[0]][buttontranslate(0, 1)]);
                setpadtext(IDC_PADS_LT_GREEN , machines[machine].keynames[localwhose[0]][buttontranslate(0, 2)]);
                setpadtext(IDC_PADS_LT_YELLOW, machines[machine].keynames[localwhose[0]][buttontranslate(0, 3)]);
#endif
            } else
            {
#ifdef WIN32
                setpadtext(IDC_PADS_LT_1     , overlays[whichoverlay][keytable[buttontranslate(0, 0)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_2     , overlays[whichoverlay][keytable[buttontranslate(0, 1)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_3     , overlays[whichoverlay][keytable[buttontranslate(0, 2)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_4     , overlays[whichoverlay][keytable[buttontranslate(0, 3)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_11    , overlays[whichoverlay][keytable[key1                 ].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_12    , overlays[whichoverlay][keytable[key1                 ].overlay[localwhose[0]]]);
#endif
#ifdef AMIGA
                setpadtext(IDC_PADS_LT_RED   , overlays[whichoverlay][keytable[buttontranslate(0, 0)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_BLUE  , overlays[whichoverlay][keytable[buttontranslate(0, 1)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_GREEN , overlays[whichoverlay][keytable[buttontranslate(0, 2)].overlay[localwhose[0]]]);
                setpadtext(IDC_PADS_LT_YELLOW, overlays[whichoverlay][keytable[buttontranslate(0, 3)].overlay[localwhose[0]]]);
#endif
            }

#ifdef AMIGA
            setpadtext(IDC_PADS_LT_START  , machines[machine].consolekeyname[0]);
            setpadtext(IDC_PADS_LT_REVERSE, machines[machine].consolekeyname[1]);
            setpadtext(IDC_PADS_LT_FORWARD, machines[machine].consolekeyname[2]);
#endif

            if (whichgame == -1 || known[whichgame].paddleup == -1)
            {   setpadtext(IDC_PADS_LT_DUP, LLL(MSG_KEY_UP, "Up"));
#ifdef WIN32
                setpadtext(IDC_PADS_LT_AUP, LLL(MSG_KEY_UP, "Up"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_LT_DUP, machines[machine].keynames[localwhose[0]][known[whichgame].paddleup]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_AUP, machines[machine].keynames[localwhose[0]][known[whichgame].paddleup]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_LT_DUP, overlays[whichoverlay][keytable[known[whichgame].paddleup].overlay[localwhose[0]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_AUP, overlays[whichoverlay][keytable[known[whichgame].paddleup].overlay[localwhose[0]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddledown == -1)
            {   setpadtext(IDC_PADS_LT_DDN, LLL(MSG_KEY_DN, "Dn"));
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ADN, LLL(MSG_KEY_DN, "Dn"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_LT_DDN, machines[machine].keynames[localwhose[0]][known[whichgame].paddledown]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ADN, machines[machine].keynames[localwhose[0]][known[whichgame].paddledown]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_LT_DDN, overlays[whichoverlay][keytable[known[whichgame].paddledown].overlay[localwhose[0]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ADN, overlays[whichoverlay][keytable[known[whichgame].paddledown].overlay[localwhose[0]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddleleft == -1)
            {   setpadtext(IDC_PADS_LT_DLT, LLL(MSG_KEY_LT, "Lt"));
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ALT, LLL(MSG_KEY_LT, "Lt"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_LT_DLT, machines[machine].keynames[localwhose[0]][known[whichgame].paddleleft]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ALT, machines[machine].keynames[localwhose[0]][known[whichgame].paddleleft]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_LT_DLT, overlays[whichoverlay][keytable[known[whichgame].paddleleft].overlay[localwhose[0]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ALT, overlays[whichoverlay][keytable[known[whichgame].paddleleft].overlay[localwhose[0]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddleright == -1)
            {   setpadtext(IDC_PADS_LT_DRT, LLL(MSG_KEY_RT, "Rt"));
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ART, LLL(MSG_KEY_RT, "Rt"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_LT_DRT, machines[machine].keynames[localwhose[0]][known[whichgame].paddleright]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ART, machines[machine].keynames[localwhose[0]][known[whichgame].paddleright]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_LT_DRT, overlays[whichoverlay][keytable[known[whichgame].paddleright].overlay[localwhose[0]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_LT_ART, overlays[whichoverlay][keytable[known[whichgame].paddleright].overlay[localwhose[0]]]);
#endif
        }   }

        if (whosemouse == 3)
        {   setpadtext(IDC_PADS_LTMOUSE, "");
            setpadtext(IDC_PADS_MDMOUSE, "");
            setpadtext(IDC_PADS_RTMOUSE, LLL(MSG_RIGHT, "Right"));
        } elif (viewpadsas == 0) // guest
        {   setpadtext(IDC_PADS_LTMOUSE, machines[machine].keynames[localmouse][key1]);
            setpadtext(IDC_PADS_MDMOUSE, machines[machine].keynames[localmouse][key2]);
            if (guestrmb)
            {   setpadtext(IDC_PADS_RTMOUSE, machines[machine].keynames[localmouse][key3]);
            } else
            {   setpadtext(IDC_PADS_RTMOUSE, LLL(MSG_RIGHT, "Right"));
        }   }
        else
        {   // assert(viewpadsas == 2); // overlays
            setpadtext(IDC_PADS_LTMOUSE, overlays[whichoverlay][keytable[key1].overlay[localmouse]]);
            setpadtext(IDC_PADS_MDMOUSE, overlays[whichoverlay][keytable[key2].overlay[localmouse]]);
            if (guestrmb)
            {   setpadtext(IDC_PADS_RTMOUSE, overlays[whichoverlay][keytable[key3].overlay[localmouse]]);
            } else
            {   setpadtext(IDC_PADS_RTMOUSE, LLL(MSG_RIGHT, "Right"));
        }   }

#ifdef WIN32
        if (joys < 2)
        {   return;
        }
#endif

#ifdef WIN32
        setpadtext(IDC_PADS_RT_AUP2, "");
        setpadtext(IDC_PADS_RT_ADN2, "");
        setpadtext(IDC_PADS_RT_ALT2, "");
        setpadtext(IDC_PADS_RT_ART2, "");
#endif

        if (whose[1] == 3)
        {   setpadtext(IDC_PADS_RT_DUP, "");
            setpadtext(IDC_PADS_RT_DDN, "");
            setpadtext(IDC_PADS_RT_DLT, "");
            setpadtext(IDC_PADS_RT_DRT, "");
#ifdef WIN32
            setpadtext(IDC_PADS_RT_A,   "");
            setpadtext(IDC_PADS_RT_B  , "");
            setpadtext(IDC_PADS_RT_1  , "");
            setpadtext(IDC_PADS_RT_2  , "");
            setpadtext(IDC_PADS_RT_3  , "");
            setpadtext(IDC_PADS_RT_4  , "");
            setpadtext(IDC_PADS_RT_5  , "");
            setpadtext(IDC_PADS_RT_6  , "");
            setpadtext(IDC_PADS_RT_7  , "");
            setpadtext(IDC_PADS_RT_8  , "");
            setpadtext(IDC_PADS_RT_11 , "");
            setpadtext(IDC_PADS_RT_12 , "");
            setpadtext(IDC_PADS_RT_AUP, "");
            setpadtext(IDC_PADS_RT_ADN, "");
            setpadtext(IDC_PADS_RT_ALT, "");
            setpadtext(IDC_PADS_RT_ART, "");
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_RT_START  , "");
            setpadtext(IDC_PADS_RT_REVERSE, "");
            setpadtext(IDC_PADS_RT_FORWARD, "");
            setpadtext(IDC_PADS_RT_RED    , "");
            setpadtext(IDC_PADS_RT_BLUE   , "");
            setpadtext(IDC_PADS_RT_GREEN  , "");
            setpadtext(IDC_PADS_RT_YELLOW , "");
#endif
        } else
        {
#ifdef WIN32
            setpadtext(IDC_PADS_RT_A  , machines[machine].consolekeyname[0]);
            setpadtext(IDC_PADS_RT_B  , "Reset");
            switch (button[localwhose[1]][4])
            {
            case  5: setpadtext(IDC_PADS_RT_5, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_RT_5, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_RT_5, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_RT_5, LLL(MSG_PAUSE   , "Pause"));
            }
            switch (button[localwhose[1]][5])
            {
            case  5: setpadtext(IDC_PADS_RT_6, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_RT_6, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_RT_6, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_RT_6, LLL(MSG_PAUSE   , "Pause"   ));
            }
            switch (button[localwhose[1]][6])
            {
            case  5: setpadtext(IDC_PADS_RT_7, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_RT_7, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_RT_7, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_RT_7, LLL(MSG_PAUSE   , "Pause"   ));
            }
            switch (button[localwhose[1]][7])
            {
            case  5: setpadtext(IDC_PADS_RT_8, machines[machine].consolekeyname[1]); // joy A
            acase 6: setpadtext(IDC_PADS_RT_8, machines[machine].consolekeyname[2]); // joy B
            acase 7: setpadtext(IDC_PADS_RT_8, LLL(MSG_AUTOFIRE, "Autofire"));
            acase 8: setpadtext(IDC_PADS_RT_8, LLL(MSG_PAUSE   , "Pause"   ));
            }
#endif

            if (viewpadsas == 0 || whichoverlay == -1)
            {
#ifdef WIN32
                setpadtext(IDC_PADS_RT_1     , machines[machine].keynames[localwhose[1]][buttontranslate(1, 0)]);
                setpadtext(IDC_PADS_RT_2     , machines[machine].keynames[localwhose[1]][buttontranslate(1, 1)]);
                setpadtext(IDC_PADS_RT_3     , machines[machine].keynames[localwhose[1]][buttontranslate(1, 2)]);
                setpadtext(IDC_PADS_RT_4     , machines[machine].keynames[localwhose[1]][buttontranslate(1, 3)]);
                setpadtext(IDC_PADS_RT_11    , machines[machine].keynames[localwhose[1]][key1]);
                setpadtext(IDC_PADS_RT_12    , machines[machine].keynames[localwhose[1]][key1]);
#endif
#ifdef AMIGA
                setpadtext(IDC_PADS_RT_RED   , machines[machine].keynames[localwhose[1]][buttontranslate(1, 0)]);
                setpadtext(IDC_PADS_RT_BLUE  , machines[machine].keynames[localwhose[1]][buttontranslate(1, 1)]);
                setpadtext(IDC_PADS_RT_GREEN , machines[machine].keynames[localwhose[1]][buttontranslate(1, 2)]);
                setpadtext(IDC_PADS_RT_YELLOW, machines[machine].keynames[localwhose[1]][buttontranslate(1, 3)]);
#endif

            } else
            {
#ifdef WIN32
                setpadtext(IDC_PADS_RT_1     , overlays[whichoverlay][keytable[buttontranslate(1, 0)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_2     , overlays[whichoverlay][keytable[buttontranslate(1, 1)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_3     , overlays[whichoverlay][keytable[buttontranslate(1, 2)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_4     , overlays[whichoverlay][keytable[buttontranslate(1, 3)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_11    , overlays[whichoverlay][keytable[key1                 ].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_12    , overlays[whichoverlay][keytable[key1                 ].overlay[localwhose[1]]]);
#endif
#ifdef AMIGA
                setpadtext(IDC_PADS_RT_RED   , overlays[whichoverlay][keytable[buttontranslate(1, 0)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_BLUE  , overlays[whichoverlay][keytable[buttontranslate(1, 1)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_GREEN , overlays[whichoverlay][keytable[buttontranslate(1, 2)].overlay[localwhose[1]]]);
                setpadtext(IDC_PADS_RT_YELLOW, overlays[whichoverlay][keytable[buttontranslate(1, 3)].overlay[localwhose[1]]]);
#endif
            }

#ifdef AMIGA
            setpadtext(IDC_PADS_RT_START  , machines[machine].consolekeyname[0]);
            setpadtext(IDC_PADS_RT_REVERSE, machines[machine].consolekeyname[1]);
            setpadtext(IDC_PADS_RT_FORWARD, machines[machine].consolekeyname[2]);
#endif

            if (whichgame == -1 || known[whichgame].paddleup == -1)
            {   setpadtext(IDC_PADS_RT_DUP, LLL(MSG_KEY_UP, "Up"));
#ifdef WIN32
                setpadtext(IDC_PADS_RT_AUP, LLL(MSG_KEY_UP, "Up"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_RT_DUP, machines[machine].keynames[localwhose[1]][known[whichgame].paddleup]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_AUP, machines[machine].keynames[localwhose[1]][known[whichgame].paddleup]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_RT_DUP, overlays[whichoverlay][keytable[known[whichgame].paddleup].overlay[localwhose[1]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_AUP, overlays[whichoverlay][keytable[known[whichgame].paddleup].overlay[localwhose[1]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddledown == -1)
            {   setpadtext(IDC_PADS_RT_DDN, LLL(MSG_KEY_DN, "Dn"));
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ADN, LLL(MSG_KEY_DN, "Dn"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_RT_DDN, machines[machine].keynames[localwhose[1]][known[whichgame].paddledown]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ADN, machines[machine].keynames[localwhose[1]][known[whichgame].paddledown]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_RT_DDN, overlays[whichoverlay][keytable[known[whichgame].paddledown].overlay[localwhose[1]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ADN, overlays[whichoverlay][keytable[known[whichgame].paddledown].overlay[localwhose[1]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddleleft == -1)
            {   setpadtext(IDC_PADS_RT_DLT, LLL(MSG_KEY_LT, "Lt"));
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ALT, LLL(MSG_KEY_LT, "Lt"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_RT_DLT, machines[machine].keynames[localwhose[1]][known[whichgame].paddleleft]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ALT, machines[machine].keynames[localwhose[1]][known[whichgame].paddleleft]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_RT_DLT, overlays[whichoverlay][keytable[known[whichgame].paddleleft].overlay[localwhose[1]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ALT, overlays[whichoverlay][keytable[known[whichgame].paddleleft].overlay[localwhose[1]]]);
#endif
            }
            if (whichgame == -1 || known[whichgame].paddleright == -1)
            {   setpadtext(IDC_PADS_RT_DRT, LLL(MSG_KEY_RT, "Rt"));
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ART, LLL(MSG_KEY_RT, "Rt"));
#endif
            } elif (viewpadsas == 0) // guest
            {   setpadtext(IDC_PADS_RT_DRT, machines[machine].keynames[localwhose[1]][known[whichgame].paddleright]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ART, machines[machine].keynames[localwhose[1]][known[whichgame].paddleright]);
#endif
            } else
            {   // assert(viewpadsas == 2);
                setpadtext(IDC_PADS_RT_DRT, overlays[whichoverlay][keytable[known[whichgame].paddleright].overlay[localwhose[1]]]);
#ifdef WIN32
                setpadtext(IDC_PADS_RT_ART, overlays[whichoverlay][keytable[known[whichgame].paddleright].overlay[localwhose[1]]]);
#endif
        }   }
    acase 1: // host
        if (whosemouse == 3)
        {   setpadtext(IDC_PADS_LTMOUSE, "");
            setpadtext(IDC_PADS_MDMOUSE, "");
            setpadtext(IDC_PADS_RTMOUSE, LLL(MSG_RIGHT , "Right"));
        } else
        {   setpadtext(IDC_PADS_LTMOUSE, LLL(MSG_LEFT  , "Left"  ));
            setpadtext(IDC_PADS_MDMOUSE, LLL(MSG_MIDDLE, "Middle"));
            setpadtext(IDC_PADS_RTMOUSE, LLL(MSG_RIGHT , "Right" ));
        }

        if (whose[0] == 3)
        {   setpadtext(IDC_PADS_LT_DUP,  "");
            setpadtext(IDC_PADS_LT_DDN,  "");
            setpadtext(IDC_PADS_LT_DLT,  "");
            setpadtext(IDC_PADS_LT_DRT,  "");
#ifdef WIN32
            setpadtext(IDC_PADS_LT_A,    "");
            setpadtext(IDC_PADS_LT_B,    "");
            setpadtext(IDC_PADS_LT_1,    "");
            setpadtext(IDC_PADS_LT_2,    "");
            setpadtext(IDC_PADS_LT_3,    "");
            setpadtext(IDC_PADS_LT_4,    "");
            setpadtext(IDC_PADS_LT_5,    "");
            setpadtext(IDC_PADS_LT_6,    "");
            setpadtext(IDC_PADS_LT_7,    "");
            setpadtext(IDC_PADS_LT_8,    "");
            setpadtext(IDC_PADS_LT_11,   "");
            setpadtext(IDC_PADS_LT_12,   "");
            setpadtext(IDC_PADS_LT_AUP,  "");
            setpadtext(IDC_PADS_LT_ADN,  "");
            setpadtext(IDC_PADS_LT_ALT,  "");
            setpadtext(IDC_PADS_LT_ART,  "");
            setpadtext(IDC_PADS_LT_AUP2, "");
            setpadtext(IDC_PADS_LT_ADN2, "");
            setpadtext(IDC_PADS_LT_ALT2, "");
            setpadtext(IDC_PADS_LT_ART2, "");
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_LT_START  , "");
            setpadtext(IDC_PADS_LT_REVERSE, "");
            setpadtext(IDC_PADS_LT_FORWARD, "");
            setpadtext(IDC_PADS_LT_RED    , "");
            setpadtext(IDC_PADS_LT_BLUE   , "");
            setpadtext(IDC_PADS_LT_GREEN  , "");
            setpadtext(IDC_PADS_LT_YELLOW , "");
#endif
        } else
        {   setpadtext(IDC_PADS_LT_DUP,   LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_LT_DDN,   LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_LT_DLT,   LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_LT_DRT,   LLL(MSG_KEY_RT, "Rt"    ));
#ifdef WIN32
            setpadtext(IDC_PADS_LT_A,     LLL(MSG_START2, "Start" ));
            setpadtext(IDC_PADS_LT_B,     LLL(MSG_SELECT, "SELECT")); // would be better in mixed case in this instance
            setpadtext(IDC_PADS_LT_1,     "1");
            setpadtext(IDC_PADS_LT_2,     "2");
            setpadtext(IDC_PADS_LT_3,     "3");
            setpadtext(IDC_PADS_LT_4,     "4");
            setpadtext(IDC_PADS_LT_5,     "5");
            setpadtext(IDC_PADS_LT_6,     "6");
            setpadtext(IDC_PADS_LT_7,     "7");
            setpadtext(IDC_PADS_LT_8,     "8");
            setpadtext(IDC_PADS_LT_11,    "11");
            setpadtext(IDC_PADS_LT_12,    "12");
            setpadtext(IDC_PADS_LT_AUP,   LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_LT_ADN,   LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_LT_ALT,   LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_LT_ART,   LLL(MSG_KEY_RT, "Rt"    ));
            setpadtext(IDC_PADS_LT_AUP2,  LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_LT_ADN2,  LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_LT_ALT2,  LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_LT_ART2,  LLL(MSG_KEY_RT, "Rt"    ));
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_LT_START, LLL(MSG_START2, "Start" ));
            if (viewpadsas2 == 0) // CD³²
            {   setpadtext(IDC_PADS_LT_REVERSE, LLL(MSG_REVERSE       , "Reverse"));
                setpadtext(IDC_PADS_LT_FORWARD, LLL(MSG_FORWARD       , "Forward"));
                setpadtext(IDC_PADS_LT_RED    , LLL(MSG_LABEL_RED     , "Red"    ));
                setpadtext(IDC_PADS_LT_BLUE   , LLL(MSG_LABEL_BLUE    , "Blue"   ));
                setpadtext(IDC_PADS_LT_GREEN  , LLL(MSG_LABEL_GREEN   , "Green"  ));
                setpadtext(IDC_PADS_LT_YELLOW , LLL(MSG_COLOUR2_YELLOW, "Yellow" ));
            } else // Megadrive
            {   setpadtext(IDC_PADS_LT_REVERSE,                         "Y"       );
                setpadtext(IDC_PADS_LT_FORWARD,                         "Z"       );
                setpadtext(IDC_PADS_LT_RED    ,                         "A"       );
                setpadtext(IDC_PADS_LT_BLUE   ,                         "B"       );
                setpadtext(IDC_PADS_LT_GREEN  ,                         "C"       );
                setpadtext(IDC_PADS_LT_YELLOW ,                         "X"       );
            }
#endif
        }

#ifdef WIN32
        if (joys < 2)
        {   return;
        }
#endif

        if (whose[1] == 3)
        {   setpadtext(IDC_PADS_RT_DUP,  "");
            setpadtext(IDC_PADS_RT_DDN,  "");
            setpadtext(IDC_PADS_RT_DLT,  "");
            setpadtext(IDC_PADS_RT_DRT,  "");
#ifdef WIN32
            setpadtext(IDC_PADS_RT_A,    "");
            setpadtext(IDC_PADS_RT_B,    "");
            setpadtext(IDC_PADS_RT_1,    "");
            setpadtext(IDC_PADS_RT_2,    "");
            setpadtext(IDC_PADS_RT_3,    "");
            setpadtext(IDC_PADS_RT_4,    "");
            setpadtext(IDC_PADS_RT_5,    "");
            setpadtext(IDC_PADS_RT_6,    "");
            setpadtext(IDC_PADS_RT_7,    "");
            setpadtext(IDC_PADS_RT_8,    "");
            setpadtext(IDC_PADS_RT_11,   "");
            setpadtext(IDC_PADS_RT_12,   "");
            setpadtext(IDC_PADS_RT_AUP,  "");
            setpadtext(IDC_PADS_RT_ADN,  "");
            setpadtext(IDC_PADS_RT_ALT,  "");
            setpadtext(IDC_PADS_RT_ART,  "");
            setpadtext(IDC_PADS_RT_AUP2, "");
            setpadtext(IDC_PADS_RT_ADN2, "");
            setpadtext(IDC_PADS_RT_ALT2, "");
            setpadtext(IDC_PADS_RT_ART2, "");
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_RT_START  , "");
            setpadtext(IDC_PADS_RT_REVERSE, "");
            setpadtext(IDC_PADS_RT_FORWARD, "");
            setpadtext(IDC_PADS_RT_RED    , "");
            setpadtext(IDC_PADS_RT_BLUE   , "");
            setpadtext(IDC_PADS_RT_GREEN  , "");
            setpadtext(IDC_PADS_RT_YELLOW , "");
#endif
        } else
        {   setpadtext(IDC_PADS_RT_DUP,   LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_RT_DDN,   LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_RT_DLT,   LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_RT_DRT,   LLL(MSG_KEY_RT, "Rt"    ));
#ifdef WIN32
            setpadtext(IDC_PADS_RT_A,     LLL(MSG_START2, "Start" ));
            setpadtext(IDC_PADS_RT_B,     LLL(MSG_SELECT, "SELECT")); // would be better in mixed case in this instance
            setpadtext(IDC_PADS_RT_1,     "1");
            setpadtext(IDC_PADS_RT_2,     "2");
            setpadtext(IDC_PADS_RT_3,     "3");
            setpadtext(IDC_PADS_RT_4,     "4");
            setpadtext(IDC_PADS_RT_5,     "5");
            setpadtext(IDC_PADS_RT_6,     "6");
            setpadtext(IDC_PADS_RT_7,     "7");
            setpadtext(IDC_PADS_RT_8,     "8");
            setpadtext(IDC_PADS_RT_11,    "11");
            setpadtext(IDC_PADS_RT_12,    "12");
            setpadtext(IDC_PADS_RT_AUP,   LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_RT_ADN,   LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_RT_ALT,   LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_RT_ART,   LLL(MSG_KEY_RT, "Rt"    ));
            setpadtext(IDC_PADS_RT_AUP2,  LLL(MSG_KEY_UP, "Up"    ));
            setpadtext(IDC_PADS_RT_ADN2,  LLL(MSG_KEY_DN, "Dn"    ));
            setpadtext(IDC_PADS_RT_ALT2,  LLL(MSG_KEY_LT, "Lt"    ));
            setpadtext(IDC_PADS_RT_ART2,  LLL(MSG_KEY_RT, "Rt"    ));
#endif
#ifdef AMIGA
            setpadtext(IDC_PADS_RT_START, LLL(MSG_START2, "Start" ));
            if (viewpadsas2 == 0) // CD³²
            {   setpadtext(IDC_PADS_RT_REVERSE, LLL(MSG_REVERSE       , "Reverse"));
                setpadtext(IDC_PADS_RT_FORWARD, LLL(MSG_FORWARD       , "Forward"));
                setpadtext(IDC_PADS_RT_RED    , LLL(MSG_LABEL_RED     , "Red"    ));
                setpadtext(IDC_PADS_RT_BLUE   , LLL(MSG_LABEL_BLUE    , "Blue"   ));
                setpadtext(IDC_PADS_RT_GREEN  , LLL(MSG_LABEL_GREEN   , "Green"  ));
                setpadtext(IDC_PADS_RT_YELLOW , LLL(MSG_COLOUR2_YELLOW, "Yellow" ));
            } else // Megadrive
            {   setpadtext(IDC_PADS_RT_REVERSE,                         "Y"       );
                setpadtext(IDC_PADS_RT_FORWARD,                         "Z"       );
                setpadtext(IDC_PADS_RT_RED    ,                         "A"       );
                setpadtext(IDC_PADS_RT_BLUE   ,                         "B"       );
                setpadtext(IDC_PADS_RT_GREEN  ,                         "C"       );
                setpadtext(IDC_PADS_RT_YELLOW ,                         "X"       );
            }
#endif
}   }   }

// MODULE CODE------------------------------------------------------------

MODULE int buttontranslate(int player, int which)
{   switch (button[swapped ? (1 - player) : player][which])
    {
    acase 2: return key2;
    acase 3: return key3;
    acase 4: return key4;
    adefault: // eg. 1
        return key1;
}   }
