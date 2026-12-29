#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <X11/Xlib.h>

Display *dpy;
int screen;
Window root; 

int
xerror(Display *dpy, XErrorEvent *ee)
{
    if (ee->error_code == BadAccess) {
        fprintf(stderr, "Quiting, another wm running?!\n");
        exit(EXIT_FAILURE);
    }

    return 0;
}

int
main(void)
{
    // Open display
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Cannot open display!\n");
        exit(EXIT_FAILURE);
    }

    XSetErrorHandler(xerror);

    // Screen and root window
    screen = DefaultScreen(dpy);
    root = RootWindow(dpy, screen);

    XSelectInput(dpy, root, SubstructureRedirectMask | SubstructureNotifyMask);
    XSync(dpy, False);

    XCloseDisplay(dpy);

    exit(EXIT_SUCCESS);
}
