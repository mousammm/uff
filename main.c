#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <X11/Xlib.h>

static Display *dpy;

int main(void) {

    // open display
    // NULL => getenv("DISPLAY")
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Failed to open a display\n");
        exit(EXIT_FAILURE);
    }


    XCloseDisplay(dpy);

    exit(EXIT_SUCCESS);
}
