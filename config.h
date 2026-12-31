#ifndef CONFIG_H__
#define CONFIG_H__

#if 1
    #define MOD Mod4Mask // super
#else
    #define MOD Mod1Mask // Alt
#endif

// colors
#define COLOR_FOCUS   0xbc5766
#define COLOR_UNFOCUS 0x888888

// border and gaps
#define BORDER_SIZE     1
#define GAP_SIZE        1

const char *dmenucmd[] = {"dmenu_run", NULL};
const char *terminal[] = {"st", NULL};

Key keys[] = {
    { MOD,           XK_p,      spawn, {.argv = dmenucmd}},
    { MOD|ShiftMask, XK_Return, spawn, {.argv = terminal}},
};

#endif // !CONFIG_H__
