// INCLUDES---------------------------------------------------------------

#include "ibm.h"

#include <commctrl.h>
#include <richedit.h>

#include "resource.h"

#include <stdio.h>
#include <io.h>       // for _open_osfhandle()
#include <fcntl.h>    // for _O_TEXT

#define EXEC_TYPES_H
#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#include "aa_strings.h"

// DEFINES----------------------------------------------------------------

#define MPT03ONEMERSON
// whether to show MPT-03 overlays in Arcadia game info subwin whenever
// Palladium keys are not being shown (on) vs. only when MPT-03 controls
// and boxes are in use (off)

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT       int                   viewpadsas2[2] = { 0, 0 };
EXPORT       HDC                   ControlsRastPtr1,
                                   ControlsRastPtr2;
EXPORT const DWORD                 joyfires[8] = { JOYFIRE1, JOYFIRE2, JOYFIRE3, JOYFIRE4, JOYA, JOYB, JOYAUTOFIRE, JOYPAUSE };

/* Keys we don't hear: both Windows keys, both Alt keys, F10.
Also Power, Sleep, Wake, Fn, PrtSc.
Picture Writer (part of DG640 driver) relies on shifted numbers to be in ASCII order (ie. works better with guest keymap)
 (ie. Shift+0..Shift+7 must produce ASCII codes $20..$27). */
EXPORT struct KeyNameStruct keyname[SCANCODES] = {
//         -----NORMAL---------  ---CAPS LOCK-------  -----SHIFT--------  ---HOST--- -Type-right-
//  name     host  ea     tt       host  ea    tt       host ea    tt     ctrl   c+s normal shift rsvrd  gadget              laptop desktop tr_index
{ "(0)",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $00
{ "Esc",   { ESC , ESC ,  NC  }, { ESC , ESC , ESC }, { NC , NC  , NC  },   NC,   NC, ESC , NC  , TRUE , IDC_KYBD_ESC      , TRUE , TRUE , -1 }, // $01
{ "a1",    { '1' , '1' ,  '1' }, { '1' , '1' , '1' }, { '!', '!' , '!' },   NC,   NC, '1' , '!' , FALSE, IDC_KYBD_A1       , TRUE , TRUE ,  4 }, // $02
{ "a2",    { '2' , '2' ,  '2' }, { '2' , '2' , '2' }, { '@', '"' , '"' },   NC, 0x00, '2' , '@' , FALSE, IDC_KYBD_A2       , TRUE , TRUE ,  5 }, // $03 ctrl-shift code assumes host layout
{ "a3",    { '3' , '3' ,  '3' }, { '3' , '3' , '3' }, { '#', '#' , '#' },   NC,   NC, '3' , '#' , FALSE, IDC_KYBD_A3       , TRUE , TRUE ,  6 }, // $04
{ "a4",    { '4' , '4' ,  '4' }, { '4' , '4' , '4' }, { '$', '$' , '$' },   NC,   NC, '4' , '$' , FALSE, IDC_KYBD_A4       , TRUE , TRUE ,  7 }, // $05
{ "a5",    { '5' , '5' ,  '5' }, { '5' , '5' , '5' }, { '%', '%' , '%' },   NC,   NC, '5' , '%' , FALSE, IDC_KYBD_A5       , TRUE , TRUE ,  8 }, // $06
{ "a6",    { '6' , '6' ,  '6' }, { '6' , '6' , '6' }, { '^', '&' , '&' },   NC, 0x1E, '6' , '-' , FALSE, IDC_KYBD_A6       , TRUE , TRUE ,  9 }, // $07 ctrl-shift code assumes host layout
{ "a7",    { '7' , '7' ,  '7' }, { '7' , '7' , '7' }, { '&',QUOTE,QUOTE},   NC,   NC, '7' , '&' , FALSE, IDC_KYBD_A7       , TRUE , TRUE , 10 }, // $08
{ "a8",    { '8' , '8' ,  '8' }, { '8' , '8' , '8' }, { '*', '(' , '(' },   NC,   NC, '8' , '*' , FALSE, IDC_KYBD_A8       , TRUE , TRUE , 11 }, // $09
{ "a9",    { '9' , '9' ,  '9' }, { '9' , '9' , '9' }, { '(', ')' , ')' },   NC,   NC, '9' , '(' , FALSE, IDC_KYBD_A9       , TRUE , TRUE , 12 }, // $0A
{ "a0",    { '0' , '0' ,  '0' }, { '0' , '0' , '0' }, { ')', ' ' , ' ' },   NC,   NC, '0' , ')' , FALSE, IDC_KYBD_A0       , TRUE , TRUE , 13 }, // $0B
{ "a-",    { '-' , '-' ,  '-' }, { '-' , '-' , ':' }, { '_', '=' , '*' },   NC, 0x1F, ':' , '-' , FALSE, IDC_KYBD_AMINUS   , TRUE , TRUE ,  9 }, // $0C ctrl-shift code assumes host layout
{ "=",     { '=' , '^' ,  '=' }, { '=' , '^' , '-' }, { '+', '~' , '=' },   NC,   NC, '-' , '+' , FALSE, IDC_KYBD_EQUALS   , TRUE , TRUE , 14 }, // $0D
{ "BkSp",  { BS  , BS  ,  BS  }, { BS  , BS  , BS  }, { BS , BS  , BS  },   NC,   NC, BS  , BS  , FALSE, IDC_KYBD_BS       , TRUE , TRUE , 15 }, // $0E
{ "Tab",   { HT  , HT  ,  HT  }, { HT  , HT  , HT  }, { HT , HT  , HT  },   NC,   NC, HT  , HT  , TRUE , IDC_KYBD_TAB      , TRUE , TRUE , -1 }, // $0F
{ "Q",     { 'q' , 'q' ,  'q' }, { 'Q' , 'Q' , 'Q' }, { 'Q', 'Q' , 'Q' }, 0x11, 0x11, 'q' , 'Q' , FALSE, IDC_KYBD_Q        , TRUE , TRUE , 16 }, // $10
{ "W",     { 'w' , 'w' ,  'w' }, { 'W' , 'W' , 'W' }, { 'W', 'W' , 'W' }, 0x17, 0x17, 'w' , 'W' , FALSE, IDC_KYBD_W        , TRUE , TRUE , 17 }, // $11
{ "E",     { 'e' , 'e' ,  'e' }, { 'E' , 'E' , 'E' }, { 'E', 'E' , 'E' }, 0x05, 0x05, 'e' , 'E' , FALSE, IDC_KYBD_E        , TRUE , TRUE , 18 }, // $12
{ "R",     { 'r' , 'r' ,  'r' }, { 'R' , 'R' , 'R' }, { 'R', 'R' , 'R' }, 0x12, 0x12, 'r' , 'R' , FALSE, IDC_KYBD_R        , TRUE , TRUE , 19 }, // $13
{ "T",     { 't' , 't' ,  't' }, { 'T' , 'T' , 'T' }, { 'T', 'T' , 'T' }, 0x14, 0x14, 't' , 'T' , FALSE, IDC_KYBD_T        , TRUE , TRUE , 20 }, // $14
{ "Y",     { 'y' , 'y' ,  'y' }, { 'Y' , 'Y' , 'Y' }, { 'Y', 'Y' , 'Y' }, 0x19, 0x19, 'y' , 'Y' , FALSE, IDC_KYBD_Y        , TRUE , TRUE , 21 }, // $15
{ "U",     { 'u' , 'u' ,  'u' }, { 'U' , 'U' , 'U' }, { 'U', 'U' , 'U' }, 0x15, 0x15, 'u' , 'U' , FALSE, IDC_KYBD_U        , TRUE , TRUE , 22 }, // $16
{ "I",     { 'i' , 'i' ,  'i' }, { 'I' , 'I' , 'I' }, { 'I', 'I' , 'I' }, 0x09, 0x09, 'i' , 'I' , FALSE, IDC_KYBD_I        , TRUE , TRUE , 23 }, // $17
{ "O",     { 'o' , 'o' ,  'o' }, { 'O' , 'O' , 'O' }, { 'O', 'O' , 'O' }, 0x0F, 0x0F, 'o' , 'O' , FALSE, IDC_KYBD_O        , TRUE , TRUE , 24 }, // $18
{ "P",     { 'p' , 'p' ,  'p' }, { 'P' , 'P' , 'P' }, { 'P', 'P' , 'P' }, 0x10, 0x10, 'p' , 'P' , FALSE, IDC_KYBD_P        , TRUE , TRUE , 25 }, // $19
{ "[",     { '[' , '@' ,  '=' }, { '[' , '@' , LF  }, { '{', '`' , LF  }, 0x1B,   NC, LF  , '+' , FALSE, IDC_KYBD_OB       , TRUE , TRUE , 14 }, // $1A ctrl-unshift code assumes host layout
{ "]",     { ']' , '[' ,  NC  }, { ']' , '[' , CR  }, { '}', '{' , CR  }, 0x1D,   NC, CR  , NC  , FALSE, IDC_KYBD_CB       , TRUE , TRUE , -1 }, // $1B ctrl-unshift code assumes host layout
{ "aE",    { CR  , LF  ,  LF  }, { CR  , LF  , CR  }, { CR , LF  , CR  },   NC,   NC, CR  , LF  , FALSE, IDC_KYBD_AE       , TRUE , TRUE , 26 }, // $1C
{ "LCtrl", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_LCTRL    , TRUE , TRUE , -1 }, // $1D
{ "A",     { 'a' , 'a' ,  'a' }, { 'A' , 'A' , 'A' }, { 'A', 'A' , 'A' }, 0x01, 0x01, 'a' , 'A' , FALSE, IDC_KYBD_A        , TRUE , TRUE , 27 }, // $1E
{ "S",     { 's' , 's' ,  's' }, { 'S' , 'S' , 'S' }, { 'S', 'S' , 'S' }, 0x13, 0x13, 's' , 'S' , FALSE, IDC_KYBD_S        , TRUE , TRUE , 28 }, // $1F
{ "D",     { 'd' , 'd' ,  'd' }, { 'D' , 'D' , 'D' }, { 'D', 'D' , 'D' }, 0x04, 0x04, 'd' , 'D' , FALSE, IDC_KYBD_D        , TRUE , TRUE , 29 }, // $20
{ "F",     { 'f' , 'f' ,  'f' }, { 'F' , 'F' , 'F' }, { 'F', 'F' , 'F' }, 0x06, 0x06, 'f' , 'F' , FALSE, IDC_KYBD_F        , TRUE , TRUE , 30 }, // $21
{ "G",     { 'g' , 'g' ,  'g' }, { 'G' , 'G' , 'G' }, { 'G', 'G' , 'G' }, 0x07, 0x07, 'g' , 'G' , FALSE, IDC_KYBD_G        , TRUE , TRUE , 31 }, // $22
{ "H",     { 'h' , 'h' ,  'h' }, { 'H' , 'H' , 'H' }, { 'H', 'H' , 'H' }, 0x08, 0x08, 'h' , 'H' , FALSE, IDC_KYBD_H        , TRUE , TRUE , 32 }, // $23
{ "J",     { 'j' , 'j' ,  'j' }, { 'J' , 'J' , 'J' }, { 'J', 'J' , 'J' }, 0x0A, 0x0A, 'j' , 'J' , FALSE, IDC_KYBD_J        , TRUE , TRUE , 33 }, // $24
{ "K",     { 'k' , 'k' ,  'k' }, { 'K' , 'K' , 'K' }, { 'K', 'K' , 'K' }, 0x0B, 0x0B, 'k' , 'K' , FALSE, IDC_KYBD_K        , TRUE , TRUE , 34 }, // $25
{ "L",     { 'l' , 'l' ,  'l' }, { 'L' , 'L' , 'L' }, { 'L', 'L' , 'L' }, 0x0C, 0x0C, 'l' , 'L' , FALSE, IDC_KYBD_L        , TRUE , TRUE , 35 }, // $26
{ ";",     { ';' , ';' ,  ';' }, { ';' , ';' , ';' }, { ':', '+' , '+' },   NC,   NC, ';' , ':' , FALSE, IDC_KYBD_SEMICOLON, TRUE , TRUE , 36 }, // $27
{ "'",     {QUOTE, ':' , QUOTE}, {QUOTE, ':' , BS  }, { '"', '*' , BS  },   NC,   NC, BS  , '"' , FALSE, IDC_KYBD_QUOTE    , TRUE , TRUE , 37 }, // $28
{ "`",     { '`' , DEL ,  NC  }, { '`' , DEL , '`' }, { '~', DEL , '~' },   NC, 0x1A, '`' , NC  , FALSE, IDC_KYBD_BACKTICK , TRUE , TRUE , -1 }, // $29 ctrl-shift code assumes guest layout
{ "LShift",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_LSHIFT   , TRUE , TRUE , 49 }, // $2A
{ "R\\",   { '\\', ']' ,  NC  }, { '\\', ']' , '\\'}, { '|', '}' , '|' }, 0x1C,   NC, '\\', NC  , FALSE, IDC_KYBD_BACKSLASH, TRUE , TRUE , -1 }, // $2B right (normal) backslash
{ "Z",     { 'z' , 'z' ,  'z' }, { 'Z' , 'Z' , 'Z' }, { 'Z', 'Z' , 'Z' }, 0x1A, 0x1A, 'z' , 'Z' , FALSE, IDC_KYBD_Z        , TRUE , TRUE , 38 }, // $2C
{ "X",     { 'x' , 'x' ,  'x' }, { 'X' , 'X' , 'X' }, { 'X', 'X' , 'X' }, 0x18, 0x18, 'x' , 'X' , FALSE, IDC_KYBD_X        , TRUE , TRUE , 39 }, // $2D
{ "C",     { 'c' , 'c' ,  'c' }, { 'C' , 'C' , 'C' }, { 'C', 'C' , 'C' }, 0x03, 0x03, 'c' , 'C' , FALSE, IDC_KYBD_C        , TRUE , TRUE , 40 }, // $2E
{ "V",     { 'v' , 'v' ,  'v' }, { 'V' , 'V' , 'V' }, { 'V', 'V' , 'V' }, 0x16, 0x16, 'v' , 'V' , FALSE, IDC_KYBD_V        , TRUE , TRUE , 41 }, // $2F
{ "B",     { 'b' , 'b' ,  'b' }, { 'B' , 'B' , 'B' }, { 'B', 'B' , 'B' }, 0x02, 0x02, 'b' , 'B' , FALSE, IDC_KYBD_B        , TRUE , TRUE , 42 }, // $30
{ "N",     { 'n' , 'n' ,  'n' }, { 'N' , 'N' , 'N' }, { 'N', 'N' , 'N' }, 0x0E, 0x0E, 'n' , 'N' , FALSE, IDC_KYBD_N        , TRUE , TRUE , 43 }, // $31
{ "M",     { 'm' , 'm' ,  'm' }, { 'M' , 'M' , 'M' }, { 'M', 'M' , 'M' }, 0x0D, 0x0D, 'm' , 'M' , FALSE, IDC_KYBD_M        , TRUE , TRUE , 44 }, // $32
{ ",",     { ',' , ',' ,  ',' }, { ',' , ',' , ',' }, { '<', '<' , '<' },   NC,   NC, ',' , ',' , FALSE, IDC_KYBD_COMMA    , TRUE , TRUE , 45 }, // $33
{ "a.",    { '.' , '.' ,  '.' }, { '.' , '.' , '.' }, { '>', '>' , '>' },   NC,   NC, '.' , '.' , FALSE, IDC_KYBD_AFULLSTOP, TRUE , TRUE , 46 }, // $34
{ "a/",    { '/' , '/' ,  '/' }, { '/' , '/' , '/' }, { '?', '?' , '?' },   NC, 0xFF, '/' , '?' , FALSE, IDC_KYBD_ASLASH   , TRUE , TRUE , 47 }, // $35
{ "RShift",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_RSHIFT   , TRUE , TRUE , 50 }, // $36
{ "n*",    { '*' , '*' ,  '*' }, { '*' , '*' , '*' }, { '*', '*' , '*' },   NC,   NC, '*' , '*' , FALSE, IDC_KYBD_ASTERISK , TRUE , FALSE, 11 }, // $37
{ "LAlt",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_LALT     , TRUE , TRUE , -1 }, // $38
{ "Space", { ' ' , ' ' ,  ' ' }, { ' ' , ' ' , ' ' }, { ' ', ' ' , ' ' },   NC, 0x00, ' ' , ' ' , FALSE, IDC_KYBD_SPACEBAR , TRUE , TRUE , 48 }, // $39
{ "CL",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_CAPS     , TRUE , TRUE , 51 }, // $3A
{ "F1",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F1       , TRUE , TRUE , -1 }, // $3B
{ "F2",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F2       , TRUE , TRUE , -1 }, // $3C
{ "F3",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F3       , TRUE , TRUE , -1 }, // $3D
{ "F4",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F4       , TRUE , TRUE , -1 }, // $3E
{ "F5",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_F5       , TRUE , TRUE , -1 }, // $3F
{ "F6",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F6       , TRUE , TRUE , -1 }, // $40
{ "F7",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F7       , TRUE , TRUE , -1 }, // $41
{ "F8",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F8       , TRUE , TRUE , -1 }, // $42
{ "F9",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F9       , TRUE , TRUE , -1 }, // $43
{ "F10",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_F10      , TRUE , TRUE , -1 }, // $44
{ "Pause", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_PAUSE    , TRUE , TRUE , -1 }, // $45
{ "SL",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_SL       , TRUE , FALSE, -1 }, // $46
{ "n7",    { '7' , '7' ,  '7' }, { '7' , '7' , '7' }, { '7', '7' , '7' },   NC,   NC, '7' , '7' , FALSE, IDC_KYBD_N7       , TRUE , FALSE, 10 }, // $47
{ "n8",    { '8' , '8' ,  '8' }, { '8' , '8' , '8' }, { '8', '8' , '8' },   NC,   NC, '8' , '8' , FALSE, IDC_KYBD_N8       , TRUE , FALSE, 11 }, // $48
{ "n9",    { '9' , '9' ,  '9' }, { '9' , '9' , '9' }, { '9', '9' , '9' },   NC,   NC, '9' , '9' , FALSE, IDC_KYBD_N9       , TRUE , FALSE, 12 }, // $49
{ "n-",    { '-' , '-' ,  '-' }, { '-' , '-' , '-' }, { '-', '-' , '-' },   NC,   NC, '-' , '-' , FALSE, IDC_KYBD_NMINUS   , TRUE , FALSE,  9 }, // $4A
{ "n4",    { '4' , '4' ,  '4' }, { '4' , '4' , '4' }, { '4', '4' , '4' },   NC,   NC, '4' , '4' , FALSE, IDC_KYBD_N4       , TRUE , FALSE,  7 }, // $4B
{ "n5",    { '5' , '5' ,  '5' }, { '5' , '5' , '5' }, { '5', '5' , '5' },   NC,   NC, '5' , '5' , FALSE, IDC_KYBD_N5       , TRUE , FALSE,  8 }, // $4C
{ "n6",    { '6' , '6' ,  '6' }, { '6' , '6' , '6' }, { '6', '6' , '6' },   NC,   NC, '6' , '6' , FALSE, IDC_KYBD_N6       , TRUE , FALSE,  9 }, // $4D
{ "n+",    { '+' , '+' ,  '+' }, { '+' , '+' , '+' }, { '+', '+' , '+' },   NC,   NC, '+' , '+' , FALSE, IDC_KYBD_PLUS     , TRUE , FALSE, 14 }, // $4E
{ "n1",    { '1' , '1' ,  '1' }, { '1' , '1' , '1' }, { '1', '1' , '1' },   NC,   NC, '1' , '1' , FALSE, IDC_KYBD_N1       , TRUE , FALSE,  4 }, // $4F
{ "n2",    { '2' , '2' ,  '2' }, { '2' , '2' , '2' }, { '2', '2' , '2' },   NC,   NC, '2' , '2' , FALSE, IDC_KYBD_N2       , TRUE , FALSE,  5 }, // $50
{ "n3",    { '3' , '3' ,  '3' }, { '3' , '3' , '3' }, { '3', '3' , '3' },   NC,   NC, '3' , '3' , FALSE, IDC_KYBD_N3       , TRUE , FALSE,  6 }, // $51
{ "n0",    { '0' , '0' ,  '0' }, { '0' , '0' , '0' }, { '0', '0' , '0' },   NC,   NC, '0' , '0' , FALSE, IDC_KYBD_N0       , TRUE , FALSE, 13 }, // $52
{ "n.",    { '.' , '.' ,  '.' }, { '.' , '.' , '.' }, { '.', '.' , '.' },   NC,   NC, '.' , '.' , FALSE, IDC_KYBD_NFULLSTOP, TRUE , FALSE, 46 }, // $53
{ "(84)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $54
{ "Fn",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_FN       , FALSE, TRUE , -1 }, // $55 (on IBM ThinkPad. Doesn't map to any scancode on eg. Acer AspireOne)
{ "L\\",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  }, 0x1C,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $56 left backslash
{ "F11",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_F11      , TRUE , TRUE , -1 }, // $57
{ "F12",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_F12      , TRUE , TRUE , -1 }, // $58
{ "(89)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $59
{ "(90)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5A
{ "(91)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5B
{ "(92)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5C
{ "(93)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5D
{ "(94)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5E
{ "(95)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $5F
{ "(96)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $60
{ "(97)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $61
{ "(98)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $62
{ "(99)",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $63
{ "F13"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $64
{ "F14"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $65
{ "F15"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $66
{ "F16"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $67
{ "F17"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $68
{ "F18"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $69
{ "F19"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6A
{ "F20"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6B
{ "F21"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6C
{ "F22"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6D
{ "F23"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6E ("AI" key emits Ctrl+Shift+F23 apparently)
{ "F24"  , { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $6F
{ "(112)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $70
{ "(113)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $71
{ "(114)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $72
{ "(115)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $73
{ "(116)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $74
{ "(117)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $75
{ "(118)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $76
{ "(119)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $77
{ "(120)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $78
{ "(121)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $79
{ "(122)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7A
{ "(123)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7B
{ "(124)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7C
{ "(125)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7D
{ "(126)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7E
{ "(127)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $7F
{ "(128)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $80
{ "(129)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $81
{ "(130)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $82
{ "(131)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $83
{ "(132)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $84
{ "(133)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $85
{ "(134)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $86
{ "(135)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $87
{ "(136)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $88
{ "(137)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $89
{ "(138)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8A
{ "(139)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8B
{ "(140)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8C
{ "(141)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8D
{ "(142)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8E
{ "(143)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $8F
{ "PrvTrk",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $90 Prev Track
{ "(145)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $91
{ "(146)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $92
{ "(147)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $93
{ "(148)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $94
{ "(149)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $95
{ "(150)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $96
{ "(151)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $97
{ "(152)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $98
{ "NxtTrk",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $99 Next Track
{ "(154)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9A
{ "(155)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9B
{ "(156)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9C Numeric ENTER
{ "(157)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9D Right Ctrl
{ "(158)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9E
{ "(159)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $9F
{ "Mute",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $A0
{ "Calc",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $A1 Calculator
{ "Play",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $A2 Play/Pause
{ "(163)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A3
{ "MedStp",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $A4 Media Stop
{ "(165)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A5
{ "(166)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A6
{ "(167)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A7
{ "(168)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A8
{ "(169)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $A9
{ "(170)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $AA
{ "(171)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $AB
{ "(172)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $AC
{ "(173)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $AD
{ "Vol-",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $AE Volume -
{ "(175)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $AF
{ "Vol+",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $B0 Volume +
{ "(177)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B1
{ "Web",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $B2 Web/Home
{ "(179)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B3
{ "(180)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B4
{ "(181)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B5 Num /
{ "(182)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B6
{ "(183)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B7 SysRq
{ "(184)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B8 Right Alt
{ "(185)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $B9
{ "(186)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BA
{ "(187)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BB
{ "(188)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BC
{ "(189)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BD
{ "(190)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BE
{ "(191)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $BF
{ "(192)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C0
{ "(193)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C1
{ "(194)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C2
{ "(195)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C3
{ "(196)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C4
{ "(197)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C5 Pause
{ "(198)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C6
{ "(199)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C7 Home
{ "(200)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C8 Up
{ "(201)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $C9 Page Up
{ "(202)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CA
{ "(203)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CB Left
{ "(204)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CC
{ "(205)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CD Right
{ "(206)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CE
{ "(207)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $CF End
{ "(208)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D0 Down
{ "(209)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D1 Page Down
{ "(210)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D2 Insert
{ "(211)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D3 Delete
{ "(212)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D4
{ "(213)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D5
{ "(214)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D6
{ "(215)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D7
{ "(216)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D8
{ "(217)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $D9
{ "(218)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DA
{ "(219)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DB Left Windows
{ "(220)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DC Right Windows
{ "App",   { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DD Application
{ "(222)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DE Power
{ "(223)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $DF Sleep
{ "(224)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E0
{ "(225)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E1
{ "(226)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E2
{ "(227)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E3 Wake
{ "(228)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E4
{ "Search",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E5
{ "Faves", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E6 Favourites
{ "Rfrsh", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E7 Refresh
{ "WebStp",{ NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $E8 Web Stop
{ "Frwds", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , -1                , FALSE, FALSE, -1 }, // $E9 Forward
{ "Back",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $EA
{ "Comp",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $EB My Computer
{ "Mail",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $EC
{ "Media", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $ED
{ "(238)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $EE
{ "(239)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // $EF
{ "(240)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(241)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(242)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(243)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(244)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(245)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(246)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(247)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(248)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(249)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(250)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(251)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(252)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(253)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(254)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(255)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(256)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }, // all Fn-keys on Anko Wired Gaming Keyboard return this code
{ "(257)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(258)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(259)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(260)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(261)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(262)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(263)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(264)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(265)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(266)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(267)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(268)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(269)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(270)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(271)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(272)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(273)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(274)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(275)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(276)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(277)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(278)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(279)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(280)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(281)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(282)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(283)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "nE",    { CR  , CR  ,  LF  }, { CR  , CR  , CR  }, { CR , CR  , CR  },   NC,   NC, CR  , LF  , FALSE, IDC_KYBD_NE       , TRUE , FALSE, 26 },
{ "RCtrl", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_RCTRL    , TRUE , TRUE , -1 },
{ "(286)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(287)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(288)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(289)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(290)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(291)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(292)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(293)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(294)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(295)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(296)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(297)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(298)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(299)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(300)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(301)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(302)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(303)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(304)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(305)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(306)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(307)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(308)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "n/",    { '/' , '/' ,  '/' }, { '/' , '/' , '/' }, { '/', '/' , '/' },   NC,   NC, '/' , '/' , FALSE, IDC_KYBD_NSLASH   , TRUE , FALSE, 47 },
{ "(310)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "PrtSc", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_PRTSC    , TRUE , TRUE , -1 }, // we hear this in "redefine keys" subwindow but not handlekybd()!?
{ "RAlt",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_RALT     , TRUE , TRUE , -1 },
{ "(313)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(314)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(315)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(316)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(317)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(318)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(319)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(320)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(321)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(322)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(323)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(324)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "NL",    { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_NL       , TRUE , FALSE, -1 },
{ "(326)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "Home",  { FS  , FS  ,  NC  }, { FS  , FS  , FS  }, { FS , FS  , FS  },   NC,   NC, FS  , NC  , FALSE, IDC_KYBD_HOME     , TRUE , FALSE, -1 },
{ "Up",    { NAK , NAK ,  NC  }, { NAK , NAK , NAK }, { NAK, NAK , NAK },   NC,   NC, NAK , NC  , FALSE, IDC_KYBD_UP       , TRUE , TRUE , -1 }, // NAK = Ctrl-U
{ "PgUp",  { EM  , EM  ,  NC  }, { EM  , EM  , EM  }, { EM , EM  , EM  },   NC,   NC, EM  , NC  , FALSE, IDC_KYBD_PGUP     , TRUE , TRUE , -1 },
{ "(330)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "Lt",    { BS  , BS  ,  BS  }, { BS  , BS  , BS  }, { BS , BS  , BS  },   NC,   NC, BS  , BS  , FALSE, IDC_KYBD_LT       , TRUE , TRUE , 15 },
{ "(332)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "Rt",    { ' ' , ' ' ,  ' ' }, { ' ' , ' ' , ' ' }, { ' ', ' ' , ' ' },   NC,   NC, ' ' , ' ' , FALSE, IDC_KYBD_RT       , TRUE , TRUE , 48 },
{ "(334)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "End",   { BRK , BRK ,  NC  }, { BRK , BRK , BRK }, { NC , NC  , NC  },   NC,   NC, BRK , NC  , FALSE, IDC_KYBD_END      , TRUE , FALSE, -1 },
{ "Dn",    { EOT , EOT ,  NC  }, { EOT , EOT , EOT }, { EOT, EOT , EOT },   NC,   NC, EOT , NC  , FALSE, IDC_KYBD_DN       , TRUE , TRUE , -1 }, // EOT = Ctrl-D
{ "PgDn",  { CAN , CAN ,  NC  }, { CAN , CAN , CAN }, { CAN, CAN , CAN },   NC,   NC, CAN , NC  , FALSE, IDC_KYBD_PGDN     , TRUE , TRUE , -1 },
{ "Ins",   { HI  , BRK ,  NC  }, { HI  , BRK , HI  }, { NC , NC  , NC  },   NC,   NC, HI  , NC  , FALSE, IDC_KYBD_INS      , TRUE , TRUE , -1 },
{ "Del",   { DEL , DEL ,  BS  }, { DEL , DEL , DEL }, { DATE,DATE, DATE},   NC,   NC, DEL , BS  , FALSE, IDC_KYBD_DEL      , TRUE , TRUE , 15 },
{ "(340)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(341)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(342)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(343)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(344)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(345)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(346)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "LWin",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_LWIN     , TRUE , TRUE , -1 },
{ "RWin",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , TRUE , IDC_KYBD_RWIN     , TRUE , FALSE, -1 },
{ "Menu",  { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, IDC_KYBD_MENU     , TRUE , TRUE , -1 },
{ "(350)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(351)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(352)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(353)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(354)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(355)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(356)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(357)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(358)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(359)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(360)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(361)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(362)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(363)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(364)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(365)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(366)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(367)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(368)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(369)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(370)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(371)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(372)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(373)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(374)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(375)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(376)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(377)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(378)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(379)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(380)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(381)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(382)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(383)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(384)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(385)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(386)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(387)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(388)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(389)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(390)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(391)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(392)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(393)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(394)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(395)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(396)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(397)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(398)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(399)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(400)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(401)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(402)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(403)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(404)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(405)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(406)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(407)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(408)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(409)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(410)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(411)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(412)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(413)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(414)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(415)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(416)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(417)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(418)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(419)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(420)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(421)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(422)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(423)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(424)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(425)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(426)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(427)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(428)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(429)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(430)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(431)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(432)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(433)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(434)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(435)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(436)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(437)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(438)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(439)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(440)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(441)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(442)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(443)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(444)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(445)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(446)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(447)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(448)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(449)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(450)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(451)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(452)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(453)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(454)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(455)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(456)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(457)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(458)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(459)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(460)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(461)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(462)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(463)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(464)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(465)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(466)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(467)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(468)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(469)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(470)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(471)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(472)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(473)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(474)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(475)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(476)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(477)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(478)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(479)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(480)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(481)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(482)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(483)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(484)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(485)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(486)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(487)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(488)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(489)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(490)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(491)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(492)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(493)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(494)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(495)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(496)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(497)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(498)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(499)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(500)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(501)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(502)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(503)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(504)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(505)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(506)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(507)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(508)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(509)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(510)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 },
{ "(511)", { NC  , NC  ,  NC  }, { NC  , NC  , NC  }, { NC , NC  , NC  },   NC,   NC, NC  , NC  , FALSE, -1                , FALSE, FALSE, -1 }
};

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT       FLAG                      lmb, mmb, rmb,
                                       softctrl, softlshift, softrshift;
IMPORT       UBYTE                     button[2][8],
                                       jx[2], jy[2],
                                       KeyMatrix[SCANCODES / 8],
                                       memory[32 * KILOBYTE],
                                       newkeys[KEYS];
IMPORT const UBYTE                     table_opcolours_2650[2][256];
IMPORT const int                       key_to_gid[2][17];
IMPORT       TEXT                      autotext[GAMEINFOLINES][80 + 1],
                                       datatip[1024 + 1],
                                       gtempstring[1024],
                                       pgmtext[6 * KILOBYTE],
                                       joyname[2][MAX_PATH];
IMPORT       UWORD                     console[4],
                                       temp_console[4],
                                       temp_keypads[2][NUMKEYS];
IMPORT       ULONG                     arcadia_bigctrls,
                                       arcadia_viewcontrolsas,
                                       elektor_bigctrls,
                                       frames,
                                       interton_bigctrls,
                                       pong8550_viewcontrolsas,
                                       pong8600_viewcontrolsas,
                                       jf[2],
                                       keyframes[SCANCODES],
                                       mikit_bigctrls,
                                       showpalladiumkeys1,
                                       si50_bigctrls,
                                       softpad[2],
                                       swapped,
                                       viewkybdas,
                                       viewkybdas2,
                                       viewpadsas;
IMPORT const STRPTR                    opcodelink[256],
                                       overlays[OVERLAYS][33];
IMPORT       HBRUSH                    hBrush[EMUBRUSHES];
IMPORT       HFONT                     hSmallFont;
IMPORT       HINSTANCE                 InstancePtr;
IMPORT       RECT                      therect;
IMPORT       int                       candy[CANDIES],
                                       CatalogPtr,
                                       clicked,
                                       guestrmb,
                                       hostcontroller[2],
                                       joys,
                                       key1,
                                       key2,
                                       key3,
                                       key4,
                                       language,
                                       machine,
                                       memmap,
                                       oldcontrolkey,
                                       phunsy_biosver,
                                       recmode,
                                       selbst_biosver,
                                       style,
                                       supercpu,
                                       titleheight,
                                       whichgame,
                                       whichkeyrect,
                                       whichoverlay,
                                       wheremouse,
                                       whose[2],
                                       whosemouse;
IMPORT       struct HostMachineStruct  hostmachines[MACHINES];
IMPORT const struct KeyInfoStruct      keyinfo[KEYINFOS][KEYS];
IMPORT const struct KeyEmulStruct      a_keyemul[48],
                                       i_keyemul[40],
                                       e_keyemul[36];
IMPORT       struct KeyTableStruct     keytable[NUMKEYS];
IMPORT       struct MachineStruct      machines[MACHINES];
IMPORT const struct MemMapToStruct     memmap_to[MEMMAPS];
IMPORT       struct OpcodeStruct       opcodes[3][256];
IMPORT       struct SubWindowStruct    subwin[SUBWINDOWS];

// MODULE VARIABLES-------------------------------------------------------

MODULE       HICON                     controlsicon =   NULL,
                                       padicon[2]   = { NULL, NULL };

#define HOSTPADGADS 24
MODULE       RECT                      hostmouserect[3],
                                       hostpadrect[2][HOSTPADGADS];
MODULE const int                       hostmousegad[3] =
{ IDC_PADS_LTMOUSE,
  IDC_PADS_MDMOUSE,
  IDC_PADS_RTMOUSE,
}, hostpadgad[2][HOSTPADGADS] = {
{ IDC_PADS_LT_1,
  IDC_PADS_LT_2,
  IDC_PADS_LT_3,
  IDC_PADS_LT_4,
  IDC_PADS_LT_5,
  IDC_PADS_LT_6,
  IDC_PADS_LT_7,
  IDC_PADS_LT_8,
  IDC_PADS_LT_A,
  IDC_PADS_LT_B,
  IDC_PADS_LT_11,
  IDC_PADS_LT_12,
  IDC_PADS_LT_DUP,
  IDC_PADS_LT_DDN,
  IDC_PADS_LT_DLT,
  IDC_PADS_LT_DRT,
  IDC_PADS_LT_AUP,
  IDC_PADS_LT_ADN,
  IDC_PADS_LT_ALT,
  IDC_PADS_LT_ART,
  IDC_PADS_LT_AUP2,
  IDC_PADS_LT_ADN2,
  IDC_PADS_LT_ALT2,
  IDC_PADS_LT_ART2,
}, {
  IDC_PADS_RT_1,
  IDC_PADS_RT_2,
  IDC_PADS_RT_3,
  IDC_PADS_RT_4,
  IDC_PADS_RT_5,
  IDC_PADS_RT_6,
  IDC_PADS_RT_7,
  IDC_PADS_RT_8,
  IDC_PADS_RT_A,
  IDC_PADS_RT_B,
  IDC_PADS_RT_11,
  IDC_PADS_RT_12,
  IDC_PADS_RT_DUP,
  IDC_PADS_RT_DLT,
  IDC_PADS_RT_DDN,
  IDC_PADS_RT_DRT,
  IDC_PADS_RT_AUP,
  IDC_PADS_RT_ADN,
  IDC_PADS_RT_ALT,
  IDC_PADS_RT_ART,
  IDC_PADS_RT_AUP2,
  IDC_PADS_RT_ADN2,
  IDC_PADS_RT_ART2,
  IDC_PADS_RT_ALT2,
} };

// MODULE STRUCTURES------------------------------------------------------

MODULE struct
{
// initialized
    const int  gid;
// uninitialized
          RECT rect;
} extrafire[2][2] =
{ { { IDC_LT_EXTRAFIRE1 },
    { IDC_LT_EXTRAFIRE2 },
  },
  { { IDC_RT_EXTRAFIRE1 },
    { IDC_RT_EXTRAFIRE2 },
} };

// MODULE FUNCTIONS-------------------------------------------------------

MODULE INT_PTR CALLBACK ControlsDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);
MODULE INT_PTR CALLBACK GameInfoDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);
MODULE INT_PTR CALLBACK     KybdDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);
MODULE INT_PTR CALLBACK  OpcodesDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);
MODULE INT_PTR CALLBACK     PadsDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);

// CODE-------------------------------------------------------------------

EXPORT void help_gameinfo(void)
{   if (ISQWERTY)
    {   open_subwindow(SUBWINDOW_GAMEINFO, MAKEINTRESOURCE(IDD_GAMEINFO_QWERTY  ), GameInfoDlgProc);
    } elif (showpalladiumkeys1)
    {   open_subwindow(SUBWINDOW_GAMEINFO, MAKEINTRESOURCE(IDD_GAMEINFO_LARGE   ), GameInfoDlgProc);
    } elif (machine == ARCADIA
#ifndef MPT03ONEMERSON
         && arcadia_viewcontrolsas == 1
#endif
    )
    {   open_subwindow(SUBWINDOW_GAMEINFO, MAKEINTRESOURCE(IDD_GAMEINFO_OVERLAYS), GameInfoDlgProc);
        make_tips(SUBWINDOW_GAMEINFO, 40, 0);
        update_overlaytips();
        return;
    } else
    {   open_subwindow(SUBWINDOW_GAMEINFO, MAKEINTRESOURCE(IDD_GAMEINFO_SMALL   ), GameInfoDlgProc);
    }

    if
    (   machine == ARCADIA
     || machine == INSTRUCTOR
     || machine == PONG
     || machine == SELBST
     || machine == MIKIT
     || machines[machine].pvis
    )
    {   make_tips(SUBWINDOW_GAMEINFO, 36, 0);
        update_overlaytips();
}   }

EXPORT void view_controls(void)
{   if (!hostmachines[machine].controls) // eg. CD2650
    {   return; // important!
    }

    view_controls_engine();
    open_subwindow(SUBWINDOW_CONTROLS, MAKEINTRESOURCE(hostmachines[machine].controls), ControlsDlgProc);
    oldcontrolkey = -2;

    switch (machine)
    {
    case  ARCADIA:
        arcadia_update_miniglow();
    acase PIPBUG:
        pipbug_update_miniglows();
    acase INSTRUCTOR:
        redrawscreen(); // to redraw mini-display in controls subwindow
        si50_update_miniglows();
    acase PHUNSY:
    case  SELBST:
    case  MIKIT:
    case  TYPERIGHT:
        redrawscreen(); // to redraw mini-display in controls subwindow
}   }

EXPORT void help_opcodes(void)
{   if (machine == PONG || machine == TYPERIGHT)
    {   return;
    }

#ifdef THOLIN
    open_subwindow(SUBWINDOW_OPCODES, MAKEINTRESOURCE(IDD_OPCODES_THOLIN), OpcodesDlgProc);
#else
    open_subwindow(SUBWINDOW_OPCODES, MAKEINTRESOURCE(IDD_OPCODES       ), OpcodesDlgProc);
#endif
    make_tips(SUBWINDOW_OPCODES, 256, IDC_OPCODE0);
    update_opcodes();
}

EXPORT void help_hostpads(void)
{   TRANSIENT int      i,
                       next;
    TRANSIENT TOOLINFO ti;
    FAST      RECT     therect1,
                       therect2;

    if (machine != ARCADIA && machine != PONG && !machines[machine].pvis)
    {   return;
    }

    switch (joys)
    {
    case 0:
    case 1:   if (viewpadsas2[0] == 0)
              {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPAD_GAMEWARE), PadsDlgProc);
              } else
              {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPAD_LOGITECH), PadsDlgProc);
              }
    adefault: if (viewpadsas2[0] == 0)
              {   if (viewpadsas2[1] == 0)
                  {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPADS_GW_GW), PadsDlgProc);
                  } else
                  {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPADS_GW_LT), PadsDlgProc);
              }   }
              else
              {   if (viewpadsas2[1] == 0)
                  {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPADS_LT_GW), PadsDlgProc);
                  } else
                  {   open_subwindow(SUBWINDOW_HOSTPADS, MAKEINTRESOURCE(IDD_HOSTPADS_LT_LT), PadsDlgProc);
    }         }   }
    make_tips(SUBWINDOW_HOSTPADS, 51, IDC_PADS_LT_1);

    next = 51;
    for (i = 0; i < ((joys == 2) ? 2 : 1); i++)
    {   if (whose[i] == 3)
        {   ti.cbSize   = sizeof(TOOLINFO);
            ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
            ti.hwnd     = subwin[SUBWINDOW_HOSTPADS].hwnd;
            ti.uId      = next++;
            ti.hinst    = InstancePtr;
            if (joys == 0)
            {   ti.lpszText = LLL
                          (   MSG_UNASSIGNEDPADTIP2,
                              "Plug in a host gamepad, then use the\n" \
                              "\"Peripherals|Left/right controller »\" submenu(s)\n" \
                              "to assign this host gamepad to a guest player."
                          ); // this gets copied
            } else
            {   ti.lpszText = LLL
                          (   MSG_UNASSIGNEDPADTIP,
                              "Use the \"Peripherals|Left/right controller »\" submenu(s)\n" \
                              "to assign this host gamepad to a guest player."
                          ); // this gets copied
            }
            GetWindowRect(GetDlgItem(subwin[SUBWINDOW_HOSTPADS].hwnd, (i == 0) ? IDC_LTHOSTPAD : IDC_RTHOSTPAD), &therect1); // gadgets relative to screen
            GetWindowRect(subwin[SUBWINDOW_HOSTPADS].hwnd, &therect2); // window relative to screen
            ti.rect.top    = therect1.top    - therect2.top  - titleheight - 2;
            ti.rect.bottom = therect1.bottom - therect2.top  - titleheight - 2;
            ti.rect.left   = therect1.left   - therect2.left - 3; // was -leftwidth rather than -3
            ti.rect.right  = therect1.right  - therect2.left - 3; // was -leftwidth rather than -3
            SendMessage(subwin[SUBWINDOW_HOSTPADS].tips, TTM_ADDTOOL, 0, (LPARAM) (LPTOOLINFO) &ti);
    }   }

    update_hostpads();
}

EXPORT void help_hostkybd(void)
{   open_subwindow(SUBWINDOW_HOSTKYBD, MAKEINTRESOURCE(viewkybdas2 ? IDD_LAPTOP : IDD_DESKTOP), KybdDlgProc);
    make_tips(SUBWINDOW_HOSTKYBD, SCANCODES, 0);
    update_hostkybd();
}

EXPORT void update_opcodes(void)
{   int      i;
    TOOLINFO ti;

    update_opcodes_engine();

    if (!subwin[SUBWINDOW_OPCODES].hwnd)
    {   return; // important!
    }

    DISCARD SetWindowText(subwin[SUBWINDOW_OPCODES].hwnd, LLL(MSG_HAIL_OPCODES, "Opcodes"));

    for (i = 0; i < 256; i++)
    {   DISCARD SetDlgItemText(subwin[SUBWINDOW_OPCODES].hwnd, IDC_OPCODE0 + i, opcodes[style][i].name);

        make_opcodetip(i, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_OPCODES].hwnd;
        ti.uId      = i;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_OPCODES].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }

EXPORT void update_overlaytips(void)
{   int      i;
    TOOLINFO ti;

    if (!subwin[SUBWINDOW_GAMEINFO].hwnd)
    {   return; // important!
    }

    for (i = 0; i < 32; i++)
    {   make_overlaytip(i, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
        ti.uId      = i;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
    }

    if
    (   machine == ARCADIA
     || machine == PONG
     || machines[machine].pvis
    )
    {   make_overlayspecialtip(keytable[key1].overlay[0], keytable[key1].overlay[1], GUESTKEY_1ST, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
        ti.uId      = 32;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);

        make_overlayspecialtip(keytable[key2].overlay[0], keytable[key2].overlay[1], GUESTKEY_2ND, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
        ti.uId      = 33;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);

        make_overlayspecialtip(keytable[key3].overlay[0], keytable[key3].overlay[1], GUESTKEY_3RD, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
        ti.uId      = 34;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);

        make_overlayspecialtip(keytable[key4].overlay[0], keytable[key4].overlay[1], GUESTKEY_4TH, datatip);
        ti.cbSize   = sizeof(TOOLINFO);
        ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
        ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
        ti.uId      = 35;
        ti.hinst    = InstancePtr;
        ti.lpszText = datatip; // this gets copied
        SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
    }

    if (!showpalladiumkeys1 && machine == ARCADIA
#ifndef MPT03ONEMERSON
         && arcadia_viewcontrolsas == 1
#endif
    )
    {   for (i = 36; i < 40; i++)
        {   make_overlaytip(i, datatip);
            ti.cbSize   = sizeof(TOOLINFO);
            ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
            ti.hwnd     = subwin[SUBWINDOW_GAMEINFO].hwnd;
            ti.uId      = i;
            ti.hinst    = InstancePtr;
            ti.lpszText = datatip; // this gets copied
            SendMessage(subwin[SUBWINDOW_GAMEINFO].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}   }   }

MODULE INT_PTR CALLBACK KybdDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam)
{   TRANSIENT LONG   gid;
    TRANSIENT ULONG  colour;
    TRANSIENT POINT  thepoint;
    TRANSIENT RECT   localrect;
    TRANSIENT int    i,
                     mousex, mousey;
    PERSIST   RECT   candyrect,
                     hostkybdrect[SCANCODES];

    switch (Message)
    {
    case WM_INITDIALOG:
        subwin[SUBWINDOW_HOSTKYBD].hwnd = hwnd;

        DISCARD SetWindowText(hwnd, LLL(          MSG_HAIL_HOSTKYBD, "Host Keyboard"));
        setdlgtext(hwnd, IDL_VIEWKYBDAS,          MSG_VIEWAS,        "View as");
        setdlgtext(hwnd, IDC_VIEWKYBDAS_GUEST,    MSG_GUESTKEYS,     "Guest keys");
        setdlgtext(hwnd, IDC_VIEWKYBDAS_HOST,     MSG_HOSTKEYS,      "Host keys");
        setdlgtext(hwnd, IDC_VIEWKYBDAS_OVERLAYS, MSG_OVERLAYS,      "Overlays");
        setdlgtext(hwnd, IDL_VIEWKYBDAS2,         MSG_VIEWAS,        "View as");
        setdlgtext(hwnd, IDC_VIEWKYBDAS_DESKTOP,  MSG_DESKTOP,       "Desktop");
        setdlgtext(hwnd, IDC_VIEWKYBDAS_LAPTOP,   MSG_LAPTOP,        "Netbook");
        setdlgtext(hwnd, IDL_KYBDLEGEND,          MSG_LEGEND,        "Legend");
        setdlgtext(hwnd, IDL_KYBDLEGEND1,         MSG_KYBDLEGEND_1,  "Left player");
        setdlgtext(hwnd, IDL_KYBDLEGEND2,         MSG_KYBDLEGEND_2,  "Right player");
        setdlgtext(hwnd, IDL_KYBDLEGEND3,         MSG_KYBDLEGEND_3,  "Console");
        setdlgtext(hwnd, IDL_KYBDLEGEND4,         MSG_KYBDLEGEND_4,  "Reserved");
        setdlgtext(hwnd, IDL_KYBDLEGEND5,         MSG_KYBDLEGEND_5,  "Unused");
        setdlgtext(hwnd, IDL_KYBDLEGEND6,         MSG_KYBDLEGEND_6,  "Multiple");
        setdlgtext(hwnd, IDL_KYBDLEGEND7,         MSG_KYBDLEGEND_7,  "Pressed");
        setdlgtext(hwnd, IDL_HOVER3,              MSG_HOVER,         "Hover over a button for more information.");

        if (viewkybdas2 == 1 && language != LANGUAGE_GRE && language != LANGUAGE_POL && language != LANGUAGE_RUS)
        {   DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_PGUP), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_PGDN), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_UP  ), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_DN  ), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_LT  ), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_KYBD_RT  ), WM_SETFONT, (WPARAM) hSmallFont, MAKELPARAM(TRUE, 0));
        }

        DISCARD CheckRadioButton
        (   hwnd,
            IDC_VIEWKYBDAS_GUEST,
            IDC_VIEWKYBDAS_OVERLAYS,
            IDC_VIEWKYBDAS_GUEST + viewkybdas
        );
        DISCARD CheckRadioButton
        (   hwnd,
            IDC_VIEWKYBDAS_DESKTOP,
            IDC_VIEWKYBDAS_LAPTOP,
            IDC_VIEWKYBDAS_DESKTOP + viewkybdas2
        );

        DISCARD GetWindowRect(GetDlgItem(hwnd, IDC_CANDY2), &localrect);
        thepoint.x        = localrect.left;
        thepoint.y        = localrect.top;
        DISCARD ScreenToClient(hwnd, &thepoint);
        candyrect.left    = thepoint.x;
        candyrect.top     = thepoint.y;
        thepoint.x        = localrect.right;
        thepoint.y        = localrect.bottom;
        DISCARD ScreenToClient(hwnd, &thepoint);
        candyrect.right   = thepoint.x;
        candyrect.bottom  = thepoint.y;
        if (candy[2 - 1])
        {   ShowWindow(GetDlgItem(hwnd, IDC_CANDY2), SW_SHOW);
        }

        for (i = 0; i < SCANCODES; i++)
        {   if (keyname[i].gadget != -1)
            {   GetWindowRect(GetDlgItem(hwnd, keyname[i].gadget), &localrect);
                thepoint.x             = localrect.left;
                thepoint.y             = localrect.top;
                DISCARD ScreenToClient(hwnd, &thepoint);
                hostkybdrect[i].left   = thepoint.x;
                hostkybdrect[i].top    = thepoint.y;
                thepoint.x             = localrect.right;
                thepoint.y             = localrect.bottom;
                DISCARD ScreenToClient(hwnd, &thepoint);
                hostkybdrect[i].right  = thepoint.x;
                hostkybdrect[i].bottom = thepoint.y;
        }   }
        // If they move the subwindow later, it doesn't matter.

        move_subwindow(SUBWINDOW_HOSTKYBD);
    return TRUE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        mousex = (int) LOWORD(lParam); // pixels -> dialog units
        mousey = (int) HIWORD(lParam); // pixels -> dialog units
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "X: %d, Y: %d.\n", mousex, mousey);
#endif
        if
        (   mousex >= candyrect.left
         && mousex <= candyrect.right
         && mousey >= candyrect.top
         && mousey <= candyrect.bottom
        )
        {   candy[2 - 1] = TRUE;
            ShowWindow(GetDlgItem(hwnd, IDC_CANDY2), SW_SHOW);
        } else
        {   for (i = 0; i < SCANCODES; i++)
            {   if
                (   keyname[i].gadget != -1
                 && mousex >= hostkybdrect[i].left
                 && mousex <= hostkybdrect[i].right
                 && mousey >= hostkybdrect[i].top
                 && mousey <= hostkybdrect[i].bottom
                )
                {   clicked = i;
                    handle_keydown(i);
                    break;
        }   }   }
    return FALSE;
    case WM_LBUTTONUP:
        ReleaseCapture();
        mousex = (int) LOWORD(lParam); // pixels -> dialog units
        mousey = (int) HIWORD(lParam); // pixels -> dialog units
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "X: %d, Y: %d.\n", mousex, mousey);
#endif
        if (clicked != -1)
        {   KeyMatrix[clicked / 8] &= ~(1 << (clicked % 8));
            keyframes[scan_to_scan(clicked)] = 0;
            clicked = -1;
            DISCARD RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        }
    return FALSE;
    case WM_CTLCOLORSTATIC:
        gid = (LONG) ZGetWindowLong((HWND) lParam, GWL_ID);
        switch (gid)
        {
        case IDL_KYBD_1ST: SetBkColor((HDC) wParam, EMUPEN_RED   ); return (LRESULT) hBrush[EMUBRUSH_RED   ];
        case IDL_KYBD_2ND: SetBkColor((HDC) wParam, EMUPEN_BLUE  ); return (LRESULT) hBrush[EMUBRUSH_BLUE  ];
        case IDL_KYBD_3RD: SetBkColor((HDC) wParam, EMUPEN_GREEN ); return (LRESULT) hBrush[EMUBRUSH_GREEN ];
        case IDL_KYBD_4TH: SetBkColor((HDC) wParam, EMUPEN_WHITE ); return (LRESULT) hBrush[EMUBRUSH_WHITE ];
        case IDL_KYBD_5TH: SetBkColor((HDC) wParam, EMUPEN_GREY  ); return (LRESULT) hBrush[EMUBRUSH_GREY  ];
        case IDL_KYBD_6TH: SetBkColor((HDC) wParam, EMUPEN_PURPLE); return (LRESULT) hBrush[EMUBRUSH_PURPLE];
        case IDL_KYBD_7TH: SetBkColor((HDC) wParam, EMUPEN_ORANGE); return (LRESULT) hBrush[EMUBRUSH_ORANGE];
        default:
            colour = setkybdcolour(gid);
            for (i = 0; i < SCANCODES; i++)
            {   if (keyname[i].gadget == gid && KeyDown((UWORD) (scan_to_scan(i))))
                {   colour = EMUPEN_ORANGE;
                    break; // for speed
            }   }
            SetBkColor((HDC) wParam, colour);
            switch (colour)
            {
            case EMUPEN_RED:    return (LRESULT) hBrush[EMUBRUSH_RED];
            case EMUPEN_BLUE:   return (LRESULT) hBrush[EMUBRUSH_BLUE];
            case EMUPEN_PURPLE: return (LRESULT) hBrush[EMUBRUSH_PURPLE];
            case EMUPEN_WHITE:  return (LRESULT) hBrush[EMUBRUSH_WHITE];
            case EMUPEN_GREEN:  return (LRESULT) hBrush[EMUBRUSH_GREEN];
            case EMUPEN_GREY:   return (LRESULT) hBrush[EMUBRUSH_GREY];
            case EMUPEN_ORANGE: return (LRESULT) hBrush[EMUBRUSH_ORANGE];
            default:            return TRUE;
        }   }
    return TRUE;
    case WM_CLOSE:
        clearkybd();
        DestroyWindow(subwin[SUBWINDOW_HOSTKYBD].hwnd);
        subwin[SUBWINDOW_HOSTKYBD].hwnd = NULL;
        updatemenu(MENUITEM_HOSTKYBD);
    return TRUE;
    case WM_DESTROY:
        subwin[SUBWINDOW_HOSTKYBD].hwnd = NULL;
    return FALSE;
    case WM_COMMAND:
        gid = (int) LOWORD(wParam);
        if (gid >= IDC_VIEWKYBDAS_GUEST && gid <= IDC_VIEWKYBDAS_OVERLAYS)
        {   viewkybdas = gid - IDC_VIEWKYBDAS_GUEST;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWKYBDAS_GUEST,
                IDC_VIEWKYBDAS_OVERLAYS,
                IDC_VIEWKYBDAS_GUEST + viewkybdas
            );
            update_hostkybd();
        } elif (gid >= IDC_VIEWKYBDAS_DESKTOP && gid <= IDC_VIEWKYBDAS_LAPTOP)
        {   viewkybdas2 = gid - IDC_VIEWKYBDAS_DESKTOP;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWKYBDAS_DESKTOP,
                IDC_VIEWKYBDAS_LAPTOP,
                IDC_VIEWKYBDAS_DESKTOP + viewkybdas2
            );
            close_subwindow(SUBWINDOW_HOSTKYBD);
            help_hostkybd();
        } elif (gid == IDC_CANDY2)
        {   candy[2 - 1] = FALSE;
            ShowWindow(GetDlgItem(hwnd, IDC_CANDY2), SW_HIDE);
        }
    return TRUE;
    case WM_MOVE:
        reset_fps();
    return FALSE;
    default:
    return FALSE;
}   }

MODULE INT_PTR CALLBACK PadsDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam)
{   TRANSIENT LONG        gid;
    TRANSIENT ULONG       colour;
    TRANSIENT PAINTSTRUCT localps;
    TRANSIENT RECT        localrect;
    TRANSIENT int         i, j,
                          mousex, mousey;
    TRANSIENT POINT       thepoint;
    PERSIST   RECT        candyrect;
    PERSIST   HICON       localhicon;

    switch (Message)
    {
    case WM_INITDIALOG:
        subwin[SUBWINDOW_HOSTPADS].hwnd = hwnd;

        if (hostcontroller[0] == CONTROLLER_1STDJOY)
        {   if (hostcontroller[1] == CONTROLLER_1STDJOY)
            {   whose[0] = 2; // both
            } else
            {   whose[0] = swapped ? 1 : 0;
        }   }
        elif (hostcontroller[1] == CONTROLLER_1STDJOY)
        {   whose[0] = swapped ? 0 : 1;
        } else
        {   whose[0] = 3; // neither
        }
        if (hostcontroller[0] == CONTROLLER_2NDDJOY)
        {   if (hostcontroller[1] == CONTROLLER_2NDDJOY)
            {   whose[1] = 2; // both
            } else
            {   whose[1] = swapped ? 1 : 0;
        }   }
        elif (hostcontroller[1] == CONTROLLER_2NDDJOY)
        {   whose[1] = swapped ? 0 : 1;
        } else
        {   whose[1] = 3; // neither
        }
        if (hostcontroller[0] == CONTROLLER_TRACKBALL)
        {   if (hostcontroller[1] == CONTROLLER_TRACKBALL)
            {   whosemouse = 2; // both
            } else
            {   whosemouse = swapped ? 1 : 0;
        }   }
        elif (hostcontroller[1] == CONTROLLER_TRACKBALL)
        {   whosemouse = swapped ? 0 : 1;
        } else
        {   whosemouse = 3; // neither
        }

        DISCARD SetWindowText(hwnd, LLL(MSG_HAIL_HOSTPADS, "Host Gamepads/Mouse")); // ideally we would use "Host Gamepad/Mouse" when joy <= 1

        setfont(hwnd, IDL_LEFTPLAYER);
        if (joyname[0])
        {   strcpy(gtempstring, joyname[0]);
        } else
        {   strcpy(gtempstring, LLL(MSG_1STDPAD, "1st digital gamepad"));
        }
        strcat(gtempstring, " (");
        switch (whose[0])
        {
        case  0: strcat(gtempstring, LLL(MSG_LEFTPLAYER , "left player" ));
        acase 1: strcat(gtempstring, LLL(MSG_RIGHTPLAYER, "right player"));
        acase 2: strcat(gtempstring, LLL(MSG_BOTHPLAYERS, "both players"));
        acase 3: strcat(gtempstring, LLL(MSG_UNASSIGNED , "unassigned"  ));
        }
        strcat(gtempstring, ")");
        SetDlgItemText(hwnd, IDL_LEFTPLAYER, gtempstring);

        if (joys == 2)
        {   ShowWindow(GetDlgItem(hwnd, IDC_RTHOSTPAD), SW_SHOW);
            setfont(hwnd, IDL_RIGHTPLAYER);
            if (joyname[1])
            {   strcpy(gtempstring, joyname[1]);
            } else
            {   strcpy(gtempstring, LLL(MSG_2NDDPAD, "2nd digital gamepad"));
            }
            strcat(gtempstring, " (");
            switch (whose[1])
            {
            case  0: strcat(gtempstring, LLL(MSG_LEFTPLAYER , "left player" ));
            acase 1: strcat(gtempstring, LLL(MSG_RIGHTPLAYER, "right player"));
            acase 2: strcat(gtempstring, LLL(MSG_BOTHPLAYERS, "both players"));
            acase 3: strcat(gtempstring, LLL(MSG_UNASSIGNED , "unassigned"  ));
            }
            strcat(gtempstring, ")");
            SetDlgItemText(hwnd, IDL_RIGHTPLAYER, gtempstring);
        }

        setfont(hwnd, IDL_MOUSE);
        strcpy(gtempstring, LLL(MSG_MOUSE, "Mouse"));
        strcat(gtempstring, " (");
        switch (whosemouse)
        {
        case  0: strcat(gtempstring, LLL(MSG_LEFTPLAYER , "left player" ));
        acase 1: strcat(gtempstring, LLL(MSG_RIGHTPLAYER, "right player"));
        acase 2: strcat(gtempstring, LLL(MSG_BOTHPLAYERS, "both players"));
        acase 3: strcat(gtempstring, LLL(MSG_UNASSIGNED , "unassigned"  ));
        }
        strcat(gtempstring, ")");
        SetDlgItemText(hwnd, IDL_MOUSE, gtempstring);

        setdlgtext(hwnd, IDL_VIEWPADSAS,          MSG_VIEWAS,        "View as");
        setdlgtext(hwnd, IDC_VIEWPADSAS_GUEST,    MSG_GUESTKEYS,     "Guest keys");
        setdlgtext(hwnd, IDC_VIEWPADSAS_HOST,     MSG_HOSTKEYS,      "Host keys");
        setdlgtext(hwnd, IDC_VIEWPADSAS_OVERLAYS, MSG_OVERLAYS,      "Overlays");
        setdlgtext(hwnd, IDL_PADSLEGEND,          MSG_LEGEND,        "Legend");
        setdlgtext(hwnd, IDL_PADSLEGEND1,         MSG_KYBDLEGEND_1,  "Left player");
        setdlgtext(hwnd, IDL_PADSLEGEND2,         MSG_KYBDLEGEND_2,  "Right player");
        setdlgtext(hwnd, IDL_PADSLEGEND3,         MSG_KYBDLEGEND_3,  "Console");
        setdlgtext(hwnd, IDL_PADSLEGEND4,         MSG_KYBDLEGEND_4,  "Reserved");
        setdlgtext(hwnd, IDL_PADSLEGEND5,         MSG_KYBDLEGEND_5,  "Unused");
        setdlgtext(hwnd, IDL_PADSLEGEND6,         MSG_KYBDLEGEND_6,  "Multiple");
        setdlgtext(hwnd, IDL_PADSLEGEND7,         MSG_KYBDLEGEND_7,  "Pressed");

        DISCARD CheckRadioButton
        (   hwnd,
            IDC_VIEWPADSAS_GUEST,
            IDC_VIEWPADSAS_OVERLAYS,
            IDC_VIEWPADSAS_GUEST + viewpadsas
        );

        setdlgtext(hwnd, IDL_VIEWPADSAS2, MSG_VIEWAS2, "View as:");
        SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS2), CB_ADDSTRING, (WPARAM) 0, (LPARAM) "Gameware USB Rumble Control");
        SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS2), CB_ADDSTRING, (WPARAM) 0, (LPARAM) "Logitech Dual Action");
        SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS2), CB_SETCURSEL, (WPARAM) viewpadsas2[0], (LPARAM) 0);
        switch (viewpadsas2[0])
        {
        case  0: padicon[0] = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_GAMEWARE));
        acase 1: padicon[0] = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_LOGITECH));
        }
        DISCARD SendMessage(GetDlgItem(hwnd, IDC_LTHOSTPAD), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) padicon[0]);
        ShowWindow(GetDlgItem(hwnd, IDC_LTHOSTPAD), SW_SHOW);

        localhicon = LoadImage(InstancePtr, MAKEINTRESOURCE(memmap_to[memmap].icon), IMAGE_ICON, 32, 32, 0);
        DISCARD SendMessage(GetDlgItem(hwnd, IDL_PADSGLYPH), STM_SETICON, (WPARAM) localhicon, (LPARAM) 0);

        if (joys == 2)
        {   DISCARD GetWindowRect(GetDlgItem(hwnd, IDC_CANDY5), &localrect);
            thepoint.x       = localrect.left;
            thepoint.y       = localrect.top;
            DISCARD ScreenToClient(hwnd, &thepoint);
            candyrect.left   = thepoint.x;
            candyrect.top    = thepoint.y;
            thepoint.x       = localrect.right;
            thepoint.y       = localrect.bottom;
            DISCARD ScreenToClient(hwnd, &thepoint);
            candyrect.right  = thepoint.x;
            candyrect.bottom = thepoint.y;
            if (candy[5 - 1])
            {   ShowWindow(GetDlgItem(hwnd, IDC_CANDY5), SW_SHOW);
            }

            setdlgtext(hwnd, IDL_VIEWPADSAS3, MSG_VIEWAS2, "View as:");
            SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS3), CB_ADDSTRING, (WPARAM) 0, (LPARAM) "Gameware USB Rumble Control");
            SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS3), CB_ADDSTRING, (WPARAM) 0, (LPARAM) "Logitech Dual Action");
            SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS3), CB_SETCURSEL, (WPARAM) viewpadsas2[1], (LPARAM) 0);
            switch (viewpadsas2[1])
            {
            case  0: padicon[1] = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_GAMEWARE));
            acase 1: padicon[1] = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_LOGITECH));
            }
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_RTHOSTPAD), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) padicon[1]);
            ShowWindow(GetDlgItem(hwnd, IDC_RTHOSTPAD), SW_SHOW);
        }

        for (i = 0; i < ((joys == 2) ? 2 : 1); i++)
        {   for (j = 0; j < HOSTPADGADS; j++)
            {   GetWindowRect(GetDlgItem(hwnd, hostpadgad[i][j]), &localrect);
                thepoint.x               = localrect.left;
                thepoint.y               = localrect.top;
                DISCARD ScreenToClient(hwnd, &thepoint);
                hostpadrect[i][j].left   = thepoint.x;
                hostpadrect[i][j].top    = thepoint.y;
                thepoint.x               = localrect.right;
                thepoint.y               = localrect.bottom;
                DISCARD ScreenToClient(hwnd, &thepoint);
                hostpadrect[i][j].right  = thepoint.x;
                hostpadrect[i][j].bottom = thepoint.y;
        }   }
        for (i = 0; i < 3; i++)
        {   GetWindowRect(GetDlgItem(hwnd, hostmousegad[i]), &localrect);
            thepoint.x              = localrect.left;
            thepoint.y              = localrect.top;
            DISCARD ScreenToClient(hwnd, &thepoint);
            hostmouserect[i].left   = thepoint.x;
            hostmouserect[i].top    = thepoint.y;
            thepoint.x              = localrect.right;
            thepoint.y              = localrect.bottom;
            DISCARD ScreenToClient(hwnd, &thepoint);
            hostmouserect[i].right  = thepoint.x;
            hostmouserect[i].bottom = thepoint.y;
        }
        // If they move the subwindow later, it doesn't matter.

        move_subwindow(SUBWINDOW_HOSTPADS);
    return TRUE;
    case WM_CTLCOLORSTATIC:
        gid = (LONG) ZGetWindowLong((HWND) lParam, GWL_ID);
        switch (gid)
        {
        case IDL_PADS_1ST: SetBkColor((HDC) wParam, EMUPEN_RED);    return (LRESULT) hBrush[EMUBRUSH_RED];
        case IDL_PADS_2ND: SetBkColor((HDC) wParam, EMUPEN_BLUE);   return (LRESULT) hBrush[EMUBRUSH_BLUE];
        case IDL_PADS_3RD: SetBkColor((HDC) wParam, EMUPEN_GREEN);  return (LRESULT) hBrush[EMUBRUSH_GREEN];
        case IDL_PADS_4TH: SetBkColor((HDC) wParam, EMUPEN_WHITE);  return (LRESULT) hBrush[EMUBRUSH_WHITE];
        case IDL_PADS_5TH: SetBkColor((HDC) wParam, EMUPEN_GREY);   return (LRESULT) hBrush[EMUBRUSH_GREY];
        case IDL_PADS_6TH: SetBkColor((HDC) wParam, EMUPEN_PURPLE); return (LRESULT) hBrush[EMUBRUSH_PURPLE];
        case IDL_PADS_7TH: SetBkColor((HDC) wParam, EMUPEN_ORANGE); return (LRESULT) hBrush[EMUBRUSH_ORANGE];
        case IDC_PADS_LT_5:
        case IDC_PADS_LT_6:
        case IDC_PADS_LT_A:
            if (whose[0] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_LT_5 && (jf[0] & JOYA       ))
             || (gid == IDC_PADS_LT_6 && (jf[0] & JOYB       ))
             || (gid == IDC_PADS_LT_A && (jf[0] & JOYSTART   ))
            )
            {   colour = EMUPEN_ORANGE;
            } else
            {   colour = EMUPEN_GREEN;
            }
        acase IDC_PADS_LT_7:
        case  IDC_PADS_LT_8:
        case  IDC_PADS_LT_B:
            if (whose[0] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_LT_7 && (jf[0] & JOYAUTOFIRE))
             || (gid == IDC_PADS_LT_8 && (jf[0] & JOYPAUSE   ))
             || (gid == IDC_PADS_LT_B && (jf[0] & JOYRESET   ))
            )
            {   colour = EMUPEN_ORANGE;
            } else
            {   colour = EMUPEN_WHITE;
            }
        acase IDC_PADS_RT_5:
        case  IDC_PADS_RT_6:
        case  IDC_PADS_RT_A:
            if (whose[1] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_RT_5 && (jf[1] & JOYA       ))
             || (gid == IDC_PADS_RT_6 && (jf[1] & JOYB       ))
             || (gid == IDC_PADS_RT_A && (jf[1] & JOYSTART   ))
            )
            {   colour = EMUPEN_ORANGE;
            } else
            {   colour = EMUPEN_GREEN;
            }
        acase IDC_PADS_RT_7:
        case  IDC_PADS_RT_8:
        case  IDC_PADS_RT_B:
            if (whose[1] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_RT_7 && (jf[1] & JOYAUTOFIRE))
             || (gid == IDC_PADS_RT_8 && (jf[1] & JOYPAUSE   ))
             || (gid == IDC_PADS_RT_B && (jf[1] & JOYRESET   ))
            )
            {   colour = EMUPEN_ORANGE;
            } else
            {   colour = EMUPEN_WHITE;
            }
        acase IDC_PADS_LT_AUP2:
        case  IDC_PADS_LT_ADN2:
        case  IDC_PADS_LT_ALT2:
        case  IDC_PADS_LT_ART2:
        case  IDC_PADS_RT_AUP2:
        case  IDC_PADS_RT_ADN2:
        case  IDC_PADS_RT_ALT2:
        case  IDC_PADS_RT_ART2:
            colour = EMUPEN_GREY;
        acase IDC_PADS_LT_DUP:
        case  IDC_PADS_LT_DDN:
        case  IDC_PADS_LT_DLT:
        case  IDC_PADS_LT_DRT:
        case  IDC_PADS_LT_AUP:
        case  IDC_PADS_LT_ADN:
        case  IDC_PADS_LT_ALT:
        case  IDC_PADS_LT_ART:
            if (whose[0] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   ((gid == IDC_PADS_LT_DUP || gid == IDC_PADS_LT_AUP) && jy[0] <=  64)
             || ((gid == IDC_PADS_LT_DDN || gid == IDC_PADS_LT_ADN) && jy[0] >= 192)
             || ((gid == IDC_PADS_LT_DLT || gid == IDC_PADS_LT_ALT) && jx[0] <=  64)
             || ((gid == IDC_PADS_LT_DRT || gid == IDC_PADS_LT_ART) && jx[0] >= 192)
            )
            {   colour = EMUPEN_ORANGE;
            } elif (whose[0] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[0] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_RT_DUP:
        case  IDC_PADS_RT_DDN:
        case  IDC_PADS_RT_DLT:
        case  IDC_PADS_RT_DRT:
        case  IDC_PADS_RT_AUP:
        case  IDC_PADS_RT_ADN:
        case  IDC_PADS_RT_ALT:
        case  IDC_PADS_RT_ART:
            if (whose[1] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   ((gid == IDC_PADS_RT_DUP || gid == IDC_PADS_RT_AUP) && jy[1] <=  64)
             || ((gid == IDC_PADS_RT_DDN || gid == IDC_PADS_RT_ADN) && jy[1] >= 192)
             || ((gid == IDC_PADS_RT_DLT || gid == IDC_PADS_RT_ALT) && jx[1] <=  64)
             || ((gid == IDC_PADS_RT_DRT || gid == IDC_PADS_RT_ART) && jx[1] >= 192)
            )
            {   colour = EMUPEN_ORANGE;
            } elif (whose[1] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[1] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_LT_1:
        case IDC_PADS_LT_2:
        case IDC_PADS_LT_3:
        case IDC_PADS_LT_4:
            if (whose[0] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_LT_1 && (jf[0] & joyfires[button[0][0] - 1]))
             || (gid == IDC_PADS_LT_2 && (jf[0] & joyfires[button[0][1] - 1]))
             || (gid == IDC_PADS_LT_3 && (jf[0] & joyfires[button[0][2] - 1]))
             || (gid == IDC_PADS_LT_4 && (jf[0] & joyfires[button[0][3] - 1]))
            )
            {   colour = EMUPEN_ORANGE;
            } elif (whose[0] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[0] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_RT_1:
        case IDC_PADS_RT_2:
        case IDC_PADS_RT_3:
        case IDC_PADS_RT_4:
            if (whose[1] == 3)
            {   colour = EMUPEN_GREY;
            } elif
            (   (gid == IDC_PADS_RT_1 && (jf[1] & joyfires[button[1][0] - 1]))
             || (gid == IDC_PADS_RT_2 && (jf[1] & joyfires[button[1][1] - 1]))
             || (gid == IDC_PADS_RT_3 && (jf[1] & joyfires[button[1][2] - 1]))
             || (gid == IDC_PADS_RT_4 && (jf[1] & joyfires[button[1][3] - 1]))
            )
            {   colour = EMUPEN_ORANGE;
            } elif (whose[1] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[1] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_LT_11:
        case IDC_PADS_LT_12:
            if (whose[0] == 3)
            {   colour = EMUPEN_GREY;
            } elif (jf[0] & JOYFIRE1)
            {   colour = EMUPEN_ORANGE;
            } elif (whose[0] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[0] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_RT_11:
        case IDC_PADS_RT_12:
            if (whose[1] == 3)
            {   colour = EMUPEN_GREY;
            } elif (jf[1] & JOYFIRE1)
            {   colour = EMUPEN_ORANGE;
            } elif (whose[1] == 2)
            {   colour = EMUPEN_PURPLE;
            } else
            {   colour = (whose[1] ? EMUPEN_BLUE : EMUPEN_RED);
            }
        acase IDC_PADS_LTMOUSE:
            if   (whosemouse == 3) colour = EMUPEN_GREY;
            elif (lmb            ) colour = EMUPEN_ORANGE;
            elif (whosemouse == 2) colour = EMUPEN_PURPLE;
            else                   colour = (whosemouse ? EMUPEN_BLUE : EMUPEN_RED);
        acase IDC_PADS_MDMOUSE:
            if   (whosemouse == 3) colour = EMUPEN_GREY;
            elif (mmb)             colour = EMUPEN_ORANGE;
            elif (whosemouse == 2) colour = EMUPEN_PURPLE;
            else                   colour = (whosemouse ? EMUPEN_BLUE : EMUPEN_RED);
        acase IDC_PADS_RTMOUSE:
            if   (!guestrmb      ) colour = EMUPEN_WHITE;
            elif (whosemouse == 3) colour = EMUPEN_GREY;
            elif (rmb            ) colour = EMUPEN_ORANGE;
            elif (whosemouse == 2) colour = EMUPEN_PURPLE;
            else                   colour = (whosemouse ? EMUPEN_BLUE : EMUPEN_RED);
        }

        SetBkColor((HDC) wParam, colour);
        switch (colour)
        {
        case  EMUPEN_RED:    return (LRESULT) hBrush[EMUBRUSH_RED];
        acase EMUPEN_BLUE:   return (LRESULT) hBrush[EMUBRUSH_BLUE];
        acase EMUPEN_PURPLE: return (LRESULT) hBrush[EMUBRUSH_PURPLE];
        acase EMUPEN_WHITE:  return (LRESULT) hBrush[EMUBRUSH_WHITE];
        acase EMUPEN_GREEN:  return (LRESULT) hBrush[EMUBRUSH_GREEN];
        acase EMUPEN_GREY:   return (LRESULT) hBrush[EMUBRUSH_GREY];
        acase EMUPEN_ORANGE: return (LRESULT) hBrush[EMUBRUSH_ORANGE];
        adefault:            return TRUE;
        }
    // no need for acase
    case WM_PAINT:
        DISCARD BeginPaint(hwnd, &localps);
        update_hostpads();
        DISCARD EndPaint(hwnd, &localps);
    return FALSE;
    case WM_CLOSE:
        softpad[0] = softpad[1] = 0;
        if (padicon[0])
        {   DeleteObject(padicon[0]);
            padicon[0] = NULL;
        }
        if (padicon[1])
        {   DeleteObject(padicon[1]);
            padicon[1] = NULL;
        }
        DestroyWindow(subwin[SUBWINDOW_HOSTPADS].hwnd);
        subwin[SUBWINDOW_HOSTPADS].hwnd = NULL;
        updatemenu(MENUITEM_HOSTPADS);
    return TRUE;
    case WM_DESTROY:
        DeleteObject(localhicon);
        subwin[SUBWINDOW_HOSTPADS].hwnd = NULL;
    return FALSE;
    case WM_COMMAND:
        gid = (int) LOWORD(wParam);
        if (gid == IDC_CANDY5)
        {   candy[5 - 1] = FALSE;
            ShowWindow(GetDlgItem(hwnd, IDC_CANDY5), SW_HIDE);
        } elif (gid >= IDC_VIEWPADSAS_GUEST && gid <= IDC_VIEWPADSAS_OVERLAYS)
        {   viewpadsas = gid - IDC_VIEWPADSAS_GUEST;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWPADSAS_GUEST,
                IDC_VIEWPADSAS_OVERLAYS,
                IDC_VIEWPADSAS_GUEST + viewpadsas
            );
            update_hostpads();
        } elif (gid == IDC_VIEWPADSAS2)
        {   if (HIWORD(wParam) == CBN_SELENDOK)
            {   viewpadsas2[0] = (int) SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS2), CB_GETCURSEL, 0, 0);
                reopen_subwindow(SUBWINDOW_HOSTPADS);
        }   }
        elif (gid == IDC_VIEWPADSAS3)
        {   // assert(joys == 2);
            if (HIWORD(wParam) == CBN_SELENDOK)
            {   viewpadsas2[1] = (int) SendMessage(GetDlgItem(hwnd, IDC_VIEWPADSAS3), CB_GETCURSEL, 0, 0);
                reopen_subwindow(SUBWINDOW_HOSTPADS);
        }   }
    return TRUE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        mousex = (int) LOWORD(lParam); // pixels -> dialog units
        mousey = (int) HIWORD(lParam); // pixels -> dialog units
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "X: %d, Y: %d.\n", mousex, mousey);
#endif
        softpad[0] = softpad[1] = 0;
        if
        (   joys   == 2
         && mousex >= candyrect.left
         && mousex <= candyrect.right
         && mousey >= candyrect.top
         && mousey <= candyrect.bottom
        )
        {   candy[5 - 1] = TRUE;
            ShowWindow(GetDlgItem(hwnd, IDC_CANDY5), SW_SHOW);
        } else
        {   for (i = 0; i < joys; i++)
            {   for (j = 0; j < HOSTPADGADS; j++)
                {   if
                    (   mousex >= hostpadrect[i][j].left
                     && mousex <= hostpadrect[i][j].right
                     && mousey >= hostpadrect[i][j].top
                     && mousey <= hostpadrect[i][j].bottom
                    )
                    {   switch (j)
                        {
                        case   0:                   softpad[i] = joyfires[button[i][0] - 1]; // IDC_PADS_xT_1
                        acase  1:                   softpad[i] = joyfires[button[i][1] - 1]; // IDC_PADS_xT_2
                        acase  2:                   softpad[i] = joyfires[button[i][2] - 1]; // IDC_PADS_xT_3
                        acase  3:                   softpad[i] = joyfires[button[i][3] - 1]; // IDC_PADS_xT_4
                        acase  4:                   softpad[i] = JOYA;                       // IDC_PADS_xT_5
                        acase  5:                   softpad[i] = JOYB;                       // IDC_PADS_xT_6
                        acase  6:                   softpad[i] = JOYAUTOFIRE;                // IDC_PADS_xT_7
                        acase  7:                   softpad[i] = JOYPAUSE;                   // IDC_PADS_xT_8
                        acase  8:                   softpad[i] = JOYSTART;                   // IDC_PADS_xT_A
                        acase  9:                   softpad[i] = JOYRESET;                   // IDC_PADS_xT_B
                        acase 10: case 11:          softpad[i] = JOYFIRE1;
                        acase 12: case 16: case 20: softpad[i] = JOYUP;
                        acase 13: case 17: case 21: softpad[i] = JOYDOWN;
                        acase 14: case 18: case 22: softpad[i] = JOYLEFT;
                        acase 15: case 19: case 23: softpad[i] = JOYRIGHT;
            }   }   }   }
            if (whose[0] == 3) softpad[0] = 0;
            if (whose[1] == 3) softpad[1] = 0;

            if (whosemouse != 3)
            {   for (i = 0; i < 3; i++)
                {   if
                    (   mousex >= hostmouserect[i].left
                     && mousex <= hostmouserect[i].right
                     && mousey >= hostmouserect[i].top
                     && mousey <= hostmouserect[i].bottom
                    )
                    {   switch (i)
                        {
                        case  0:               lmb = TRUE; // IDC_PADS_LTMOUSE
                        acase 1:               mmb = TRUE; // IDC_PADS_MDMOUSE
                        acase 2: if (guestrmb) rmb = TRUE; // IDC_PADS_RTMOUSE
                        }
                        update_hostpads();
        }   }   }   }
    return FALSE;
    case WM_LBUTTONUP:
        ReleaseCapture();
        softpad[0] = softpad[1] = 0;
        lmb = mmb = rmb = FALSE;
        update_hostpads();
    return FALSE;
    case WM_MOVE:
        reset_fps();
    return FALSE;
    default:
    return FALSE;
}   }

MODULE INT_PTR CALLBACK ControlsDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam)
{   TRANSIENT PAINTSTRUCT localps;
    TRANSIENT LONG        gid;
    TRANSIENT int         mousex, mousey,
                          oldviewcontrolsas,
                          whichkey;

    switch (Message)
    {
    case WM_INITDIALOG:
        subwin[SUBWINDOW_CONTROLS].hwnd = hwnd;

        DISCARD SetWindowText(hwnd, LLL(MSG_HAIL_CONTROLS, "Guest Controls"));
        switch (machine)
        {
        case ARCADIA:
            setdlgtext(hwnd, IDL_VIEWCONTROLSAS, MSG_VIEWAS, "View as");
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWCONTROLSAS_EMERSON,
                IDC_VIEWCONTROLSAS_PALLADIUM,
                IDC_VIEWCONTROLSAS_EMERSON + arcadia_viewcontrolsas
            );
            setdlgtext(hwnd, IDC_LARGEIMAGE,     MSG_LARGEIMAGE, "Large image?");
            DISCARD SendMessage
            (   GetDlgItem(hwnd, IDC_LARGEIMAGE),
                BM_SETCHECK,
                arcadia_bigctrls ? BST_CHECKED : BST_UNCHECKED,
                0
            );
            switch (arcadia_viewcontrolsas)
            {
            case  0: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ?   IDB_CONTROLS_EMERSON_BIG :   IDB_CONTROLS_EMERSON_SML));
            acase 1: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ?     IDB_CONTROLS_MPT03_BIG :     IDB_CONTROLS_MPT03_SML));
            acase 2: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ? IDB_CONTROLS_PALLADIUM_BIG : IDB_CONTROLS_PALLADIUM_SML));
            }
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
        acase INTERTON:
            setdlgtext(hwnd, IDC_LARGEIMAGE,     MSG_LARGEIMAGE, "Large image?");
            DISCARD SendMessage
            (   GetDlgItem(hwnd, IDC_LARGEIMAGE),
                BM_SETCHECK,
                interton_bigctrls ? BST_CHECKED : BST_UNCHECKED,
                0
            );
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(interton_bigctrls ? IDB_CONTROLS_INTERTON_BIG : IDB_CONTROLS_INTERTON_SML));
        acase ELEKTOR:
            setdlgtext(hwnd, IDC_LARGEIMAGE,     MSG_LARGEIMAGE, "Large image?");
            DISCARD SendMessage
            (   GetDlgItem(hwnd, IDC_LARGEIMAGE),
                BM_SETCHECK,
                elektor_bigctrls ? BST_CHECKED : BST_UNCHECKED,
                0
            );
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(elektor_bigctrls ? IDB_CONTROLS_ELEKTOR_BIG : IDB_CONTROLS_ELEKTOR_SML));
        acase PIPBUG:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_PIPBUG));
        acase BINBUG:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_BINBUG));
        acase INSTRUCTOR:
            setdlgtext(hwnd, IDC_LARGEIMAGE,     MSG_LARGEIMAGE, "Large image?");
            DISCARD SendMessage
            (   GetDlgItem(hwnd, IDC_LARGEIMAGE),
                BM_SETCHECK,
                si50_bigctrls ? BST_CHECKED : BST_UNCHECKED,
                0
            );
         /* if (si50_bigctrls)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_SI50_BIG));
            } else
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_SI50_SML));
            } */
        acase PONG:
            if (memmap == MEMMAP_8550)
            {   setdlgtext(hwnd, IDL_VIEWCONTROLSAS, MSG_VIEWAS,     "View as");
                DISCARD CheckRadioButton
                (   hwnd,
                    IDC_VIEWCONTROLSAS_INTERTON3000,
                    IDC_VIEWCONTROLSAS_SHEEN,
                    pong8550_viewcontrolsas ? IDC_VIEWCONTROLSAS_SHEEN : IDC_VIEWCONTROLSAS_INTERTON3000
                );
                if (pong8550_viewcontrolsas == 0)
                {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_INTERTON3000));
                } else
                {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_SHEEN       ));
                }
                DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
            } elif (memmap == MEMMAP_8600)
            {   setdlgtext(hwnd, IDL_VIEWCONTROLSAS, MSG_VIEWAS, "View as");
                DISCARD CheckRadioButton
                (   hwnd,
                    IDC_VIEWCONTROLSAS_TELSTAR,
                    IDC_VIEWCONTROLSAS_TELEJOGO,
                    pong8600_viewcontrolsas ? IDC_VIEWCONTROLSAS_TELEJOGO : IDC_VIEWCONTROLSAS_TELSTAR
                );
                if (pong8600_viewcontrolsas == 0)
                {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TELSTAR));
                } else
                {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TELEJOGO));
                }
                DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
            }
        acase MALZAK:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_MALZAK));
        acase ZACCARIA:
            if (memmap == MEMMAP_ASTROWARS)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_ASTROWARS));
            } elif (memmap == MEMMAP_GALAXIA)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_GALAXIA));
            } elif (memmap == MEMMAP_LASERBATTLE || memmap == MEMMAP_LAZARIAN)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_LASERBATTLE));
            }
        acase MIKIT:
            setdlgtext(hwnd, IDC_LARGEIMAGE, MSG_LARGEIMAGE, "Large image?");
            DISCARD SendMessage
            (   GetDlgItem(hwnd, IDC_LARGEIMAGE),
                BM_SETCHECK,
                mikit_bigctrls ? BST_CHECKED : BST_UNCHECKED,
                0
            );
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_MIKIT_SML));
     /* acase TWIN:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TWIN));
        acase PHUNSY:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_PHUNSY));
        acase SELBST:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_SELBST));
        acase TYPERIGHT:
            controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TYPERIGHT)); */
        }

        if
        (   machine == ARCADIA
         || machines[machine].pvis
         || machine == BINBUG
         || machine == INSTRUCTOR
         || machine == PHUNSY
         || machine == SELBST
         || machine == MIKIT
         || machine == PONG
        )
        {   if (machine == BINBUG)
            {   setdlgtext(hwnd, IDL_HOVER7            , MSG_HOVER             , "Hover over a button for more information.");
            } else
            {   setdlgtext(hwnd, IDL_HOVER7            , MSG_CONTROLS_HOVER    , "Hover over a button for more information.\n" \
                                                                                 "Left-click to press a button.\n" \
                                                                                 "Right-click to redefine a button.");
            }
            if (machines[machine].coinop || machine == PONG)
            {   setdlgtext(hwnd, IDL_CONTROLS_OVERLAY  , MSG_CONTROLS_OVERLAY2, "Overlay/guest key:");
            } else
            {   setdlgtext(hwnd, IDL_CONTROLS_OVERLAY  , MSG_CONTROLS_OVERLAY , "Overlay:");
                setdlgtext(hwnd, IDL_CONTROLS_GUESTKEY , MSG_CONTROLS_GUESTKEY, "Guest key:");
            }
            setdlgtext(hwnd, IDL_CONTROLS_HOSTKEY  , MSG_CONTROLS_HOSTKEY  , "Host key(s):");
            setdlgtext(hwnd, IDL_CONTROLS_HOSTPAD  , MSG_CONTROLS_HOSTPAD  , "Host gamepad button(s):");
            setdlgtext(hwnd, IDL_CONTROLS_HOSTMOUSE, MSG_CONTROLS_HOSTMOUSE, "Host mouse button(s):");
        }

        move_subwindow(SUBWINDOW_CONTROLS);
    return FALSE;
    case WM_ACTIVATE:
        do_autopause(wParam, lParam);
    acase WM_COMMAND:
        gid = (int) LOWORD(wParam);
        if (gid >= IDC_VIEWCONTROLSAS_EMERSON && gid <= IDC_VIEWCONTROLSAS_PALLADIUM)
        {   // assert(machine == ARCADIA);
            oldviewcontrolsas = arcadia_viewcontrolsas;
            arcadia_viewcontrolsas = gid - IDC_VIEWCONTROLSAS_EMERSON;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWCONTROLSAS_EMERSON,
                IDC_VIEWCONTROLSAS_PALLADIUM,
                IDC_VIEWCONTROLSAS_EMERSON + arcadia_viewcontrolsas
            );
            switch (arcadia_viewcontrolsas)
            {
            case  0: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ?   IDB_CONTROLS_EMERSON_BIG :   IDB_CONTROLS_EMERSON_SML));
            acase 1: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ?     IDB_CONTROLS_MPT03_BIG :     IDB_CONTROLS_MPT03_SML));
            acase 2: controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(arcadia_bigctrls ? IDB_CONTROLS_PALLADIUM_BIG : IDB_CONTROLS_PALLADIUM_SML));
            }
            if
            (   (arcadia_viewcontrolsas == 1 && oldviewcontrolsas != 1)
             || (arcadia_viewcontrolsas != 1 && oldviewcontrolsas == 1)
            )
            {   close_subwindow(SUBWINDOW_CONTROLS);
                fix_keyrects();
                view_controls();
                if (subwin[SUBWINDOW_GAMEINFO].hwnd)
                {   close_subwindow(SUBWINDOW_GAMEINFO);
                    help_gameinfo();
                }
                return TRUE;
            } else
            {   DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
                fix_keyrects();
                return FALSE;
        }   }
        elif (gid >= IDC_VIEWCONTROLSAS_INTERTON3000 && gid <= IDC_VIEWCONTROLSAS_SHEEN)
        {   pong8550_viewcontrolsas = gid - IDC_VIEWCONTROLSAS_INTERTON3000;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWCONTROLSAS_INTERTON3000,
                IDC_VIEWCONTROLSAS_SHEEN,
                pong8550_viewcontrolsas ? IDC_VIEWCONTROLSAS_SHEEN : IDC_VIEWCONTROLSAS_INTERTON3000
            );
            if (pong8550_viewcontrolsas == 0)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_INTERTON3000));
            } else
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_SHEEN       ));
            }
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
            // assert(machine == PONG);
            fix_keyrects();
            return FALSE; // important!
        } elif (gid >= IDC_VIEWCONTROLSAS_TELSTAR && gid <= IDC_VIEWCONTROLSAS_TELEJOGO)
        {   pong8600_viewcontrolsas = gid - IDC_VIEWCONTROLSAS_TELSTAR;
            DISCARD CheckRadioButton
            (   hwnd,
                IDC_VIEWCONTROLSAS_TELSTAR,
                IDC_VIEWCONTROLSAS_TELEJOGO,
                pong8600_viewcontrolsas ? IDC_VIEWCONTROLSAS_TELEJOGO : IDC_VIEWCONTROLSAS_TELSTAR
            );
            if (pong8600_viewcontrolsas == 0)
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TELSTAR));
            } else
            {   controlsicon = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_CONTROLS_TELEJOGO));
            }
            DISCARD SendMessage(GetDlgItem(hwnd, IDC_CONTROLS), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) controlsicon);
            // assert(machine == PONG);
            fix_keyrects();
            return FALSE; // important!
        } elif (gid == IDC_LARGEIMAGE)
        {   switch (machine)
            {
            case  ARCADIA:     arcadia_bigctrls = (SendMessage(GetDlgItem(hwnd, IDC_LARGEIMAGE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? TRUE : FALSE;
            acase INTERTON:   interton_bigctrls = (SendMessage(GetDlgItem(hwnd, IDC_LARGEIMAGE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? TRUE : FALSE;
            acase ELEKTOR:     elektor_bigctrls = (SendMessage(GetDlgItem(hwnd, IDC_LARGEIMAGE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? TRUE : FALSE;
            acase MIKIT:         mikit_bigctrls = (SendMessage(GetDlgItem(hwnd, IDC_LARGEIMAGE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? TRUE : FALSE;
            acase INSTRUCTOR:     si50_bigctrls = (SendMessage(GetDlgItem(hwnd, IDC_LARGEIMAGE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? TRUE : FALSE;
            }
            close_subwindow(SUBWINDOW_CONTROLS);
            fix_keyrects();
            view_controls();
        }
    return TRUE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        mousex = (int) LOWORD(lParam); // pixels -> dialog units
        mousey = (int) HIWORD(lParam); // pixels -> dialog units
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "X: %d, Y: %d.\n", mousex, mousey);
#endif
        if (recmode != RECMODE_PLAY)
        {   SetCapture(hwnd);
            controls_mousedown(controls_getkey(mousex, mousey));
        }
    acase WM_LBUTTONUP:
        ReleaseCapture();
        controls_mouseup();
    acase WM_RBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
        mousex = (int) LOWORD(lParam); // pixels -> dialog units
        mousey = (int) HIWORD(lParam); // pixels -> dialog units
        SetCapture(hwnd);
        whichkey = controls_getkey(mousex, mousey);
        if (whichkey != -1 && keyinfo[whichkeyrect][whichkey].to_keypad != -1)
        {   if (keyinfo[whichkeyrect][whichkey].player == -1)
            {   temp_console[keyinfo[whichkeyrect][whichkey].to_keypad] =
                     console[keyinfo[whichkeyrect][whichkey].to_keypad];
                subreq(keyinfo[whichkeyrect][whichkey].to_keypad, 2);
                     console[keyinfo[whichkeyrect][whichkey].to_keypad] =
                temp_console[keyinfo[whichkeyrect][whichkey].to_keypad];
            } else
            {   temp_keypads[keyinfo[whichkeyrect][whichkey].player][keyinfo[whichkeyrect][whichkey].to_keypad] =
                keytable[keyinfo[whichkeyrect][whichkey].to_keypad].keypads[keyinfo[whichkeyrect][whichkey].player];
                subreq(keyinfo[whichkeyrect][whichkey].to_keypad, keyinfo[whichkeyrect][whichkey].player);
                keytable[keyinfo[whichkeyrect][whichkey].to_keypad].keypads[keyinfo[whichkeyrect][whichkey].player] =
                temp_keypads[keyinfo[whichkeyrect][whichkey].player][keyinfo[whichkeyrect][whichkey].to_keypad];
            }
            update_controlstip(TRUE);
        }
    acase WM_RBUTTONUP:
        ReleaseCapture();
    acase WM_CLOSE:
        softctrl = softlshift = softrshift = FALSE;
        if (controlsicon)
        {   DeleteObject(controlsicon);
            controlsicon = NULL;
        }
        DestroyWindow(hwnd);
        subwin[SUBWINDOW_CONTROLS].hwnd = NULL;
        updatemenu(MENUITEM_CONTROLS);
    acase WM_PAINT:
        BeginPaint(hwnd, &localps);
        switch (machine)
        {
        case  ARCADIA:
            arcadia_update_miniglow();
        acase PIPBUG:
            pipbug_update_miniglows();
        acase INSTRUCTOR:
            updatescreen(); // to update mini-display in controls subwindow
            si50_update_miniglows();
        acase PHUNSY:
        case  SELBST:
        case  MIKIT:
        case  TYPERIGHT:
            updatescreen(); // to update mini-display in controls subwindow
        }
        DISCARD EndPaint(hwnd, &localps);
    return FALSE; // important!
    case WM_MOVE:
        reset_fps();
    return FALSE;
    default:
    return FALSE;
    }
    return TRUE;
}

MODULE INT_PTR CALLBACK GameInfoDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam)
{   TRANSIENT PAINTSTRUCT localps;
    TRANSIENT RECT        localrect;
    TRANSIENT POINT       thepoint;
    TRANSIENT LONG        gid;
    TRANSIENT int         i, j, k,
                          mousex, mousey;
    PERSIST   HICON       localhicon1,
                          localhicon2 = NULL,
                          localhicon3 = NULL,
                          localhicon4 = NULL;

    switch (Message)
    {
    case WM_INITDIALOG:
        subwin[SUBWINDOW_GAMEINFO].hwnd = hwnd;

        DISCARD SetWindowText(hwnd, LLL(        MSG_HAIL_INFO,         "Game Information"));
        setdlgtext(hwnd, IDC_AUTOSENSE_LEFT,    MSG_LEFT,              "Left");
        setdlgtext(hwnd, IDC_AUTOSENSE_RIGHT,   MSG_RIGHT,             "Right");
        setdlgtext(hwnd, IDL_GAMEINFOLEGEND,    MSG_LEGEND,            "Legend");
        setdlgtext(hwnd, IDL_AUTOLABEL1,        MSG_INFO_NAME,         "Game name:");
        setdlgtext(hwnd, IDL_AUTOLABEL2,        MSG_INFO_CREDITS,      "Credits, Year:");
        setdlgtext(hwnd, IDL_AUTOLABEL3,        MSG_INFO_REFERENCE,    "Reference:");
        setdlgtext(hwnd, IDL_AUTOLABEL4,        MSG_INFO_MACHINE,      "Machine:");
        setdlgtext(hwnd, IDL_AUTOLABEL5,        MSG_INFO_SIZE,         "Size:");
        setfont(   hwnd, IDL_AUTOLABEL6);
        SetDlgItemText(hwnd, IDL_AUTOLABEL6, "CRC32/64:");
        setdlgtext(hwnd, IDL_AUTOLABEL7,        MSG_INFO_COMPLANG,     "Language:");
        setdlgtext(hwnd, IDL_AUTOLABEL8,        MSG_INFO_ADDRESS,      "Start address:");
        setdlgtext(hwnd, IDL_AUTOLABEL9,        MSG_INFO_VARIANT,      "Current variant:"),
        setdlgtext(hwnd, IDL_1STBUTTON,         MSG_1STBUTTON,         "1st button");
        setdlgtext(hwnd, IDL_2NDBUTTON,         MSG_2NDBUTTON,         "2nd button");
        setdlgtext(hwnd, IDL_3RDBUTTON,         MSG_3RDBUTTON,         "3rd button");
        setdlgtext(hwnd, IDL_4THBUTTON,         MSG_4THBUTTON,         "4th button");
        if (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR)
        {   setdlgtext(hwnd, IDL_GAMEINFO_PRESSED2, MSG_KYBDLEGEND_7,  "Pressed");
            setdlgtext(hwnd, IDL_HOVER,         MSG_GAMEINFO_HOVER,    "Hover over a button for more information." \
                                                                       " Left-click to press a button.");
        } else
        {   SetDlgItemText(hwnd, IDL_GAMEINFO_PRESSED2, "-");
            setdlgtext(hwnd, IDL_HOVER,         MSG_HOVER,             "Hover over a button for more information.");
        }
        setdlgtext(hwnd, IDC_SHOWPALLADIUMKEYS, MSG_SHOWPALLADIUMKEYS, "Show Palladium keys?");
        for (i = 0; i < GAMEINFOLINES; i++)
        {   setfont(hwnd, IDC_AUTOSENSE1 + i);
            DISCARD SetDlgItemText(hwnd, IDC_AUTOSENSE1 + i, autotext[i]);
        }
        SetDlgItemText(hwnd, IDC_PGMINFO, pgmtext);

        if (!showpalladiumkeys1 && machine == ARCADIA
#ifndef MPT03ONEMERSON
         && arcadia_viewcontrolsas == 1
#endif
        )
        {   switch (whichgame)
            {
            case ALIENINVPOS:
            case ALIENINV1POS:
            case ALIENINV2POS:
            case ALIENINV3POS:
            case ALIENINV4POS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_ALIENINVADER    )); // this is actually the Alien Armada overlay
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            acase AUTORACEPOS:
            case AUTORACEODPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_AUTORACE        ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_AUTORACE        ));
            acase A_BOWLINGPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_3DBOWLING       ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_3DBOWLING       ));
            acase A_BOXINGPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BOXING          ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BOXING          ));
            acase GRIDIRON1POS:
            case GRIDIRON2POS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_AMERICANFOOTBALL));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_AMERICANFOOTBALL));
            acase BASEBALLPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BASEBALL        ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BASEBALL        ));
            acase A_BASKETBALLPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BASKETBALL      ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BASKETBALL      ));
            acase A_BLACKJACKPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BLACKJACKPOKER  ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BLACKJACKPOKER  ));
            acase BREAKAWAYPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_BREAKAWAY       ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            acase A_CAPTUREPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CAPTURE         ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CAPTURE         ));
            acase CATTRAXPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CATTRACK        ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CATTRACK        ));
            acase A_CIRCUSPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CIRCUS          ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CIRCUS          ));
            acase A_COMBATPOS:
            case A_COMBATODPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_COMBAT          ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_COMBAT          ));
            acase CRAZYCLIMBERPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         )); // no buttons on either keypad are used...
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_CRAZYCLIMBER    )); // ...but game is played with right paddle
            acase A_GOLFPOS1:
            case A_GOLFPOS2:
            case A_GOLFODPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_GOLF            ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_GOLF            ));
            acase A_HORSERACINGPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_HORSERACING     ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_HORSERACING     ));
            acase BRAINQUIZPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_MATHLOGIC       )); // this overlay is only for...
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_MATHLOGIC       )); // ..."Mind Breaker" subgame
            acase MISSILEWARPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_MISSILEWAR      ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            acase NIBBLEMENPOS:
            case SUPERGOBBLERPOS: // arguable
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_NIBBLEMEN       )); // we also have an overlay for Devilman that we could use
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         )); // right keypad pauses/unpauses but there is no overlay saying that
            acase OCEANBATTLEPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SEABATTLE       )); // this is actually the Naval Encounter overlay
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SEABATTLE       ));
            acase ROBOTKILLERPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_ROBOTKILLER     ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         )); // but apparently two identical overlays are included!?
            acase _2DSOCCERPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SOCCER          ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SOCCER          ));
            acase SPACEMISSIONPOS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SPACEMISSION    ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         )); // but apparently two identical overlays are included!?
            acase SPACESQUADRON1POS:
            case SPACESQUADRON2POS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SPACESQUADRON   ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            acase SUPERBUG1POS:
            case SUPERBUG2POS:
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_SUPERBUG        ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            adefault:
                /* We are missing MPT-03 overlays for these 5 games:
                   Escape, Parashooter, Space Raider, Space Vultures, Video Chess
                   and probably for other subgame(s) of Math/Logic */
                localhicon3 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
                localhicon4 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_OVERLAY_DEFAULT         ));
            }
            DISCARD SendMessage(GetDlgItem(hwnd, IDL_LEFTOVERLAY ), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) localhicon3); // needed even if it is NULL (so it is blank)
            DISCARD SendMessage(GetDlgItem(hwnd, IDL_RIGHTOVERLAY), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) localhicon4); // needed even if it is NULL (so it is blank)

            SetDlgItemText(hwnd, IDC_LT_EXTRAFIRE1, overlays[whichoverlay][0]);
            SetDlgItemText(hwnd, IDC_LT_EXTRAFIRE2, overlays[whichoverlay][0]);
            SetDlgItemText(hwnd, IDC_RT_EXTRAFIRE1, overlays[whichoverlay][1]);
            SetDlgItemText(hwnd, IDC_RT_EXTRAFIRE2, overlays[whichoverlay][1]);
        }

        SetDlgItemText(hwnd, IDC_LT_2,    overlays[whichoverlay][ 0]);
        SetDlgItemText(hwnd, IDC_LT_X1,   overlays[whichoverlay][ 2]);
        SetDlgItemText(hwnd, IDC_LT_X2,   overlays[whichoverlay][ 3]);
        SetDlgItemText(hwnd, IDC_LT_X3,   overlays[whichoverlay][ 4]);
        SetDlgItemText(hwnd, IDC_LT_1,    overlays[whichoverlay][ 8]);
        SetDlgItemText(hwnd, IDC_LT_X4,   overlays[whichoverlay][ 9]);
        SetDlgItemText(hwnd, IDC_LT_3,    overlays[whichoverlay][10]);
        SetDlgItemText(hwnd, IDC_LT_4,    overlays[whichoverlay][14]);
        SetDlgItemText(hwnd, IDC_LT_5,    overlays[whichoverlay][15]);
        SetDlgItemText(hwnd, IDC_LT_6,    overlays[whichoverlay][16]);
        SetDlgItemText(hwnd, IDC_LT_7,    overlays[whichoverlay][20]);
        SetDlgItemText(hwnd, IDC_LT_8,    overlays[whichoverlay][21]);
        SetDlgItemText(hwnd, IDC_LT_9,    overlays[whichoverlay][22]);
        SetDlgItemText(hwnd, IDC_LT_CL,   overlays[whichoverlay][26]);
        SetDlgItemText(hwnd, IDC_LT_0,    overlays[whichoverlay][27]);
        SetDlgItemText(hwnd, IDC_LT_EN,   overlays[whichoverlay][28]);
        SetDlgItemText(hwnd, IDC_RT_2,    overlays[whichoverlay][ 1]);
        SetDlgItemText(hwnd, IDC_RT_X1,   overlays[whichoverlay][ 5]);
        SetDlgItemText(hwnd, IDC_RT_X2,   overlays[whichoverlay][ 6]);
        SetDlgItemText(hwnd, IDC_RT_X3,   overlays[whichoverlay][ 7]);
        SetDlgItemText(hwnd, IDC_RT_1,    overlays[whichoverlay][11]);
        SetDlgItemText(hwnd, IDC_RT_X4,   overlays[whichoverlay][12]);
        SetDlgItemText(hwnd, IDC_RT_3,    overlays[whichoverlay][13]);
        SetDlgItemText(hwnd, IDC_RT_4,    overlays[whichoverlay][17]);
        SetDlgItemText(hwnd, IDC_RT_5,    overlays[whichoverlay][18]);
        SetDlgItemText(hwnd, IDC_RT_6,    overlays[whichoverlay][19]);
        SetDlgItemText(hwnd, IDC_RT_7,    overlays[whichoverlay][23]);
        SetDlgItemText(hwnd, IDC_RT_8,    overlays[whichoverlay][24]);
        SetDlgItemText(hwnd, IDC_RT_9,    overlays[whichoverlay][25]);
        SetDlgItemText(hwnd, IDC_RT_CL,   overlays[whichoverlay][29]);
        SetDlgItemText(hwnd, IDC_RT_0,    overlays[whichoverlay][30]);
        SetDlgItemText(hwnd, IDC_RT_EN,   overlays[whichoverlay][31]);

        localhicon1 = LoadImage( InstancePtr, MAKEINTRESOURCE(memmap_to[memmap].icon), IMAGE_ICON, 32, 32, 0);
        DISCARD SendMessage(GetDlgItem(hwnd, IDL_GLYPH), STM_SETICON, (WPARAM) localhicon1, (LPARAM) 0);

        switch (whichgame)
        {
        // Arcadia
        case  _3DATTACKPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_3DATTACK ));
        acase _3DSOCCERAPOS:
        case  _3DSOCCERBPOS:
        case  _3DSOCCERENHPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_3DSOCCER ));
        acase ALIENINVPOS:
        case  ALIENINV1POS:
        case  ALIENINV2POS:
        case  ALIENINV3POS:
        case  ALIENINV4POS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_ALIENINVADERS    : IDB_BOX_ALIENINVADERS));
        acase GRIDIRON1POS:
        case  GRIDIRON2POS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_AMERICANFOOTBALL : IDB_BOX_AMERICANFOOTBALL));
        acase ASTROINVPOS:
        case  ASTROINVODPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_ASTROINVADER));
        acase AUTORACEPOS:
        case  AUTORACEODPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_AUTORACE         : IDB_BOX_AUTORACE));
        acase BASEBALLPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BASEBALL         : IDB_BOX_BASEBALL));
        acase A_BASKETBALLPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BASKETBALL       : IDB_BOX_BASKETBALL));
        acase A_BLACKJACKPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BLACKJACKPOKER   : IDB_BOX_BLACKJACKPOKER));
        acase A_BOWLINGPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_3DBOWLING        : IDB_BOX_3DBOWLING));
        acase A_BOXINGPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BOXING           : IDB_BOX_BOXING));
        acase BRAINQUIZPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BRAINQUIZ        : IDB_BOX_BRAINQUIZ));
        acase BREAKAWAYPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_BREAKAWAY        : IDB_BOX_BREAKAWAY));
        acase A_CAPTUREPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_CAPTURE          : IDB_BOX_CAPTURE));
        acase CATTRAXPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_CATTRAX          : IDB_BOX_CATTRAX));
        acase A_CIRCUSPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_CIRCUS           : IDB_BOX_CIRCUS));
        acase A_COMBATPOS:
        case  A_COMBATODPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_COMBAT           : IDB_BOX_COMBAT));
        acase CRAZYCLIMBERPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_CRAZYCLIMBER     : IDB_BOX_CRAZYCLIMBER));
        acase CRAZYGOBBLERPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_CRAZYGOBBLER));
        acase DORAEMONPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_DORAEMON ));
        acase DRSLUMPPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_DRSLUMP  ));
        acase ESCAPEPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_ESCAPE           : IDB_BOX_ESCAPE));
        acase FROGGER1POS:
        case  FROGGER2POS:
        case  FROGGER3POS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_FROGGER  ));
        acase FUNKYFISHPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_FUNKYFISH));
        acase A_GOLFPOS1:
        case  A_GOLFPOS2:
        case  A_GOLFODPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_GOLF             : IDB_BOX_GOLF));
        acase TENNISPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_GRANDSLAMTENNIS));
        acase GUNDAMPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_GUNDAM   ));
        acase HOBOPOS1:
        case  HOBOPOS2:          localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_HOBO     ));
        acase A_HORSERACINGPOS:  localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_HORSERACING      : IDB_BOX_HORSERACING));
        acase JOURNEYPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_JOURNEY  ));
        acase JTRON121POS:
        case  JTRON10POS:
        case  JTRON11POS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_JTRON    ));
        acase JUMPBUG1POS:
        case  JUMPBUG2POS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_JUMPBUG  ));
        acase JUNGLERPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_JUNGLER  ));
        acase KOTONOHAPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_KOTONOHATOWER));
        acase MACROSSPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_MACROSS  ));
        acase MISSILEWARPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_MISSILEWAR       : IDB_BOX_MISSILEWAR));
        acase MONACOPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_MONACOGRANDPRIX));
        acase NIBBLEMENPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_NIBBLEMEN        : IDB_BOX_NIBBLEMEN));
        acase OCEANBATTLEPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_OCEANBATTLE      : IDB_BOX_OCEANBATTLE));
        acase PARASHOOTERPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_PARASHOOTER      : IDB_BOX_PARASHOOTER));
        acase PLEIADESPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_PLEIADES ));
        acase R2DTANKPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_R2DTANK  ));
        acase REDCLASHPOS:
        case  REDCLASHODPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_REDCLASH ));
        acase ROBOTKILLERPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_ROBOTKILLER      : IDB_BOX_ROBOTKILLER));
        acase ROUTE16POS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_ROUTE16  ));
        acase _2DSOCCERPOS:
        case  _2DSOCCERODPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_SOCCER           : IDB_BOX_SOCCER));
        acase SPACEATTACKAPOS:
        case  SPACEATTACKBPOS:
        case  SPACEATTACKCPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_SPACEATTACK));
        acase SPACEMISSIONPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_SPACEMISSION     : IDB_BOX_SPACEMISSION));
        acase SPACERAIDERSPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_SPACERAIDERS     : IDB_BOX_SPACERAIDERS));
        acase SPACESQUADRON1POS:
        case  SPACESQUADRON2POS: localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_SPACESQUADRON    : IDB_BOX_SPACESQUADRON));
        acase SPACEVULTURESPOS:  localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_SPACEVULTURES));
        acase SPIDERSPOS:
        case  SPIDERSODPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_SPIDERS  ));
        acase STARCHESSPOS:
        case  STARCHESSENHPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_STARCHESS        : IDB_BOX_STARCHESS));
        acase SUPERBUG1POS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE((arcadia_viewcontrolsas == 1) ? IDB_BOX_MPT_SUPERBUG         : IDB_BOX_SUPERBUG));
        acase SUPERGOBBLERPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_SUPERGOBBLER));
        acase TANKSALOTPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_TANKSALOT));
        acase TETRISPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_TETRIS   ));
        acase THEENDPOS1:
        case  THEENDPOS2:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_THEEND   ));
        acase TURTLESPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_TURTLESTURPIN));
        acase WINDWORLDPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_WINDWORLD));

        // Interton
        acase CARRACESPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_1 ));
        acase I_BLACKJACKPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_2 ));
        acase PADDLEGAMESPOS:    localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_3 ));
        acase I_COMBATBPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_4 ));
        acase I_MATH1POS:
        case  231:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_5 ));
        acase I_MATH2POS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_6 ));
        acase AIRSEABATTLEPOS:
        case  225:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_7 ));
        acase MEMORY1POS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_8 ));
        acase INTELLIGENCE1POS:
        case  230:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_9 ));
        acase WINTERSPORTSPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_10));
        acase HIPPODROMEPOS:
        case  229:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_11));
        acase I_HUNTINGPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_12));
        acase CHESS1POS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_13));
        acase MOTOCROSSPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_14));
        acase _4INAROWPOS:
        case  227:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_15));
        acase MASTERMINDPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_16));
        acase I_CIRCUSPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_17));
        acase I_BOXINGPOS:
        case  226:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_18));
        acase SPACEWARPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_19));
        acase MUSICALGAMESPOS:   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_20));
        acase I_CAPTUREPOS:
        case  233:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_21));
        acase CHESS2POS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_22));
        acase PINBALLBPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_23));
        acase SOCCERBPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_24));
        acase I_BOWLINGPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_25));
        acase DRAUGHTSPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_26));
        acase I_GOLFPOS:
        case  228:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_27));
        acase COCKPITPOS:        localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_28));
        acase METROPOLISPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_29));
        acase SOLITAIREPOS:      localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_30));
        acase CASINOPOS:         localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_31));
        acase INVADERBPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_32));
        acase SUPERINVPOS:       localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_33));
        acase BACKGAMMONPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_36));
        acase MONSTERMANPOS:
        case  232:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_37));
        acase HYPERSPACEPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_38));
        acase SUPERSPACEPOS:     localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_40));
        acase GRIDPOS:           localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_49));
        acase MOLEPOS:           localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_50));
        acase TOMBPOS:           localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_51));
        acase 876:
        case  877:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_52)); // Meteor Belt
        acase 878:               localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_53)); // Race

        // Elektor
        acase 255:                 // Keyboard Painting aka Play with the PVI               ESS-003-1
        case  256:                 // Clock                                                 ESS-003-2
        case  257:                 // Music Box                                             ESS-003-3
        case  258:                 // 4 in a Row (7*6 board)                                ESS-003-4
        case  259:                 // Surround                                              ESS-003-5
        case  260:                 // Steam Engine aka Locomotive aka Demonstration Program ESS-003-6
        case  262:                 // PVI Programming                                       ESS-006-2
        case  ROCKETSHOOTINGPOS:   // Rocket Shooting                                       ESS-006-3 (263)
                                   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_ESS_RECORD));

        acase 236:                 // Mazes                         ESS-011-4
        case  CIRCLEDRIVEPOS1:     // Circledrive                   ESS-009-3 (237)
        case  238:                 // Labyrinth                     ESS-009-6
        case  243:                 // Invaders                      ESS-010-1
        case  244:                 // Rocket Hunting                ESS-010-9
        case  245:                 // Basketball                    ESS-010-A
        case  246:                 // Galgenspiel                   ESS-010-E
        case  247:                 // Hangman                       ESS-010-F
        case  248:                 // Dragster      ,               ESS-011-6
        case  COSMICADVENTUREPOS1: // Cosmic Adventure              ESS-011-F (249)
        case  250:                 // Disassembler                  ESS-007-D
        case  251:                 // Editor         ,              ESS-010-D
        case  COSMICADVENTUREPOS2: // Cosmic Adventure (enhanced)   ESS-011-F (253)
        case  261:                 // Picture Pattern/Test Patterns ESS-006-1/ESS-007-E (arbitrary choice over IDB_BOX_ESS_RECORD (matches .reference field))
        case  264:                 // Mastermind                    ESS-007-1
        case  265:                 // Code Breaker                  ESS-007-2
        case  266:                 // Reversi                       ESS-007-3
        case  267:                 // Amazone                       ESS-007-4
        case  268:                 // Space Shoot-Out               ESS-007-5
        case  269:                 // 4 in a Row (7*6 board)        ESS-007-6
        case  270:                 // 4 in a Row (8*7 board)        ESS-007-7
        case  271:                 // Jackpot                       ESS-007-8
        case  272:                 // Surround                      ESS-007-9
        case  273:                 // Shapes                        ESS-007-A
        case  274:                 // Piano                         ESS-007-B
        case  275:                 // PVI Programming               ESS-007-C
        case  276:                 // Lotto                         ESS-007-F
        case  277:                 // (not) Aggressor               ESS-009-1
        case  278:                 // Offshore Fishing              ESS-009-2
        case  279:                 // Seawar                        ESS-009-4
        case  280:                 // Memory                        ESS-009-5
        case  281:                 // Destroyer                     ESS-009-7
        case  282:                 // Starship Enterprise           ESS-009-8
        case  283:                 // Blackjack                     ESS-009-9
        case  284:                 // Card Trick                    ESS-009-A
        case  285:                 // Awari                         ESS-009-B
        case  UFOSHOOTINGPOS:      // UFO Shooting                  ESS-009-C (286)
        case  287:                 // Raster                        ESS-009-D
        case  288:                 // Nim                           ESS-009-E
        case  289:                 // Solitaire                     ESS-009-F
        case  E_PINBALLPOS:        // Pinball                       ESS-010-2 (290)
        case  HELICOPTERPOS:       // Helicopter                    ESS-010-3 (291)
        case  292:                 // Hard Nut                      ESS-010-4
        case  293:                 // Catapult                      ESS-010-5
        case  294:                 // Pilot                         ESS-010-6
        case  ATTACKFROMSPACEPOS:  // Attack from Space             ESS-010-7 (295)
        case  296:                 // Reverse                       ESS-010-8
        case  BURSTINGBALLOONSPOS: // Bursting Balloons             ESS-010-B (297)
        case  298:                 // Für Elise                     ESS-010-C
        case  299:                 // Change Words for Hangman      ESS-010-1x
        case  300:                 // Snakes and Ladders            ESS-011-1
        case  301:                 // Molebasher                    ESS-011-2
        case  302:                 // Snap                          ESS-011-3
        case  ASTEROIDSPOS:        // Asteroids                     ESS-011-5 (303)
        case  OMEGALANDINGPOS:     // Omega Landing                 ESS-011-7 (304)
        case  BREAKOUTPOS:         // Breakout                      ESS-011-8 (305)
        case  TINYTIMPOS:          // Tiny Tim                      ESS-011-9 (306)
        case  307:                 // Horse Race + Jackpot          ESS-011-A
        case  308:                 // Newton                        ESS-011-B
        case  309:                 // Horse Races                   ESS-011-C
        case  310:                 // Painting                      ESS-011-D
        case  SUBMARINESRACINGPOS: // Submarines + Racing           ESS-011-E (311)
        case  CIRCLEDRIVEPOS2:     // Circledrive (patched)         ESS-009-3 (312)
        case  378:                 // Piano (song #1) (dump #1)    (ESS-007-B)
        case  379:                 // Piano (song #1) (dump #2)    (ESS-007-B)
        case  380:                 // Piano (song #2) (dump #1)    (ESS-007-B)
        case  381:                 // Piano (song #2) (dump #2)    (ESS-007-B)
        case  382:                 // Piano (song #3) (dump #1)    (ESS-007-B)
        case  383:                 // Piano (song #3) (dump #2)    (ESS-007-B)
        case  384:                 // Piano (song #4) (dump #1)    (ESS-007-B)
        case  385:                 // Piano (song #4) (dump #2)    (ESS-007-B)
        case  450:                 // Aggressor (dump #1)           ESS-009-1
        case  451:                 // Aggressor (dump #2)           ESS-009-1
                                   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_ESS_TAPE));

        acase 313:                 // Figure 26                     Pages 88-89
        case  314:                 // Figure 27                     Pages 88-90
        case  315:                 // Steam Engine 2                Pages 34-35 + 66
        case  316:                 // Clear Background aka Table 5  Page 75
        case  317:                 // Add 2                         Pages 96-97
        case  318:                 // Add 4                         Pages 96-97
        case  319:                 // Minus 2                       Pages 96-97
        case  320:                 // Minus 4                       Pages 96-98
        case  321:                 // Explosion aka Table 42        Page 181
        case  322:                 // Gunshot aka Table 42          Page 181
        case  323:                 // Joystick aka Table 23         Pages 118-119
        case  324:                 // Message aka Table 15          Pages 103-104
        case  326:                 // Wolf Whistle                  Page 182
        case  327:                 // Page 91                       Pages 88-91
        case  328:                 // Practice                      Page 94
        case  329:                 // Siren                         Page 181
        case  330:                 // Steam Engine 1 aka Table 3    Pages 34-35
        case  331:                 // Table 10                      Pages 75 + 93
        case  332:                 // Table 18                      Page 110
        case  333:                 // Table 19                      Page 110
        case  334:                 // Table 20                      Page 114
        case  335:                 // Table 28 (horizontal)         Pages 124-125
        case  336:                 // Table 28 (vertical)           Pages 124-125
        case  337:                 // Disassembler aka Table 34     Page 138
        case  338:                 // Table 40                      Pages 158-159
        case  339:                 // EPROM Programmer aka Table 48 Page 196
        case  340:                 // Table A                       Page 73
        case  341:                 // Table B                       Pages 73-76
        case  342:                 // Table C                       Pages 73-79
        case  343:                 // Table D                       Pages 73-83
        case  344:                 // Table E                       Pages 73-85
        case  345:                 // Table 26                      Pages 120 + 122
        case  346:                 // Table 29                      Pages 127-128
        case  347:                 // Table 30                      Page 128
        case  348:                 // Wedding March                 Pages 183-184
                                   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_BOOK));

        acase 349:                 // Reverse                       Hocosoft #27. File $2
        case  350:                 // Solitaire (A)                 Hocosoft #22. File $1
        case  351:                 // Teaser                        Hocosoft #21. File $3
        case  352:                 // Bazaar (Basar)                Hocosoft #30. File $6
        case  353:                 // Othello                       Hocosoft #33. File $1
        case  QUEENPOS:            // Queen                         Hocosoft #21. File $1 (354)
        case  SPACEBATTLEPOS:      // Space Battle (Raumschlacht)   Hocosoft #16. File $B (355)
        case  E_MATH1POS:          // Mathematics 1 (Mathematik 1)  Hocosoft #4.  File $4 (356)
        case  376:                 // Towers of Hanoi               Hocosoft #28. File $8
        case  377:                 // Hunting (Jagen)               Hocosoft #9.  File $9
        case  446:                 // Solitaire (B)               , Hocosoft #22. File $2
                                   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_HOCOSOFT));

        acase HAMISH1POS1:         // Example 2 (Joystick Control, etc. aka Hamish 1)    Radofin (404)
        case  439:                 // Example 1 (Setting Up Objects and Background)      Radofin
        case  440:                 // Example 3 (Multiple Objects aka Knock out Objects) Radofin
        case  441:                 // Example 4 (Survival)                               Radofin
        case  442:                 // Example 5 (PVI Art)                                Radofin
        case  443:                 // Decimal Adjust Example                             Radofin
                                   localhicon2 = (HICON) LoadBitmap(InstancePtr, MAKEINTRESOURCE(IDB_BOX_HOBBYMODULE));

        // all
        adefault:                localhicon2 = NULL;
        } // Mothership and Super Bug 2 could arguably use the box of their related game
        DISCARD SendMessage(GetDlgItem(hwnd, IDL_BOX), STM_SETIMAGE, IMAGE_BITMAP, (LPARAM) localhicon2); // needed even if it is NULL (so it is blank instead of JTron box)

        DISCARD SendMessage
        (   GetDlgItem(hwnd, IDC_SHOWPALLADIUMKEYS),
            BM_SETCHECK,
            showpalladiumkeys1 ? BST_CHECKED : BST_UNCHECKED,
            0
        );

        for (i = 0; i < NUMKEYS; i++)
        {   for (j = 0; j < 2; j++)
            {   if
                (   keytable[i].gameinfo[j] != -1
                 && (   (i < GUESTKEY_X1 || i > GUESTKEY_X4)
                     || (machine == ARCADIA && showpalladiumkeys1)
                )   )
                {   GetWindowRect(GetDlgItem(hwnd, keytable[i].gameinfo[j]), &localrect);
                    thepoint.x                         = localrect.left;
                    thepoint.y                         = localrect.top;
                    DISCARD ScreenToClient(hwnd, &thepoint);
                    keytable[i].gameinforect[j].left   = thepoint.x;
                    keytable[i].gameinforect[j].top    = thepoint.y;
                    thepoint.x                         = localrect.right;
                    thepoint.y                         = localrect.bottom;
                    DISCARD ScreenToClient(hwnd, &thepoint);
                    keytable[i].gameinforect[j].right  = thepoint.x;
                    keytable[i].gameinforect[j].bottom = thepoint.y;
                } /* else
                {   keytable[i].gameinforect[j].left   =
                    keytable[i].gameinforect[j].right  =
                    keytable[i].gameinforect[j].top    =
                    keytable[i].gameinforect[j].bottom = -1;
                } */
        }   }

        if
        (   machine == ARCADIA
#ifndef MPT03ONEMERSON
         && arcadia_viewcontrolsas == 1
#endif
         && !showpalladiumkeys1
        )
        {   for (i = 0; i < 2; i++)
            {   for (j = 0; j < 2; j++)
                {   GetWindowRect(GetDlgItem(hwnd, extrafire[i][j].gid), &localrect);
                    thepoint.x                  = localrect.left;
                    thepoint.y                  = localrect.top;
                    DISCARD ScreenToClient(hwnd, &thepoint);
                    extrafire[i][j].rect.left   = thepoint.x;
                    extrafire[i][j].rect.top    = thepoint.y;
                    thepoint.x                  = localrect.right;
                    thepoint.y                  = localrect.bottom;
                    DISCARD ScreenToClient(hwnd, &thepoint);
                    extrafire[i][j].rect.right  = thepoint.x;
                    extrafire[i][j].rect.bottom = thepoint.y;
        }   }   }

        update_variant(TRUE);
        update_gameinfo(TRUE);
        enablegads();

        move_subwindow(SUBWINDOW_GAMEINFO);
    return FALSE;
    case WM_CTLCOLORSTATIC:
        if
        (   machine == ARCADIA
         || machines[machine].pvis
         || machine == PONG
        )
        {   gid = (LONG) ZGetWindowLong((HWND) lParam, GWL_ID);
            if (gid == IDC_LT_EXTRAFIRE1 || gid == IDC_LT_EXTRAFIRE2)
            {   gid = IDC_LT_2;
            } elif (gid == IDC_RT_EXTRAFIRE1 || gid == IDC_RT_EXTRAFIRE2)
            {   gid = IDC_RT_2;
            }

            switch (machine)
            {
            case ARCADIA:
                for (i = 0; i < 2; i++)
                {   for (j = 0; j < NUMKEYS; j++)
                    {   if
                        (   keytable[j].gameinfo[i] != -1
                         && keytable[j].gameinfo[i] == gid
                         && (memory[keytable[j].a_address[i]] & keytable[j].a_mask)
                        )
                        {   SetBkColor((HDC) wParam, EMUPEN_ORANGE);
                            return (LRESULT) hBrush[EMUBRUSH_ORANGE];
                }   }   }
            acase INTERTON:
            case ELEKTOR:
                for (i = 0; i < 2; i++)
                {   for (j = 0; j < NUMKEYS; j++)
                    {   if
                        (   keytable[j].gameinfo[i] != -1
                         && keytable[j].gameinfo[i] == gid
                         && (memory[keytable[j].ie_address[i]] & keytable[j].ie_mask)
                        )
                        {   SetBkColor((HDC) wParam, EMUPEN_ORANGE);
                            return (LRESULT) hBrush[EMUBRUSH_ORANGE];
            }   }   }   }

            if
            (   gid == IDL_GAMEINFO_1ST
             || (   key1 != -1
                 && (gid == key_to_gid[0][key1] || (memmap != MEMMAP_LASERBATTLE && memmap != MEMMAP_LAZARIAN && machine != MALZAK && gid == key_to_gid[1][key1]))
            )   )
            {   SetBkColor((HDC) wParam, EMUPEN_RED);
                return (LRESULT) hBrush[EMUBRUSH_RED];
            } elif
            (   gid == IDL_GAMEINFO_2ND
             || (   key2 != -1
                 && (gid == key_to_gid[0][key2] || (memmap != MEMMAP_LASERBATTLE && memmap != MEMMAP_LAZARIAN && machine != MALZAK && gid == key_to_gid[1][key2]))
            )   )
            {   SetBkColor((HDC) wParam, EMUPEN_BLUE);
                return (LRESULT) hBrush[EMUBRUSH_BLUE];
            } elif
            (   gid == IDL_GAMEINFO_3RD
             || (   key3 != -1
                 && (gid == key_to_gid[0][key3] || (memmap != MEMMAP_LASERBATTLE && memmap != MEMMAP_LAZARIAN && machine != MALZAK && gid == key_to_gid[1][key3]))
            )   )
            {   SetBkColor((HDC) wParam, EMUPEN_GREEN);
                return (LRESULT) hBrush[EMUBRUSH_GREEN];
            } elif
            (   gid == IDL_GAMEINFO_4TH
             || (   key4 != -1
                 && (gid == key_to_gid[0][key4] || (memmap != MEMMAP_LASERBATTLE && memmap != MEMMAP_LAZARIAN && machine != MALZAK && gid == key_to_gid[1][key4]))
            )   )
            {   SetBkColor((HDC) wParam, EMUPEN_YELLOW);
                return (LRESULT) hBrush[EMUBRUSH_YELLOW];
            } elif
            (   (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR)
             && gid == IDL_GAMEINFO_PRESSED
            )
            {   SetBkColor((HDC) wParam, EMUPEN_ORANGE);
                return (LRESULT) hBrush[EMUBRUSH_ORANGE];
        }   }
    return FALSE;
    case WM_CLOSE:
        clearkybd();
        DestroyWindow(subwin[SUBWINDOW_GAMEINFO].hwnd);
        subwin[SUBWINDOW_GAMEINFO].hwnd = NULL;
        updatemenu(MENUITEM_GAMEINFO);
    return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_SHOWPALLADIUMKEYS:
            if (SendMessage(GetDlgItem(hwnd, IDC_SHOWPALLADIUMKEYS), BM_GETCHECK, 0, 0) == BST_CHECKED)
            {   showpalladiumkeys1 = TRUE;
            } else
            {   showpalladiumkeys1 = FALSE;
            }
            close_subwindow(SUBWINDOW_GAMEINFO);
            help_gameinfo();
        acase IDC_PGMINFO:
            SendMessage(GetDlgItem(hwnd, IDC_PGMINFO), EM_SETSEL , -1, -1); // this prevents it from selecting all the text when clicking on the rest of the window
        }
    return TRUE;
    case WM_DESTROY:
        DeleteObject(localhicon1);
        if (localhicon2)
        {   DeleteObject(localhicon2);
            localhicon2 = NULL;
        }
        if (localhicon3)
        {   DeleteObject(localhicon3);
            localhicon3 = NULL;
        }
        if (localhicon4)
        {   DeleteObject(localhicon4);
            localhicon4 = NULL;
        }
        subwin[SUBWINDOW_GAMEINFO].hwnd = NULL;
    return FALSE;
    case WM_PAINT:
        DISCARD BeginPaint(hwnd, &localps);
        DISCARD EndPaint(hwnd, &localps);
    return FALSE;
    case WM_MOVE:
        reset_fps();
    return FALSE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        if (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR)
        {   SetCapture(hwnd);
            mousex = (int) LOWORD(lParam); // pixels -> dialog units
            mousey = (int) HIWORD(lParam); // pixels -> dialog units
#ifdef VERBOSE
            zprintf(TEXTPEN_VERBOSE, "X: %d, Y: %d.\n", mousex, mousey);
#endif
            for (i = 0; i < NUMKEYS; i++)
            {   for (j = 0; j < 2; j++)
                {   if
                    (   keytable[i].gameinfo[j] != -1
                     && (   (i < GUESTKEY_X1 || i > GUESTKEY_X4)
                         || (machine == ARCADIA && showpalladiumkeys1)
                        )
                     && mousex >= keytable[i].gameinforect[j].left
                     && mousex <= keytable[i].gameinforect[j].right
                     && mousey >= keytable[i].gameinforect[j].top
                     && mousey <= keytable[i].gameinforect[j].bottom
                    )
                    {   switch (machine)
                        {
                        case ARCADIA:
                            for (k = 0; k < 48; k++)
                            {   if
                                (   a_keyemul[k].address == keytable[i].a_address[j]
                                 && a_keyemul[k].mask    == keytable[i].a_mask
                                )
                                {   wheremouse = k;
                                    newkeys[wheremouse] |= memory[a_keyemul[wheremouse].mask];
                                    break; // for speed
                            }   }
                        acase INTERTON:
                            for (k = 0; k < 40; k++)
                            {   if
                                (   i_keyemul[k].address == keytable[i].ie_address[j]
                                 && i_keyemul[k].mask    == keytable[i].ie_mask
                                )
                                {   wheremouse = k;
                                    newkeys[wheremouse] |= memory[i_keyemul[wheremouse].mask];
                                    break; // for speed
                            }   }
                        acase ELEKTOR:
                            for (k = 0; k < 36; k++)
                            {   if
                                (   e_keyemul[k].address == keytable[i].ie_address[j]
                                 && e_keyemul[k].mask    == keytable[i].ie_mask
                                )
                                {   wheremouse = k;
                                    newkeys[wheremouse] |= memory[e_keyemul[wheremouse].mask];
                                    break; // for speed
            }   }   }   }   }   }
            if
            (   machine == ARCADIA
#ifndef MPT03ONEMERSON
             && arcadia_viewcontrolsas == 1
#endif
             && !showpalladiumkeys1
            )
            {   for (i = 0; i < 2; i++)
                {   for (j = 0; j < 2; j++)
                    {   if
                        (   mousex >= extrafire[i][j].rect.left
                         && mousex <= extrafire[i][j].rect.right
                         && mousey >= extrafire[i][j].rect.top
                         && mousey <= extrafire[i][j].rect.bottom
                        )
                        {   wheremouse = (i == 0) ? 8 : 20; // "2"
        }   }   }   }   }
    return FALSE;
    case WM_LBUTTONUP:
        if (machine == ARCADIA || machine == INTERTON || machine == ELEKTOR)
        {   ReleaseCapture();
            wheremouse = -1;
        }
    return FALSE;
    default:
    return FALSE;
    // using return DefWindowProc(hwnd, Message, wParam, lParam); means that we would
    // have to manually reactivate the main window after closing this requester.
    }

    return FALSE;
}

MODULE INT_PTR CALLBACK OpcodesDlgProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam)
{   FAST LONG  gid;
    FAST UBYTE category;
    FAST int   i,
               mousex, mousey;
    FAST RECT  localrect;
    FAST POINT thepoint;

    switch (Message)
    {
    case WM_INITDIALOG:
        subwin[SUBWINDOW_OPCODES].hwnd = hwnd;

        DISCARD SetWindowText(hwnd, LLL(    MSG_HAIL_OPCODES, "Opcodes"));

        setdlgtext(hwnd, IDL_HOVER8       , MSG_HOVER       , "Hover over a button for more information.");

        setdlgtext(hwnd, IDL_OPCODESLEGEND, MSG_LEGEND,       "Legend");
#ifdef THOLIN
     // SetDlgItemText(hwnd, IDL_LEGEND8,                     "Unused");
        setdlgtext(hwnd, IDL_LEGEND9,       MSG_LEGEND10,     "Branch");
     // SetDlgItemText(hwnd, IDL_LEGEND10,                    "Arithmetic");
     // SetDlgItemText(hwnd, IDL_LEGEND11,                    "Subroutine");
     // SetDlgItemText(hwnd, IDL_LEGEND12,                    "Logical");
     // SetDlgItemText(hwnd, IDL_LEGEND13,                    "Load/Store");
     // SetDlgItemText(hwnd, IDL_LEGEND14,                    "Status Reg.");
     // SetDlgItemText(hwnd, IDL_LEGEND15,                    "I/O");
     // SetDlgItemText(hwnd, IDL_LEGEND16,                    "Misc.");
     // SetDlgItemText(hwnd, IDL_LEGEND17,                    "Compare");
#else
        setdlgtext(hwnd, IDL_LEGEND8,       MSG_LEGEND8,      "Arithmetic, transfer");
        setdlgtext(hwnd, IDL_LEGEND9,       MSG_LEGEND9,      "I/O, PSW, mixed");
        setdlgtext(hwnd, IDL_LEGEND10,      MSG_LEGEND10,     "Branch");
        setdlgtext(hwnd, IDL_LEGEND11,      MSG_LEGEND11,     "Special");
        setdlgtext(hwnd, IDL_LEGEND12,      MSG_LEGEND12,     "Illegal");
#endif

        for (i = 0; i <= 255; i++)
        {   GetWindowRect(GetDlgItem(hwnd, IDC_OPCODE0 + i), &localrect);
            thepoint.x                    = localrect.left;
            thepoint.y                    = localrect.top;
            DISCARD ScreenToClient(hwnd, &thepoint);
            opcodes[style][i].rect.left   = thepoint.x;
            opcodes[style][i].rect.top    = thepoint.y;
            thepoint.x                    = localrect.right;
            thepoint.y                    = localrect.bottom;
            DISCARD ScreenToClient(hwnd, &thepoint);
            opcodes[style][i].rect.right  = thepoint.x;
            opcodes[style][i].rect.bottom = thepoint.y;
        }

        move_subwindow(SUBWINDOW_OPCODES);
    return FALSE;
    case WM_ACTIVATE:
        do_autopause(wParam, lParam);
    acase WM_CTLCOLORSTATIC:
        gid = (LONG) ZGetWindowLong((HWND) lParam, GWL_ID);
        if (gid >= IDC_OPCODE0 && gid <= IDC_OPCODE255)
        {   category = table_opcolours_2650[supercpu][gid - IDC_OPCODE0];
            switch (category)
            {
            case RED:    SetBkColor((HDC) wParam, EMUPEN_RED);      return (LRESULT) hBrush[EMUBRUSH_RED];
            case BLUE:   SetBkColor((HDC) wParam, EMUPEN_BLUE);     return (LRESULT) hBrush[EMUBRUSH_BLUE];
            case GREEN:  SetBkColor((HDC) wParam, EMUPEN_GREEN);    return (LRESULT) hBrush[EMUBRUSH_GREEN];
            case YELLOW: SetBkColor((HDC) wParam, EMUPEN_YELLOW);   return (LRESULT) hBrush[EMUBRUSH_YELLOW];
            case PURPLE: SetBkColor((HDC) wParam, EMUPEN_PURPLE);   return (LRESULT) hBrush[EMUBRUSH_PURPLE];
            case ORANGE: SetBkColor((HDC) wParam, EMUPEN_ORANGE);   return (LRESULT) hBrush[EMUBRUSH_ORANGE];
            case GREY1:  SetBkColor((HDC) wParam, EMUPEN_GREY);     return (LRESULT) hBrush[EMUBRUSH_GREY];
            case CYAN:   SetBkColor((HDC) wParam, EMUPEN_CYAN);     return (LRESULT) hBrush[EMUBRUSH_CYAN];
            case WHITE:  SetBkColor((HDC) wParam, EMUPEN_WHITE);    return (LRESULT) hBrush[EMUBRUSH_WHITE];
            case DKBLUE: SetBkColor((HDC) wParam, EMUPEN_DARKBLUE); return (LRESULT) hBrush[EMUBRUSH_DARKBLUE];
        }   }
        else
        {   switch (gid)
            {
            case IDL_OP_1ST:  SetBkColor((HDC) wParam, EMUPEN_RED     ); return (LRESULT) hBrush[EMUBRUSH_RED];
            case IDL_OP_2ND:  SetBkColor((HDC) wParam, EMUPEN_BLUE    ); return (LRESULT) hBrush[EMUBRUSH_BLUE];
            case IDL_OP_3RD:  SetBkColor((HDC) wParam, EMUPEN_GREEN   ); return (LRESULT) hBrush[EMUBRUSH_GREEN];
            case IDL_OP_4TH:  SetBkColor((HDC) wParam, EMUPEN_YELLOW  ); return (LRESULT) hBrush[EMUBRUSH_YELLOW];
            case IDL_OP_5TH:  SetBkColor((HDC) wParam, EMUPEN_PURPLE  ); return (LRESULT) hBrush[EMUBRUSH_PURPLE];
            case IDL_OP_6TH:  SetBkColor((HDC) wParam, EMUPEN_ORANGE  ); return (LRESULT) hBrush[EMUBRUSH_ORANGE];
            case IDL_OP_7TH:  SetBkColor((HDC) wParam, EMUPEN_GREY    ); return (LRESULT) hBrush[EMUBRUSH_GREY];
            case IDL_OP_8TH:  SetBkColor((HDC) wParam, EMUPEN_CYAN    ); return (LRESULT) hBrush[EMUBRUSH_CYAN];
            case IDL_OP_9TH:  SetBkColor((HDC) wParam, EMUPEN_WHITE   ); return (LRESULT) hBrush[EMUBRUSH_WHITE];
            case IDL_OP_10TH: SetBkColor((HDC) wParam, EMUPEN_DARKBLUE); return (LRESULT) hBrush[EMUBRUSH_DARKBLUE];
        }   }
    return FALSE;
    case WM_CLOSE:
        clearkybd();
        DestroyWindow(hwnd);
        subwin[SUBWINDOW_OPCODES].hwnd = NULL;
        updatemenu(MENUITEM_OPCODES);
    return TRUE;
    case WM_DESTROY:
        subwin[SUBWINDOW_OPCODES].hwnd = NULL;
    return FALSE;
    case WM_MOVE:
        reset_fps();
    return FALSE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        mousex = (int) LOWORD(lParam);
        mousey = (int) HIWORD(lParam);
        for (i = 0; i <= 255; i++)
        {   if
            (   mousex >= opcodes[style][i].rect.left
             && mousex <= opcodes[style][i].rect.right
             && mousey >= opcodes[style][i].rect.top
             && mousey <= opcodes[style][i].rect.bottom
            )
            {   if (opcodelink[i][0] && (supercpu || (i != 0x10 && i != 0x11)))
                {   sprintf(gtempstring, "http://amigan.yatho.com/2650UM.html#%s.html", opcodelink[i]);
                    openurl(gtempstring);
                }
                break; // for speed
        }   }
    adefault:
    return FALSE;
    }
    return TRUE;
}

EXPORT void setkybdtext(int scancode, HWND hwnd, ULONG gid, STRPTR contents)
{   TOOLINFO ti;

    SetDlgItemText(hwnd, gid, contents);

    ti.cbSize   = sizeof(TOOLINFO);
    ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
    ti.hwnd     = hwnd;
    ti.uId      = scancode;
    ti.hinst    = InstancePtr;
    ti.lpszText = contents; // this gets copied
    SendMessage(subwin[SUBWINDOW_HOSTKYBD].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}
EXPORT void setkybdtextandtips(int scancode, HWND hwnd, ULONG gid, STRPTR contents, STRPTR tipcontents)
{   TOOLINFO ti;

    SetDlgItemText(hwnd, gid, contents);

    ti.cbSize   = sizeof(TOOLINFO);
    ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
    ti.hwnd     = hwnd;
    ti.uId      = scancode;
    ti.hinst    = InstancePtr;
    ti.lpszText = tipcontents; // this gets copied
    SendMessage(subwin[SUBWINDOW_HOSTKYBD].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}
EXPORT void setpadtext(ULONG gid, STRPTR contents)
{   TOOLINFO ti;

    SetDlgItemText(subwin[SUBWINDOW_HOSTPADS].hwnd, gid, contents);

    ti.cbSize   = sizeof(TOOLINFO);
    ti.uFlags   = TTF_SUBCLASS | TTF_CENTERTIP;
    ti.hwnd     = subwin[SUBWINDOW_HOSTPADS].hwnd;
    ti.uId      = gid - IDC_PADS_LT_1;
    ti.hinst    = InstancePtr;
    ti.lpszText = contents; // this gets copied
    SendMessage(subwin[SUBWINDOW_HOSTPADS].tips, TTM_UPDATETIPTEXT, 0, (LPARAM) (LPTOOLINFO) &ti);
}

EXPORT void invert(int localkey)
{   HBITMAP OldBitmapPtr;
    HDC     CompatibleRastPort;

    if (keyinfo[whichkeyrect][localkey].left == -1)
    {   return;
    }

    therect.left   = keyinfo[whichkeyrect][localkey].left;
    therect.top    = keyinfo[whichkeyrect][localkey].top;
    therect.right  = keyinfo[whichkeyrect][localkey].left + keyinfo[whichkeyrect][localkey].width;
    therect.bottom = keyinfo[whichkeyrect][localkey].top  + keyinfo[whichkeyrect][localkey].height;
    if (wantellipse(localkey))
    {   if (newkeys[localkey])
        {   SelectObject(ControlsRastPtr1, hBrush[EMUBRUSH_BLACK]);
            Ellipse
            (   ControlsRastPtr1,
                therect.left   - (machine == BINBUG ? -2 : 2),
                therect.top    - (machine == BINBUG ? -2 : 2),
                therect.right  + (machine == BINBUG ? -2 : 2),
                therect.bottom + (machine == BINBUG ? -2 : 2)
            );
        } else
        {   CompatibleRastPort = CreateCompatibleDC(ControlsRastPtr1);
            OldBitmapPtr = (HBITMAP) SelectObject(CompatibleRastPort, controlsicon);
            BitBlt
            (   ControlsRastPtr1,
                therect.left   - 2,
                therect.top    - 2,
                therect.right  + 2 - (therect.left - 2) + 1,
                therect.bottom + 2 - (therect.top  - 2) + 1,
                CompatibleRastPort,
                therect.left   - 2,
                therect.top    - 2,
                SRCCOPY
            );
            SelectObject(CompatibleRastPort, OldBitmapPtr);
            DeleteDC(CompatibleRastPort);
    }   }
    else
    {   InvertRect((machine == PIPBUG) ? ControlsRastPtr2 : ControlsRastPtr1, &therect);
}   }

EXPORT void invert2(int left, int top, int right, int bottom)
{   RECT localrect;

    localrect.left   = left;
    localrect.top    = top;
    localrect.right  = right;
    localrect.bottom = bottom;

    if (machine == PIPBUG)
    {   ControlsRastPtr2 = GetDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS2));
        InvertRect(ControlsRastPtr2, &localrect);
        ReleaseDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS2), ControlsRastPtr2);
    } else
    {   ControlsRastPtr1 = GetDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS));
        InvertRect(ControlsRastPtr1, &localrect);
        ReleaseDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS), ControlsRastPtr1);
}   }

EXPORT void drawctrlglow_system(FLAG lit)
{   ControlsRastPtr1 = GetDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS));
    if (machine == INSTRUCTOR)
    {   SelectObject(ControlsRastPtr1, hBrush[lit ? EMUBRUSH_RED     : EMUBRUSH_DARKBLUE]); // almost pink
    } else
    {   // assert(machine == ARCADIA || machine == PIPBUG);
        SelectObject(ControlsRastPtr1, hBrush[lit ? EMUBRUSH_DARKRED : EMUBRUSH_DARKBLUE]);
    }
    Ellipse
    (   ControlsRastPtr1,
        therect.left   - 2,
        therect.top    - 2,
        therect.right  + 2,
        therect.bottom + 2
    );
    ReleaseDC(GetDlgItem(subwin[SUBWINDOW_CONTROLS].hwnd, IDC_CONTROLS), ControlsRastPtr1);
}

EXPORT void update_gameinfo(FLAG force)
{   FAST UBYTE value;
    FAST int   i, j;

    if (!subwin[SUBWINDOW_GAMEINFO].hwnd || (machine != ARCADIA && machine != INTERTON && machine != ELEKTOR))
    {   return;
    }

    for (i = 0; i < NUMKEYS; i++)
    {   for (j = 0; j < 2; j++)
        {   if
            (   keytable[i].gameinfo[j] != -1
             && (   (i < GUESTKEY_X1 || i > GUESTKEY_X4)
                 || (machine == ARCADIA && showpalladiumkeys1)
            )   )
            {   if (machine == ARCADIA)
                {   value = memory[keytable[i].a_address[ j]] & keytable[i].a_mask;
                } else
                {   // assert(machine == INTERTON || machine == ELEKTOR);
                    value = memory[keytable[i].ie_address[j]] & keytable[i].ie_mask;
                }
                if (force || value != keytable[i].oldvalue[j])
                {   InvalidateRect(GetDlgItem(subwin[SUBWINDOW_GAMEINFO].hwnd, keytable[i].gameinfo[j]), NULL, FALSE);
                    if
                    (   machine == ARCADIA
#ifndef MPT03ONEMERSON
                     && arcadia_viewcontrolsas == 1
#endif
                     && !showpalladiumkeys1
                     && i == GUESTKEY_2
                    )
                    {   if (j == 0)
                        {   InvalidateRect(GetDlgItem(subwin[SUBWINDOW_GAMEINFO].hwnd, IDC_LT_EXTRAFIRE1), NULL, FALSE);
                            InvalidateRect(GetDlgItem(subwin[SUBWINDOW_GAMEINFO].hwnd, IDC_LT_EXTRAFIRE2), NULL, FALSE);
                        } else
                        {   InvalidateRect(GetDlgItem(subwin[SUBWINDOW_GAMEINFO].hwnd, IDC_RT_EXTRAFIRE1), NULL, FALSE);
                            InvalidateRect(GetDlgItem(subwin[SUBWINDOW_GAMEINFO].hwnd, IDC_RT_EXTRAFIRE2), NULL, FALSE);
                    }   }
                    keytable[i].oldvalue[j] = value;
}   }   }   }   }
