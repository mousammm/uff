#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <X11/Xlib.h>
#include <X11/Xproto.h>

Display *dpy;
int screen;
Window root; 

int (*x_error_xlib)(Display *, XErrorEvent *);

int x_error_startup(Display *dpy, XErrorEvent *ee)
{
    (void)dpy; (void)ee;
    fprintf(stderr, "Quitting, another wm running?!\n");
    exit(EXIT_FAILURE);
}

int x_error_runtime(Display *dpy, XErrorEvent *ee)
{
	if (ee->error_code == BadWindow
	|| (ee->request_code == X_SetInputFocus && ee->error_code == BadMatch)
	|| (ee->request_code == X_PolyText8 && ee->error_code == BadDrawable)
	|| (ee->request_code == X_PolyFillRectangle && ee->error_code == BadDrawable)
	|| (ee->request_code == X_PolySegment && ee->error_code == BadDrawable)
	|| (ee->request_code == X_ConfigureWindow && ee->error_code == BadMatch)
	|| (ee->request_code == X_GrabButton && ee->error_code == BadAccess)
	|| (ee->request_code == X_GrabKey && ee->error_code == BadAccess)
	|| (ee->request_code == X_CopyArea && ee->error_code == BadDrawable)) { 
        return 0; 
    }

	fprintf(stderr, "FATAL_ERROR: request_code(%d), error_code(%d)\n", ee->request_code, ee->error_code);

	return x_error_xlib(dpy, ee); /* may call exit */
}

int main(void)
{
    // Open display
    dpy = XOpenDisplay(NULL);
    if(!dpy) {
        fprintf(stderr, "Cannot open display!\n");
        exit(EXIT_FAILURE);
    }

    // Screen and root window
    screen = DefaultScreen(dpy);
    root = RootWindow(dpy, screen);

    x_error_xlib = XSetErrorHandler(x_error_startup);
    XSelectInput(dpy, root, SubstructureRedirectMask);
    XSync(dpy, False);
    XSetErrorHandler(x_error_runtime);
    XSync(dpy, False);

    XEvent ev;
    for (;;) {
        XNextEvent(dpy, &ev);
        if (ev.type == MapRequest) {
            XMapWindow(dpy, ev.xmaprequest.window);
        }
    }

    XCloseDisplay(dpy);

    exit(EXIT_SUCCESS);
}
