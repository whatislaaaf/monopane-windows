#include "keyboard.h"

#include <windowsx.h>

#include "darkui.h"

#include <algorithm>
#include <iterator>

#include <vector>

const wchar_t kKeyboardClass[] = L"MonopaneKeyboard";

namespace {

// NOMINMAX is on, so these are the std versions, not the Windows macros.
using std::max;
using std::min;

// --------------------------------------------------------------- the board
//
// One table for both layouts; the ANSI/ISO-only entries carry their own
// geometry, so switching layout is a filter rather than a second table.
// Geometry is in centi-units — 100 is one standard key width.

const KeyCap kBoard[] = {
    // function row
    { 0x01,   L"Esc",     0,    0, 100, 100, KCF_NONE },
    { 0x3B,   L"F1",      200,  0, 100, 100, KCF_NONE },
    { 0x3C,   L"F2",      300,  0, 100, 100, KCF_NONE },
    { 0x3D,   L"F3",      400,  0, 100, 100, KCF_NONE },
    { 0x3E,   L"F4",      500,  0, 100, 100, KCF_NONE },
    { 0x3F,   L"F5",      650,  0, 100, 100, KCF_NONE },
    { 0x40,   L"F6",      750,  0, 100, 100, KCF_NONE },
    { 0x41,   L"F7",      850,  0, 100, 100, KCF_NONE },
    { 0x42,   L"F8",      950,  0, 100, 100, KCF_NONE },
    { 0x43,   L"F9",      1100, 0, 100, 100, KCF_NONE },
    { 0x44,   L"F10",     1200, 0, 100, 100, KCF_NONE },
    { 0x57,   L"F11",     1300, 0, 100, 100, KCF_NONE },
    { 0x58,   L"F12",     1400, 0, 100, 100, KCF_NONE },
    { 0xE037, L"PrtSc",   1525, 0, 100, 100, KCF_UNBINDABLE },
    { 0x46,   L"ScrLk",   1625, 0, 100, 100, KCF_NONE },
    { 0x45,   L"Pause",   1725, 0, 100, 100, KCF_UNBINDABLE },

    // number row
    { 0x29,   L"`",       0,    150, 100, 100, KCF_NONE },
    { 0x02,   L"1",       100,  150, 100, 100, KCF_NONE },
    { 0x03,   L"2",       200,  150, 100, 100, KCF_NONE },
    { 0x04,   L"3",       300,  150, 100, 100, KCF_NONE },
    { 0x05,   L"4",       400,  150, 100, 100, KCF_NONE },
    { 0x06,   L"5",       500,  150, 100, 100, KCF_NONE },
    { 0x07,   L"6",       600,  150, 100, 100, KCF_NONE },
    { 0x08,   L"7",       700,  150, 100, 100, KCF_NONE },
    { 0x09,   L"8",       800,  150, 100, 100, KCF_NONE },
    { 0x0A,   L"9",       900,  150, 100, 100, KCF_NONE },
    { 0x0B,   L"0",       1000, 150, 100, 100, KCF_NONE },
    { 0x0C,   L"-",       1100, 150, 100, 100, KCF_NONE },
    { 0x0D,   L"=",       1200, 150, 100, 100, KCF_NONE },
    { 0x0E,   L"Bksp",    1300, 150, 200, 100, KCF_NONE },
    { 0xE052, L"Ins",     1525, 150, 100, 100, KCF_NONE },
    { 0xE047, L"Home",    1625, 150, 100, 100, KCF_NONE },
    { 0xE049, L"PgUp",    1725, 150, 100, 100, KCF_NONE },

    // top letter row
    { 0x0F,   L"Tab",     0,    250, 150, 100, KCF_NONE },
    { 0x10,   L"Q",       150,  250, 100, 100, KCF_NONE },
    { 0x11,   L"W",       250,  250, 100, 100, KCF_NONE },
    { 0x12,   L"E",       350,  250, 100, 100, KCF_NONE },
    { 0x13,   L"R",       450,  250, 100, 100, KCF_NONE },
    { 0x14,   L"T",       550,  250, 100, 100, KCF_NONE },
    { 0x15,   L"Y",       650,  250, 100, 100, KCF_NONE },
    { 0x16,   L"U",       750,  250, 100, 100, KCF_NONE },
    { 0x17,   L"I",       850,  250, 100, 100, KCF_NONE },
    { 0x18,   L"O",       950,  250, 100, 100, KCF_NONE },
    { 0x19,   L"P",       1050, 250, 100, 100, KCF_NONE },
    { 0x1A,   L"[",       1150, 250, 100, 100, KCF_NONE },
    { 0x1B,   L"]",       1250, 250, 100, 100, KCF_NONE },
    { 0x2B,   L"\\",      1350, 250, 150, 100, KCF_ANSI_ONLY },
    { 0xE053, L"Del",     1525, 250, 100, 100, KCF_NONE },
    { 0xE04F, L"End",     1625, 250, 100, 100, KCF_NONE },
    { 0xE051, L"PgDn",    1725, 250, 100, 100, KCF_NONE },

    // home row
    { 0x3A,   L"Caps",    0,    350, 175, 100, KCF_NONE },
    { 0x1E,   L"A",       175,  350, 100, 100, KCF_NONE },
    { 0x1F,   L"S",       275,  350, 100, 100, KCF_NONE },
    { 0x20,   L"D",       375,  350, 100, 100, KCF_NONE },
    { 0x21,   L"F",       475,  350, 100, 100, KCF_NONE },
    { 0x22,   L"G",       575,  350, 100, 100, KCF_NONE },
    { 0x23,   L"H",       675,  350, 100, 100, KCF_NONE },
    { 0x24,   L"J",       775,  350, 100, 100, KCF_NONE },
    { 0x25,   L"K",       875,  350, 100, 100, KCF_NONE },
    { 0x26,   L"L",       975,  350, 100, 100, KCF_NONE },
    { 0x27,   L";",       1075, 350, 100, 100, KCF_NONE },
    { 0x28,   L"'",       1175, 350, 100, 100, KCF_NONE },
    { 0x1C,   L"Enter",   1275, 350, 225, 100, KCF_ANSI_ONLY },
    { 0x2B,   L"#",       1275, 350, 100, 100, KCF_ISO_ONLY },
    { 0x1C,   L"Enter",   1350, 250, 150, 200, KCF_ISO_ONLY },

    // bottom letter row
    { 0x2A,   L"Shift",   0,    450, 225, 100, KCF_ANSI_ONLY },
    { 0x2A,   L"Shift",   0,    450, 125, 100, KCF_ISO_ONLY },
    { 0x56,   L"\\",      125,  450, 100, 100, KCF_ISO_ONLY },
    { 0x2C,   L"Z",       225,  450, 100, 100, KCF_NONE },
    { 0x2D,   L"X",       325,  450, 100, 100, KCF_NONE },
    { 0x2E,   L"C",       425,  450, 100, 100, KCF_NONE },
    { 0x2F,   L"V",       525,  450, 100, 100, KCF_NONE },
    { 0x30,   L"B",       625,  450, 100, 100, KCF_NONE },
    { 0x31,   L"N",       725,  450, 100, 100, KCF_NONE },
    { 0x32,   L"M",       825,  450, 100, 100, KCF_NONE },
    { 0x33,   L",",       925,  450, 100, 100, KCF_NONE },
    { 0x34,   L".",       1025, 450, 100, 100, KCF_NONE },
    { 0x35,   L"/",       1125, 450, 100, 100, KCF_NONE },
    { 0x36,   L"Shift",   1225, 450, 275, 100, KCF_NONE },
    { 0xE048, L"\x2191",  1625, 450, 100, 100, KCF_NONE },

    // modifier row
    { 0x1D,   L"Ctrl",    0,    550, 125, 100, KCF_NONE },
    { 0xE05B, L"Win",     125,  550, 125, 100, KCF_NONE },
    { 0x38,   L"Alt",     250,  550, 125, 100, KCF_NONE },
    { 0x39,   L"Space",   375,  550, 625, 100, KCF_NONE },
    { 0xE038, L"Alt",     1000, 550, 125, 100, KCF_NONE },
    { kNoKey, L"Fn",      1125, 550, 125, 100, KCF_UNBINDABLE },
    { 0xE05D, L"Menu",    1250, 550, 125, 100, KCF_NONE },
    { 0xE01D, L"Ctrl",    1375, 550, 125, 100, KCF_NONE },
    { 0xE04B, L"\x2190",  1525, 550, 100, 100, KCF_NONE },
    { 0xE050, L"\x2193",  1625, 550, 100, 100, KCF_NONE },
    { 0xE04D, L"\x2192",  1725, 550, 100, 100, KCF_NONE },
};

constexpr int kBoardW = 1825;
constexpr int kBoardH = 650;

// The MX Keys Mini for Mac, measured off Logitech's top-down render: 15 units
// wide with a 2u delete, 1.5u tab and backslash, 1.75u caps, 2.25u return,
// 2.25u and 2.75u shifts and a 5.5u space, fn and the two cmd keys at 1.125u.
// The function row is shorter than the rest, 0.79 of a unit, and all four
// arrows are half-height: up over down, left and right beside them in the
// lower half. On Windows its modifiers arrive as what they are on a Mac:
// control as Ctrl, option as Alt, cmd as Win. Fn is handled in the keyboard
// and never arrives; the lock key beside volume-up does not reach a hook as
// a plain scancode either.
const KeyCap kMiniBoard[] = {
    // function row
    { 0x01,   L"esc",     0,    0,   100, 79, KCF_NONE },
    { 0x3B,   L"F1",      100,  0,   100, 79, KCF_NONE },
    { 0x3C,   L"F2",      200,  0,   100, 79, KCF_NONE },
    { 0x3D,   L"F3",      300,  0,   100, 79, KCF_NONE },
    { 0x3E,   L"F4",      400,  0,   100, 79, KCF_NONE },
    { 0x3F,   L"F5",      500,  0,   100, 79, KCF_NONE },
    { 0x40,   L"F6",      600,  0,   100, 79, KCF_NONE },
    { 0x41,   L"F7",      700,  0,   100, 79, KCF_NONE },
    { 0x42,   L"F8",      800,  0,   100, 79, KCF_NONE },
    { 0x43,   L"F9",      900,  0,   100, 79, KCF_NONE },
    { 0x44,   L"F10",     1000, 0,   100, 79, KCF_NONE },
    { 0x57,   L"F11",     1100, 0,   100, 79, KCF_NONE },
    { 0x58,   L"F12",     1200, 0,   100, 79, KCF_NONE },
    { 0xE030, L"vol+",    1300, 0,   100, 79, KCF_NONE },
    { kNoKey, L"lock",    1400, 0,   100, 79, KCF_UNBINDABLE },

    // number row
    { 0x29,   L"`",       0,    79,  100, 100, KCF_NONE },
    { 0x02,   L"1",       100,  79,  100, 100, KCF_NONE },
    { 0x03,   L"2",       200,  79,  100, 100, KCF_NONE },
    { 0x04,   L"3",       300,  79,  100, 100, KCF_NONE },
    { 0x05,   L"4",       400,  79,  100, 100, KCF_NONE },
    { 0x06,   L"5",       500,  79,  100, 100, KCF_NONE },
    { 0x07,   L"6",       600,  79,  100, 100, KCF_NONE },
    { 0x08,   L"7",       700,  79,  100, 100, KCF_NONE },
    { 0x09,   L"8",       800,  79,  100, 100, KCF_NONE },
    { 0x0A,   L"9",       900,  79,  100, 100, KCF_NONE },
    { 0x0B,   L"0",       1000, 79,  100, 100, KCF_NONE },
    { 0x0C,   L"-",       1100, 79,  100, 100, KCF_NONE },
    { 0x0D,   L"=",       1200, 79,  100, 100, KCF_NONE },
    { 0x0E,   L"delete",  1300, 79,  200, 100, KCF_NONE },

    // top letter row
    { 0x0F,   L"tab",     0,    179, 150, 100, KCF_NONE },
    { 0x10,   L"Q",       150,  179, 100, 100, KCF_NONE },
    { 0x11,   L"W",       250,  179, 100, 100, KCF_NONE },
    { 0x12,   L"E",       350,  179, 100, 100, KCF_NONE },
    { 0x13,   L"R",       450,  179, 100, 100, KCF_NONE },
    { 0x14,   L"T",       550,  179, 100, 100, KCF_NONE },
    { 0x15,   L"Y",       650,  179, 100, 100, KCF_NONE },
    { 0x16,   L"U",       750,  179, 100, 100, KCF_NONE },
    { 0x17,   L"I",       850,  179, 100, 100, KCF_NONE },
    { 0x18,   L"O",       950,  179, 100, 100, KCF_NONE },
    { 0x19,   L"P",       1050, 179, 100, 100, KCF_NONE },
    { 0x1A,   L"[",       1150, 179, 100, 100, KCF_NONE },
    { 0x1B,   L"]",       1250, 179, 100, 100, KCF_NONE },
    { 0x2B,   L"\\",      1350, 179, 150, 100, KCF_ANSI_ONLY },

    // home row
    { 0x3A,   L"caps",    0,    279, 175, 100, KCF_NONE },
    { 0x1E,   L"A",       175,  279, 100, 100, KCF_NONE },
    { 0x1F,   L"S",       275,  279, 100, 100, KCF_NONE },
    { 0x20,   L"D",       375,  279, 100, 100, KCF_NONE },
    { 0x21,   L"F",       475,  279, 100, 100, KCF_NONE },
    { 0x22,   L"G",       575,  279, 100, 100, KCF_NONE },
    { 0x23,   L"H",       675,  279, 100, 100, KCF_NONE },
    { 0x24,   L"J",       775,  279, 100, 100, KCF_NONE },
    { 0x25,   L"K",       875,  279, 100, 100, KCF_NONE },
    { 0x26,   L"L",       975,  279, 100, 100, KCF_NONE },
    { 0x27,   L";",       1075, 279, 100, 100, KCF_NONE },
    { 0x28,   L"'",       1175, 279, 100, 100, KCF_NONE },
    { 0x1C,   L"return",  1275, 279, 225, 100, KCF_ANSI_ONLY },
    { 0x2B,   L"#",       1275, 279, 100, 100, KCF_ISO_ONLY },
    { 0x1C,   L"return",  1375, 179, 125, 200, KCF_ISO_ONLY },

    // bottom letter row
    { 0x2A,   L"shift",   0,    379, 225, 100, KCF_ANSI_ONLY },
    { 0x2A,   L"shift",   0,    379, 125, 100, KCF_ISO_ONLY },
    { 0x56,   L"\\",      125,  379, 100, 100, KCF_ISO_ONLY },
    { 0x2C,   L"Z",       225,  379, 100, 100, KCF_NONE },
    { 0x2D,   L"X",       325,  379, 100, 100, KCF_NONE },
    { 0x2E,   L"C",       425,  379, 100, 100, KCF_NONE },
    { 0x2F,   L"V",       525,  379, 100, 100, KCF_NONE },
    { 0x30,   L"B",       625,  379, 100, 100, KCF_NONE },
    { 0x31,   L"N",       725,  379, 100, 100, KCF_NONE },
    { 0x32,   L"M",       825,  379, 100, 100, KCF_NONE },
    { 0x33,   L",",       925,  379, 100, 100, KCF_NONE },
    { 0x34,   L".",       1025, 379, 100, 100, KCF_NONE },
    { 0x35,   L"/",       1125, 379, 100, 100, KCF_NONE },
    { 0x36,   L"shift",   1225, 379, 275, 100, KCF_NONE },

    // modifier row
    { kNoKey, L"fn",      0,    479, 113, 100, KCF_UNBINDABLE },
    { 0x1D,   L"ctrl",    113,  479, 100, 100, KCF_NONE },
    { 0x38,   L"opt",     213,  479, 100, 100, KCF_NONE },
    { 0xE05B, L"cmd",     313,  479, 112, 100, KCF_NONE },
    { 0x39,   L"",        425,  479, 550, 100, KCF_NONE },
    { 0xE05C, L"cmd",     975,  479, 112, 100, KCF_NONE },
    { 0xE038, L"opt",     1087, 479, 100, 100, KCF_NONE },
    { 0xE04B, L"\x2190",  1187, 529, 100, 50,  KCF_NONE },
    { 0xE048, L"\x2191",  1287, 479, 100, 50,  KCF_NONE },
    { 0xE050, L"\x2193",  1287, 529, 100, 50,  KCF_NONE },
    { 0xE04D, L"\x2192",  1387, 529, 113, 50,  KCF_NONE },
};

constexpr int kMiniBoardW = 1500;
constexpr int kMiniBoardH = 579;

// The ROG Falchion RX Low Profile, measured off ASUS's top-down render: 68 keys
// over 15.75 units, with Ins, Del, PgUp and PgDn down the right-hand column.
// Backspace is 1.75u, backslash 1.25u, return 2u, the right shift 1.5u and the
// space 5.25u, with seven 1.25u modifiers around it. Only the ANSI board is
// drawn, so the layout setting does not change this picture. Fn is handled in
// the keyboard; the touch strip and multi-function button are not keys.
const KeyCap kFalchionBoard[] = {
    // number row
    { 0x01,   L"Esc",     0,    0,   100, 100, KCF_NONE },
    { 0x02,   L"1",       100,  0,   100, 100, KCF_NONE },
    { 0x03,   L"2",       200,  0,   100, 100, KCF_NONE },
    { 0x04,   L"3",       300,  0,   100, 100, KCF_NONE },
    { 0x05,   L"4",       400,  0,   100, 100, KCF_NONE },
    { 0x06,   L"5",       500,  0,   100, 100, KCF_NONE },
    { 0x07,   L"6",       600,  0,   100, 100, KCF_NONE },
    { 0x08,   L"7",       700,  0,   100, 100, KCF_NONE },
    { 0x09,   L"8",       800,  0,   100, 100, KCF_NONE },
    { 0x0A,   L"9",       900,  0,   100, 100, KCF_NONE },
    { 0x0B,   L"0",       1000, 0,   100, 100, KCF_NONE },
    { 0x0C,   L"-",       1100, 0,   100, 100, KCF_NONE },
    { 0x0D,   L"=",       1200, 0,   100, 100, KCF_NONE },
    { 0x0E,   L"Bksp",    1300, 0,   175, 100, KCF_NONE },
    { 0xE052, L"Ins",     1475, 0,   100, 100, KCF_NONE },

    // top letter row
    { 0x0F,   L"Tab",     0,    100, 150, 100, KCF_NONE },
    { 0x10,   L"Q",       150,  100, 100, 100, KCF_NONE },
    { 0x11,   L"W",       250,  100, 100, 100, KCF_NONE },
    { 0x12,   L"E",       350,  100, 100, 100, KCF_NONE },
    { 0x13,   L"R",       450,  100, 100, 100, KCF_NONE },
    { 0x14,   L"T",       550,  100, 100, 100, KCF_NONE },
    { 0x15,   L"Y",       650,  100, 100, 100, KCF_NONE },
    { 0x16,   L"U",       750,  100, 100, 100, KCF_NONE },
    { 0x17,   L"I",       850,  100, 100, 100, KCF_NONE },
    { 0x18,   L"O",       950,  100, 100, 100, KCF_NONE },
    { 0x19,   L"P",       1050, 100, 100, 100, KCF_NONE },
    { 0x1A,   L"[",       1150, 100, 100, 100, KCF_NONE },
    { 0x1B,   L"]",       1250, 100, 100, 100, KCF_NONE },
    { 0x2B,   L"\\",      1350, 100, 125, 100, KCF_NONE },
    { 0xE053, L"Del",     1475, 100, 100, 100, KCF_NONE },

    // home row
    { 0x3A,   L"Caps",    0,    200, 175, 100, KCF_NONE },
    { 0x1E,   L"A",       175,  200, 100, 100, KCF_NONE },
    { 0x1F,   L"S",       275,  200, 100, 100, KCF_NONE },
    { 0x20,   L"D",       375,  200, 100, 100, KCF_NONE },
    { 0x21,   L"F",       475,  200, 100, 100, KCF_NONE },
    { 0x22,   L"G",       575,  200, 100, 100, KCF_NONE },
    { 0x23,   L"H",       675,  200, 100, 100, KCF_NONE },
    { 0x24,   L"J",       775,  200, 100, 100, KCF_NONE },
    { 0x25,   L"K",       875,  200, 100, 100, KCF_NONE },
    { 0x26,   L"L",       975,  200, 100, 100, KCF_NONE },
    { 0x27,   L";",       1075, 200, 100, 100, KCF_NONE },
    { 0x28,   L"'",       1175, 200, 100, 100, KCF_NONE },
    { 0x1C,   L"Enter",   1275, 200, 200, 100, KCF_NONE },
    { 0xE049, L"PgUp",    1475, 200, 100, 100, KCF_NONE },

    // bottom letter row
    { 0x2A,   L"Shift",   0,    300, 225, 100, KCF_NONE },
    { 0x2C,   L"Z",       225,  300, 100, 100, KCF_NONE },
    { 0x2D,   L"X",       325,  300, 100, 100, KCF_NONE },
    { 0x2E,   L"C",       425,  300, 100, 100, KCF_NONE },
    { 0x2F,   L"V",       525,  300, 100, 100, KCF_NONE },
    { 0x30,   L"B",       625,  300, 100, 100, KCF_NONE },
    { 0x31,   L"N",       725,  300, 100, 100, KCF_NONE },
    { 0x32,   L"M",       825,  300, 100, 100, KCF_NONE },
    { 0x33,   L",",       925,  300, 100, 100, KCF_NONE },
    { 0x34,   L".",       1025, 300, 100, 100, KCF_NONE },
    { 0x35,   L"/",       1125, 300, 100, 100, KCF_NONE },
    { 0x36,   L"Shift",   1225, 300, 150, 100, KCF_NONE },
    { 0xE048, L"\x2191",  1375, 300, 100, 100, KCF_NONE },
    { 0xE051, L"PgDn",    1475, 300, 100, 100, KCF_NONE },

    // modifier row
    { 0x1D,   L"Ctrl",    0,    400, 125, 100, KCF_NONE },
    { 0xE05B, L"Win",     125,  400, 125, 100, KCF_NONE },
    { 0x38,   L"Alt",     250,  400, 125, 100, KCF_NONE },
    { 0x39,   L"Space",   375,  400, 525, 100, KCF_NONE },
    { 0xE038, L"Alt",     900,  400, 125, 100, KCF_NONE },
    { kNoKey, L"Fn",      1025, 400, 125, 100, KCF_UNBINDABLE },
    { 0xE01D, L"Ctrl",    1150, 400, 125, 100, KCF_NONE },
    { 0xE04B, L"\x2190",  1275, 400, 100, 100, KCF_NONE },
    { 0xE050, L"\x2193",  1375, 400, 100, 100, KCF_NONE },
    { 0xE04D, L"\x2192",  1475, 400, 100, 100, KCF_NONE },
};

constexpr int kFalchionBoardW = 1575;
constexpr int kFalchionBoardH = 500;

// The Logitech G915 TKL, measured off the per-key lamp positions the keyboard
// itself reports through Windows' LampArray API: a 15u block with 1.5u outer
// Ctrls, 1.25u modifiers and a 5.75u space, F1-F8 set a little further left
// than usual, and a media row above. That row and the gap under it are drawn
// shorter than they are. The media keys and the volume roller are consumer
// controls rather than ordinary keys, so they are drawn but can't be bound;
// Fn is handled in the keyboard. The logo and the wireless, game mode and
// brightness buttons are not drawn.
const KeyCap kG915TklBoard[] = {
    // media row
    { 0xE010, L"Prev",   1118, 0,   80, 55, KCF_UNBINDABLE },
    { 0xE022, L"Play",   1212, 0,   80, 55, KCF_UNBINDABLE },
    { 0xE019, L"Next",   1306, 0,   80, 55, KCF_UNBINDABLE },
    { 0xE020, L"Mute",   1399, 0,   80, 55, KCF_UNBINDABLE },
    { kNoKey, L"Volume", 1538, 0,   300, 55, KCF_UNBINDABLE },

    // function row
    { 0x01,   L"Esc",    0,    80,  100, 100, KCF_NONE },
    { 0x3B,   L"F1",     163,  80,  100, 100, KCF_NONE },
    { 0x3C,   L"F2",     263,  80,  100, 100, KCF_NONE },
    { 0x3D,   L"F3",     363,  80,  100, 100, KCF_NONE },
    { 0x3E,   L"F4",     463,  80,  100, 100, KCF_NONE },
    { 0x3F,   L"F5",     633,  80,  100, 100, KCF_NONE },
    { 0x40,   L"F6",     733,  80,  100, 100, KCF_NONE },
    { 0x41,   L"F7",     833,  80,  100, 100, KCF_NONE },
    { 0x42,   L"F8",     933,  80,  100, 100, KCF_NONE },
    { 0x43,   L"F9",     1100, 80,  100, 100, KCF_NONE },
    { 0x44,   L"F10",    1200, 80,  100, 100, KCF_NONE },
    { 0x57,   L"F11",    1300, 80,  100, 100, KCF_NONE },
    { 0x58,   L"F12",    1400, 80,  100, 100, KCF_NONE },
    { 0xE037, L"PrtSc",  1538, 80,  100, 100, KCF_UNBINDABLE },
    { 0x46,   L"ScrLk",  1638, 80,  100, 100, KCF_NONE },
    { 0x45,   L"Pause",  1738, 80,  100, 100, KCF_UNBINDABLE },

    // number row
    { 0x29,   L"`",      0,    207, 100, 100, KCF_NONE },
    { 0x02,   L"1",      100,  207, 100, 100, KCF_NONE },
    { 0x03,   L"2",      200,  207, 100, 100, KCF_NONE },
    { 0x04,   L"3",      300,  207, 100, 100, KCF_NONE },
    { 0x05,   L"4",      400,  207, 100, 100, KCF_NONE },
    { 0x06,   L"5",      500,  207, 100, 100, KCF_NONE },
    { 0x07,   L"6",      600,  207, 100, 100, KCF_NONE },
    { 0x08,   L"7",      700,  207, 100, 100, KCF_NONE },
    { 0x09,   L"8",      800,  207, 100, 100, KCF_NONE },
    { 0x0A,   L"9",      900,  207, 100, 100, KCF_NONE },
    { 0x0B,   L"0",      1000, 207, 100, 100, KCF_NONE },
    { 0x0C,   L"-",      1100, 207, 100, 100, KCF_NONE },
    { 0x0D,   L"=",      1200, 207, 100, 100, KCF_NONE },
    { 0x0E,   L"Bksp",   1300, 207, 200, 100, KCF_NONE },
    { 0xE052, L"Ins",    1538, 207, 100, 100, KCF_NONE },
    { 0xE047, L"Home",   1638, 207, 100, 100, KCF_NONE },
    { 0xE049, L"PgUp",   1738, 207, 100, 100, KCF_NONE },

    // top letter row
    { 0x0F,   L"Tab",    0,    307, 150, 100, KCF_NONE },
    { 0x10,   L"Q",      150,  307, 100, 100, KCF_NONE },
    { 0x11,   L"W",      250,  307, 100, 100, KCF_NONE },
    { 0x12,   L"E",      350,  307, 100, 100, KCF_NONE },
    { 0x13,   L"R",      450,  307, 100, 100, KCF_NONE },
    { 0x14,   L"T",      550,  307, 100, 100, KCF_NONE },
    { 0x15,   L"Y",      650,  307, 100, 100, KCF_NONE },
    { 0x16,   L"U",      750,  307, 100, 100, KCF_NONE },
    { 0x17,   L"I",      850,  307, 100, 100, KCF_NONE },
    { 0x18,   L"O",      950,  307, 100, 100, KCF_NONE },
    { 0x19,   L"P",      1050, 307, 100, 100, KCF_NONE },
    { 0x1A,   L"[",      1150, 307, 100, 100, KCF_NONE },
    { 0x1B,   L"]",      1250, 307, 100, 100, KCF_NONE },
    { 0x2B,   L"\\",     1350, 307, 150, 100, KCF_ANSI_ONLY },
    { 0xE053, L"Del",    1538, 307, 100, 100, KCF_NONE },
    { 0xE04F, L"End",    1638, 307, 100, 100, KCF_NONE },
    { 0xE051, L"PgDn",   1738, 307, 100, 100, KCF_NONE },

    // home row
    { 0x3A,   L"Caps",   0,    407, 175, 100, KCF_NONE },
    { 0x1E,   L"A",      175,  407, 100, 100, KCF_NONE },
    { 0x1F,   L"S",      275,  407, 100, 100, KCF_NONE },
    { 0x20,   L"D",      375,  407, 100, 100, KCF_NONE },
    { 0x21,   L"F",      475,  407, 100, 100, KCF_NONE },
    { 0x22,   L"G",      575,  407, 100, 100, KCF_NONE },
    { 0x23,   L"H",      675,  407, 100, 100, KCF_NONE },
    { 0x24,   L"J",      775,  407, 100, 100, KCF_NONE },
    { 0x25,   L"K",      875,  407, 100, 100, KCF_NONE },
    { 0x26,   L"L",      975,  407, 100, 100, KCF_NONE },
    { 0x27,   L";",      1075, 407, 100, 100, KCF_NONE },
    { 0x28,   L"'",      1175, 407, 100, 100, KCF_NONE },
    { 0x1C,   L"Enter",  1275, 407, 225, 100, KCF_ANSI_ONLY },
    { 0x2B,   L"#",      1275, 407, 100, 100, KCF_ISO_ONLY },
    { 0x1C,   L"Enter",  1375, 307, 125, 200, KCF_ISO_ONLY },

    // bottom letter row
    { 0x2A,   L"Shift",  0,    507, 225, 100, KCF_ANSI_ONLY },
    { 0x2A,   L"Shift",  0,    507, 125, 100, KCF_ISO_ONLY },
    { 0x56,   L"\\",     125,  507, 100, 100, KCF_ISO_ONLY },
    { 0x2C,   L"Z",      225,  507, 100, 100, KCF_NONE },
    { 0x2D,   L"X",      325,  507, 100, 100, KCF_NONE },
    { 0x2E,   L"C",      425,  507, 100, 100, KCF_NONE },
    { 0x2F,   L"V",      525,  507, 100, 100, KCF_NONE },
    { 0x30,   L"B",      625,  507, 100, 100, KCF_NONE },
    { 0x31,   L"N",      725,  507, 100, 100, KCF_NONE },
    { 0x32,   L"M",      825,  507, 100, 100, KCF_NONE },
    { 0x33,   L",",      925,  507, 100, 100, KCF_NONE },
    { 0x34,   L".",      1025, 507, 100, 100, KCF_NONE },
    { 0x35,   L"/",      1125, 507, 100, 100, KCF_NONE },
    { 0x36,   L"Shift",  1225, 507, 275, 100, KCF_NONE },
    { 0xE048, L"\x2191", 1638, 507, 100, 100, KCF_NONE },

    // modifier row
    { 0x1D,   L"Ctrl",   0,    607, 150, 100, KCF_NONE },
    { 0xE05B, L"Win",    150,  607, 125, 100, KCF_NONE },
    { 0x38,   L"Alt",    275,  607, 125, 100, KCF_NONE },
    { 0x39,   L"Space",  400,  607, 575, 100, KCF_NONE },
    { 0xE038, L"Alt",    975,  607, 125, 100, KCF_NONE },
    { kNoKey, L"Fn",     1100, 607, 125, 100, KCF_UNBINDABLE },
    { 0xE05D, L"Menu",   1225, 607, 125, 100, KCF_NONE },
    { 0xE01D, L"Ctrl",   1350, 607, 150, 100, KCF_NONE },
    { 0xE04B, L"\x2190", 1538, 607, 100, 100, KCF_NONE },
    { 0xE050, L"\x2193", 1638, 607, 100, 100, KCF_NONE },
    { 0xE04D, L"\x2192", 1738, 607, 100, 100, KCF_NONE },
};

constexpr int kG915TklBoardW = 1838;
constexpr int kG915TklBoardH = 707;


std::vector<KeyCap> g_ansi;
std::vector<KeyCap> g_iso;
std::vector<KeyCap> g_miniAnsi;
std::vector<KeyCap> g_miniIso;
std::vector<KeyCap> g_g915Ansi;
std::vector<KeyCap> g_g915Iso;

template <size_t N>
void Filter(const KeyCap (&all)[N], std::vector<KeyCap>& ansi, std::vector<KeyCap>& iso)
{
    for (const KeyCap& k : all) {
        if (!(k.flags & KCF_ISO_ONLY))
            ansi.push_back(k);
        if (!(k.flags & KCF_ANSI_ONLY))
            iso.push_back(k);
    }
}

void BuildFilteredBoards()
{
    if (!g_ansi.empty())
        return;
    Filter(kBoard, g_ansi, g_iso);
    Filter(kMiniBoard, g_miniAnsi, g_miniIso);
    Filter(kG915TklBoard, g_g915Ansi, g_g915Iso);
}

// ------------------------------------------------------------------ naming



std::string ToAscii(const std::wstring& s)
{
    std::string out;
    for (wchar_t c : s)
        out += (c >= 32 && c < 127) ? static_cast<char>(c) : '?';
    return out;
}

// -------------------------------------------------------------- the control

constexpr UINT kCaptureTimer = 1;
constexpr UINT kCaptureTimeoutMs = 15000;

constexpr UINT kMenuPressKey = 1;
constexpr UINT kMenuLayer = 2;
constexpr UINT kMenuWinKey = 3;
constexpr UINT kMenuDesktopPrev = 5;
constexpr UINT kMenuDesktopNext = 6;
constexpr UINT kMenuClear = 7;
constexpr UINT kMenuSwitcher = 8;

struct KbState {
    Config* cfg = nullptr;
    int view = 0;   // 0 = base, 1 = nav
    int hot = -1;
    int selected = -1;
    bool capturing = false;
    KeyId pendingUp = kNoKey; // keyup of the captured key, still to swallow
    std::wstring status;
};

// Only one capture is ever armed (the settings dialog is modal), so the hook
// needs a single place to look.

HWND g_captureHwnd = nullptr;


KbState* State(HWND hwnd)
{
    return reinterpret_cast<KbState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

// The picker follows the layout of the config being edited, which is not the
// live one while the dialog is open.
// Roles change how the hook behaves; a plain Action::Key only changes which
// key arrives. Only a role can drive the layer or the switcher.
bool BindIsRole(const Bind& b)
{
    switch (b.action) {
    case Action::Layer:
    case Action::WinKey:
    case Action::Switcher:
    case Action::DesktopPrev:
    case Action::DesktopNext:
        return true;
    default:
        return false;
    }
}

Board ActiveBoard(KbState* st)
{
    const Config& cfg = st && st->cfg ? *st->cfg : g_config;
    return BoardKeys(cfg.board, ResolvedLayoutFor(cfg));
}

// The body around the keys: a bezel of about a third of a key on every side,
// with corners rounded the way the real board's are, so the picture reads as
// the keyboard rather than as keys floating on the dialog.
constexpr int kBezel = 35;
constexpr int kBodyRadius = 55;

struct Placement {
    float scale;
    int originX; // of the key area, not the body
    int originY;
};

Placement Place(HWND hwnd, KbState* st)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    const Board extent = ActiveBoard(st);
    const int totalW = extent.width + 2 * kBezel;
    const int totalH = extent.height + 2 * kBezel;
    Placement p;
    p.scale = min(static_cast<float>(w) / totalW, static_cast<float>(h) / totalH);
    p.originX = (w - static_cast<int>(totalW * p.scale)) / 2 + static_cast<int>(kBezel * p.scale);
    p.originY = (h - static_cast<int>(totalH * p.scale)) / 2 + static_cast<int>(kBezel * p.scale);
    return p;
}

const KeyCap* CurrentBoard(KbState* st, int& count)
{
    const Board board = ActiveBoard(st);
    count = board.count;
    return board.keys;
}

Bind* BindFor(KbState* st, KeyId id)
{
    if (!st->cfg || id == kNoKey)
        return nullptr;
    Bind* table = st->view == 0 ? st->cfg->base : st->cfg->nav;
    return &table[KeySlot(id)];
}

void Notify(HWND hwnd)
{
    HWND parent = GetParent(hwnd);
    if (parent)
        SendMessageW(parent, KBM_CHANGED, 0, reinterpret_cast<LPARAM>(hwnd));
}

void EndCapture(HWND hwnd, KbState* st)
{
    if (!st->capturing)
        return;
    st->capturing = false;
    st->pendingUp = kNoKey;
    g_captureHwnd = nullptr;
    KillTimer(hwnd, kCaptureTimer);
}

void BeginCapture(HWND hwnd, KbState* st)
{
    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    if (st->selected < 0 || st->selected >= count)
        return;
    st->capturing = true;
    st->pendingUp = kNoKey;
    g_captureHwnd = hwnd;
    // Every keystroke is swallowed while armed, so it must not be possible to
    // get stuck here: focus loss, a click, Esc, or this timeout all release it.
    SetTimer(hwnd, kCaptureTimer, kCaptureTimeoutMs, nullptr);
    st->status = std::wstring(L"Press the key that ") + KeyName(board[st->selected].id) +
                 L" should send\x2026  (Esc cancels)";
    InvalidateRect(hwnd, nullptr, FALSE);
    Notify(hwnd);
}

void SetStatusForSelection(KbState* st)
{
    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    if (st->selected < 0 || st->selected >= count) {
        int mapped = 0;
        const Bind* table = st->cfg ? (st->view == 0 ? st->cfg->base : st->cfg->nav) : nullptr;
        for (int i = 0; table && i < kKeySlots; ++i)
            mapped += table[i].action != Action::None ? 1 : 0;
        wchar_t buf[96];
        wsprintfW(buf, L"%d key%s mapped on the %s layer.", mapped, mapped == 1 ? L"" : L"s",
                  st->view == 0 ? L"base" : L"nav");
        st->status = buf;
        return;
    }
    const KeyCap& cap = board[st->selected];
    const Bind* bind = BindFor(st, cap.id);
    st->status = std::wstring(KeyName(cap.id)) + L": " +
                 (bind ? DescribeBind(*bind) : L"unbound");
    if (!bind)
        return;
    // Spell the roles out — a role does something no plain remap can, and the
    // name alone does not say what.
    switch (bind->action) {
    case Action::Layer:
        st->status += L" — hold it to reach the nav layer; a lone tap does nothing.";
        break;
    case Action::WinKey:
        st->status += L" — the real Windows key (needs the kernel Scancode Map).";
        break;
    case Action::Switcher:
        st->status += L" — sends nothing on its own; hold it and press Tab for the "
                      L"switcher.";
        break;
    case Action::DesktopPrev:
    case Action::DesktopNext:
        st->status += L" — Ctrl+Win+Arrow.";
        break;
    default:
        break;
    }
}

void ApplyBind(HWND hwnd, KbState* st, const Bind& bind)
{
    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    if (st->selected < 0 || st->selected >= count)
        return;
    Bind* slot = BindFor(st, board[st->selected].id);
    if (!slot)
        return;
    *slot = bind;
    SetStatusForSelection(st);
    InvalidateRect(hwnd, nullptr, FALSE);
    Notify(hwnd);
}

int HitTest(HWND hwnd, POINT pt, float& scale, int& originX, int& originY)
{
    KbState* st = State(hwnd);
    const Placement p = Place(hwnd, st);
    scale = p.scale;
    originX = p.originX;
    originY = p.originY;

    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    for (int i = 0; i < count; ++i) {
        const KeyCap& k = board[i];
        const int x = originX + static_cast<int>(k.x * scale);
        const int y = originY + static_cast<int>(k.y * scale);
        const int kw = static_cast<int>(k.w * scale);
        const int kh = static_cast<int>(k.h * scale);
        if (pt.x >= x && pt.x < x + kw && pt.y >= y && pt.y < y + kh)
            return i;
    }
    return -1;
}

void ShowRoleMenu(HWND hwnd, KbState* st, POINT screenPt)
{
    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    if (st->selected < 0 || st->selected >= count)
        return;
    const KeyCap& cap = board[st->selected];
    if (cap.flags & KCF_UNBINDABLE)
        return;

    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kMenuPressKey, L"Press a key\x2026");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (st->view == 0) {
        AppendMenuW(menu, MF_STRING, kMenuLayer, L"Hold for nav layer");
        AppendMenuW(menu, MF_STRING, kMenuWinKey, L"Windows key");
        AppendMenuW(menu, MF_STRING, kMenuSwitcher, L"Switcher key only");
    } else {
        AppendMenuW(menu, MF_STRING, kMenuDesktopPrev, L"Previous virtual desktop");
        AppendMenuW(menu, MF_STRING, kMenuDesktopNext, L"Next virtual desktop");
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuClear, L"Clear");

    const int cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
                                   screenPt.x, screenPt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);

    Bind bind;
    switch (cmd) {
    case kMenuPressKey:     BeginCapture(hwnd, st); return;
    case kMenuLayer:        bind.action = Action::Layer; break;
    case kMenuWinKey:       bind.action = Action::WinKey; break;
    case kMenuSwitcher:     bind.action = Action::Switcher; break;
    case kMenuDesktopPrev:  bind.action = Action::DesktopPrev; break;
    case kMenuDesktopNext:  bind.action = Action::DesktopNext; break;
    case kMenuClear:        break; // default-constructed Bind is Action::None
    default:                return;
    }
    ApplyBind(hwnd, st, bind);
}

// ------------------------------------------------------------------ drawing

COLORREF Blend(COLORREF a, COLORREF b, int pct)
{
    const int r = (GetRValue(a) * (100 - pct) + GetRValue(b) * pct) / 100;
    const int g = (GetGValue(a) * (100 - pct) + GetGValue(b) * pct) / 100;
    const int bl = (GetBValue(a) * (100 - pct) + GetBValue(b) * pct) / 100;
    return RGB(r, g, bl);
}

void PaintBoard(HWND hwnd, HDC target)
{
    KbState* st = State(hwnd);
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, w, h);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);

    // The dark palette: the body a shade above the dialog, the keys a shade
    // above the body, the accent for anything bound or picked.
    const COLORREF body = RGB(48, 48, 48);
    const COLORREF bodyEdge = RGB(66, 66, 66);
    const COLORREF face = RGB(70, 70, 70);
    const COLORREF faceEdge = RGB(96, 96, 96);
    const COLORREF text = dark::kText;
    const COLORREF accent = dark::kAccent;

    FillRect(dc, &rc, dark::BgBrush());

    const Placement p = Place(hwnd, st);
    const float scale = p.scale;
    const int originX = p.originX;
    const int originY = p.originY;
    const Board extent = ActiveBoard(st);
    {
        const RECT bodyRc{ originX - static_cast<int>(kBezel * scale),
                           originY - static_cast<int>(kBezel * scale),
                           originX + static_cast<int>((extent.width + kBezel) * scale),
                           originY + static_cast<int>((extent.height + kBezel) * scale) };
        dark::RoundBox(dc, bodyRc, max(4, static_cast<int>(kBodyRadius * scale)), body, bodyEdge);
    }

    const int capFontH = max(9, static_cast<int>(34 * scale));
    const int bindFontH = max(8, static_cast<int>(26 * scale));
    HFONT capFont = CreateFontW(-capFontH, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                VARIABLE_PITCH, L"Segoe UI");
    HFONT bindFont = CreateFontW(-bindFontH, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 VARIABLE_PITCH, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, capFont);
    SetBkMode(dc, TRANSPARENT);

    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    for (int i = 0; i < count; ++i) {
        const KeyCap& k = board[i];
        RECT kr;
        kr.left = originX + static_cast<int>(k.x * scale);
        kr.top = originY + static_cast<int>(k.y * scale);
        kr.right = kr.left + static_cast<int>(k.w * scale) - max(1, static_cast<int>(6 * scale));
        kr.bottom = kr.top + static_cast<int>(k.h * scale) - max(1, static_cast<int>(6 * scale));

        const bool unbindable = (k.flags & KCF_UNBINDABLE) != 0;
        const Bind* bind = unbindable ? nullptr : BindFor(st, k.id);
        const bool bound = bind && bind->action != Action::None;
        const bool selected = i == st->selected;
        const bool hot = i == st->hot;

        COLORREF fill = face;
        if (unbindable)      fill = Blend(body, face, 50);
        else if (selected && st->capturing) fill = accent;
        else if (selected)   fill = Blend(face, accent, 60);
        else if (bound)      fill = Blend(face, accent, 30);
        if (hot && !selected)
            fill = Blend(fill, RGB(255, 255, 255), 12);

        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, max(1, static_cast<int>(scale * (selected ? 4 : 2))),
                             bound || selected ? accent : faceEdge);
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        const int radius = max(2, static_cast<int>(14 * scale));
        RoundRect(dc, kr.left, kr.top, kr.right, kr.bottom, radius, radius);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        SetTextColor(dc, unbindable ? Blend(face, text, 45) : text);
        SelectObject(dc, capFont);
        RECT tr = kr;
        tr.top += max(1, static_cast<int>(6 * scale));
        DrawTextW(dc, k.label, -1, &tr,
                  bound ? (DT_CENTER | DT_TOP | DT_SINGLELINE) : (DT_CENTER | DT_VCENTER | DT_SINGLELINE));

        if (bound) {
            SelectObject(dc, bindFont);
            SetTextColor(dc, selected ? text : Blend(text, accent, 35));
            RECT br = kr;
            br.top = kr.top + (kr.bottom - kr.top) / 2;
            br.bottom -= max(1, static_cast<int>(4 * scale));
            // A role and a plain key remap read identically otherwise —
            // "Right Win" and "Windows key" look like the same kind of thing
            // but behave nothing alike, so roles get a marker.
            std::wstring label = BindIsRole(*bind) ? L"\x25C6 " + DescribeBind(*bind)
                                                   : DescribeBind(*bind);
            DrawTextW(dc, label.c_str(), -1, &br,
                      DT_CENTER | DT_BOTTOM | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    }

    SelectObject(dc, oldFont);
    DeleteObject(capFont);
    DeleteObject(bindFont);

    BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

LRESULT CALLBACK KeyboardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    KbState* st = State(hwnd);

    switch (msg) {
    case WM_CREATE: {
        KbState* fresh = new KbState();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(fresh));
        SetStatusForSelection(fresh);
        return 0;
    }
    case WM_DESTROY:
        if (st) {
            EndCapture(hwnd, st);
            delete st;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        return 0;

    case KBM_SETCONFIG:
        if (st) {
            st->cfg = reinterpret_cast<Config*>(wParam);
            st->selected = -1;
            SetStatusForSelection(st);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case KBM_SETVIEW:
        if (st) {
            EndCapture(hwnd, st);
            st->view = wParam ? 1 : 0;
            st->selected = -1;
            SetStatusForSelection(st);
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
        }
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        PaintBoard(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_MOUSEMOVE: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        float scale; int ox, oy;
        const int hit = HitTest(hwnd, pt, scale, ox, oy);
        if (st && hit != st->hot) {
            st->hot = hit;
            InvalidateRect(hwnd, nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        if (st && st->hot != -1) {
            st->hot = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        if (!st)
            return 0;
        SetFocus(hwnd);
        // A click always releases an armed capture first, so a stuck picker is
        // never more than one click from recovery.
        const bool wasCapturing = st->capturing;
        EndCapture(hwnd, st);

        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        float scale; int ox, oy;
        const int hit = HitTest(hwnd, pt, scale, ox, oy);
        st->selected = hit;
        SetStatusForSelection(st);

        int count = 0;
        const KeyCap* board = CurrentBoard(st, count);
        if (hit >= 0 && (board[hit].flags & KCF_UNBINDABLE)) {
            st->status = std::wstring(board[hit].label) +
                         L" never reaches Windows, so it cannot be remapped here.";
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
            return 0;
        }
        if (hit < 0) {
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
            return 0;
        }
        if (msg == WM_RBUTTONDOWN) {
            POINT screen = pt;
            ClientToScreen(hwnd, &screen);
            InvalidateRect(hwnd, nullptr, FALSE);
            ShowRoleMenu(hwnd, st, screen);
        } else if (!wasCapturing) {
            BeginCapture(hwnd, st);
        } else {
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
        }
        return 0;
    }

    case WM_TIMER:
        if (st && wParam == kCaptureTimer) {
            EndCapture(hwnd, st);
            SetStatusForSelection(st);
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
        }
        return 0;

    case WM_KILLFOCUS:
        if (st) {
            EndCapture(hwnd, st);
            SetStatusForSelection(st);
            InvalidateRect(hwnd, nullptr, FALSE);
            Notify(hwnd);
        }
        return 0;

    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

// ------------------------------------------------------------ public surface

Board BoardKeys(BoardShape shape, BoardLayout layout)
{
    if (shape == BoardShape::FalchionRxLowProfile)
        return Board{ kFalchionBoard, static_cast<int>(std::size(kFalchionBoard)),
                      kFalchionBoardW, kFalchionBoardH };

    BuildFilteredBoards();
    const bool iso = layout == BoardLayout::Iso;
    if (shape == BoardShape::G915Tkl) {
        const std::vector<KeyCap>& g915 = iso ? g_g915Iso : g_g915Ansi;
        return Board{ g915.data(), static_cast<int>(g915.size()),
                      kG915TklBoardW, kG915TklBoardH };
    }
    const bool mini = shape == BoardShape::MxKeysMiniMac;
    const std::vector<KeyCap>& keys = mini ? (iso ? g_miniIso : g_miniAnsi)
                                           : (iso ? g_iso : g_ansi);
    return Board{ keys.data(), static_cast<int>(keys.size()),
                  mini ? kMiniBoardW : kBoardW, mini ? kMiniBoardH : kBoardH };
}


std::wstring DescribeBind(const Bind& bind)
{
    switch (bind.action) {
    case Action::Key:         return KeyName(bind.target);
    case Action::Layer:       return L"nav layer";
    case Action::WinKey:      return L"Windows key";
    case Action::Switcher:    return L"switcher key";
    case Action::DesktopPrev: return L"prev desktop";
    case Action::DesktopNext: return L"next desktop";
    case Action::None:        break;
    }
    return L"unbound";
}

std::string DescribeBindAscii(KeyId id, const Bind& bind)
{
    return ToAscii(KeyName(id)) + " -> " + ToAscii(DescribeBind(bind));
}

void RegisterKeyboardControl(HINSTANCE instance)
{
    WNDCLASSW wc = {};
    wc.lpfnWndProc = KeyboardWndProc;
    wc.hInstance = instance;
    wc.lpszClassName = kKeyboardClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);
}

std::wstring KeyboardStatusText(HWND control)
{
    KbState* st = State(control);
    return st ? st->status : std::wstring();
}

std::wstring DescribeChordAction(const ChordBinding& b)
{
    switch (b.action) {
    case ChordAction::StartMenu:     return L"Start menu";
    case ChordAction::InputLanguage: return L"Switch input language";
    case ChordAction::SendChord:     return L"sends " + DescribeChord(b.to);
    case ChordAction::Launchpad:     return L"Launchpad";
    case ChordAction::None:          break;
    }
    return L"nothing";
}

std::wstring DescribeChordBinding(const ChordBinding& b)
{
    return DescribeChord(b.from) + L"   \x2192   " + DescribeChordAction(b);
}

std::string DescribeChordBindingAscii(const ChordBinding& b)
{
    return ToAscii(DescribeChord(b.from)) + " -> " + ToAscii(DescribeChordAction(b));
}

bool CaptureActive()
{
    return g_captureHwnd != nullptr;
}

bool ForwardCaptureKey(KeyId id, bool down)
{
    HWND hwnd = g_captureHwnd;
    if (!hwnd)
        return false;

    KbState* st = State(hwnd);
    if (!st || !st->capturing) {
        g_captureHwnd = nullptr;
        return false;
    }

    if (!down) {
        // Swallow the release of the key we just captured; anything else was
        // already down before we armed, so let it through.
        if (id == st->pendingUp) {
            st->pendingUp = kNoKey;
            return true;
        }
        return false;
    }

    if (id == 0x01) { // Esc cancels
        EndCapture(hwnd, st);
        SetStatusForSelection(st);
        InvalidateRect(hwnd, nullptr, FALSE);
        Notify(hwnd);
        return true;
    }

    int count = 0;
    const KeyCap* board = CurrentBoard(st, count);
    Bind bind;
    if (st->selected >= 0 && st->selected < count && board[st->selected].id == id) {
        // Pointing a key at itself is how you say "leave this one alone".
        bind = Bind();
    } else {
        bind.action = Action::Key;
        bind.target = id;
    }

    st->pendingUp = id;
    st->capturing = false;
    g_captureHwnd = nullptr;
    KillTimer(hwnd, kCaptureTimer);
    ApplyBind(hwnd, st, bind);
    return true;
}
