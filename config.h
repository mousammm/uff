#ifndef CONFIG_H__
#define CONFIG_H__

#if 1
    #define MOD Mod4Mask // super
#else
    #define MOD Mod1Mask // Alt
#endif

#define MASTER_SIZE 0.5

// colors
#define COLOR_FOCUS   0xbc5766
#define COLOR_UNFOCUS 0x888888

// border and gaps
#define BORDER_SIZE     1
#define GAP_SIZE        1

static const char *menu[] = {
	"dmenu_run",
	"-fn", "Iosevka:pixelsize=20",
	"-l",  "20",
	"-nb", "#060606",
	"-sb", "#0e1415",
	NULL
};

const char *term[] = {"st", NULL};

Key keys[] = {
    { MOD,           XK_p,        spawn, {.argv = menu}},
    { MOD|ShiftMask, XK_Return,   spawn, {.argv = term}},
    { MOD|ShiftMask, XK_e,      quit_wm, {0}               },
};

#endif // !CONFIG_H__
