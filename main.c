#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <X11/Xlib.h>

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
int screen,
    screen_width,
    screen_height;
Window root; 

void tile()
{
    if (client_count == 0) { return; }

    int sw = DisplayWidth(dpy, screen);
    int sh = DisplayHeight(dpy, screen);

    if (client_count == 1) {
        XSetWindowBorderWidth(dpy, clients[0].win, 1);

//#define FOCUS           "rgb:bc/57/66"
        XSetWindowBorder(dpy,clients[0].win,0xbc5766);
        XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw-2, sh-2);
        XFlush(dpy);
        return; 
    }

    XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw/2-2, sh-2);

    XSetWindowBorderWidth(dpy, clients[1].win, 1);
    XSetWindowBorder(dpy,clients[1].win,0xFFFFFF);
    XMoveResizeWindow(dpy, clients[1].win, sw/2, 0, sw/2-2, sh-2);
}

static int xerror() { return 0; };

int main(void)
{
    if(!(dpy = XOpenDisplay(NULL))) exit(EXIT_FAILURE);

    XSetErrorHandler(xerror);

    screen        = DefaultScreen(dpy);
    root          = RootWindow(dpy, screen);
    screen_width  = XDisplayWidth(dpy, screen);
    screen_height = XDisplayHeight(dpy, screen);

    XSelectInput(dpy,  root, SubstructureRedirectMask);
    XDefineCursor(dpy, root, XCreateFontCursor(dpy, 68));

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
