#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <X11/Xlib.h>
#include <X11/Xproto.h>

#define MAX_CLIENTS 256

typedef struct { Window win; } Client;

Client clients[MAX_CLIENTS];
size_t client_count = 0;

void add_client(Window win)
{
    // if client already in array return
    for (size_t i = 0; i < client_count; ++i) {
        if (clients[i].win == win) return; 
    }

    // add new client
    if (client_count < MAX_CLIENTS) {
        clients[client_count++].win = win;
    }
}

void remove_client(Window win)
{
    for (size_t i = 0; i < client_count; ++i) {
        if (clients[i].win == win) {
            clients[i] = clients[--client_count]; 
            return;
        }
    }
}

Display *dpy;
int screen;
Window root; 

void tile()
{
    if (client_count == 0) { return; }

    int sw = DisplayWidth(dpy, screen);
    int sh = DisplayHeight(dpy, screen);

    if (client_count == 1) {
        if (0) {
            XSetWindowBorderWidth(dpy, clients[0].win, 10);
        }
        XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw, sh);
        XFlush(dpy);
        return; 
    }

    XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw/2, sh);
    XMoveResizeWindow(dpy, clients[1].win, sw/2, 0, sw/2, sh);
}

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

        switch (ev.type) {
            case MapRequest: {
                Window new_win = ev.xmaprequest.window;
                XWindowAttributes wa;
                if (XGetWindowAttributes(dpy, new_win, &wa) && wa.override_redirect) {
                    XMapWindow(dpy, new_win);
                    break;
                }
                add_client(new_win);
                XMapWindow(dpy, new_win);
                tile();
                printf("New window = %zd\n", client_count);
                fflush(stdout);
                break;
            }
            case DestroyNotify: {
                remove_client(ev.xdestroywindow.window);
                tile();
                printf("remove client = %zd\n", client_count);
                break;
            }
        
        }
    }

    XCloseDisplay(dpy);

    exit(EXIT_SUCCESS);
}
