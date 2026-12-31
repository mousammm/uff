#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>

static int xerror(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }
void sigchld(int unused);

#define ARRAY_LEN(x) (sizeof(x)/sizeof(*x))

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

typedef union {
    const char **com;
    const int i;
} Arg;

typedef struct {
    unsigned int mod;
    KeySym keysym;
    void (*func)(const Arg arg);
    const Arg arg;
} Key;

void spawn(const Arg arg) {
    if(fork() == 0) {
        if(fork() == 0) {
            if(dpy)
                close(ConnectionNumber(dpy));

            setsid();
            execvp((char*)arg.com[0],(char**)arg.com);
        }
        exit(0);
    }
}

#include "config.h"

void grab_keys(void)
{
    unsigned int mods[] = { 0, LockMask, Mod2Mask, LockMask|Mod2Mask };
    for (size_t i = 0; i < ARRAY_LEN(keys); ++i) {
        KeyCode kc = XKeysymToKeycode(dpy, keys[i].keysym);
        if (!kc) continue;
        for (int m = 0; m < 4; ++m)
            XGrabKey(dpy, kc, keys[i].mod | mods[m], root, True,
                     GrabModeAsync, GrabModeAsync);
    }
}


void tile()
{
    if (client_count == 0) { return; }

    int sw = DisplayWidth(dpy, screen);
    int sh = DisplayHeight(dpy, screen);

    if (client_count == 1) {
        XSetWindowBorderWidth(dpy, clients[0].win, 1);
        XSetWindowBorder(dpy,clients[0].win, COLOR_FOCUS);
        XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw-2, sh-2);
        XFlush(dpy);
        return; 
    }

    XMoveResizeWindow(dpy, clients[0].win, 0, 0, sw/2-2, sh-2);

    XSetWindowBorderWidth(dpy, clients[1].win, 1);
    XSetWindowBorder(dpy, clients[1].win, COLOR_UNFOCUS);
    XMoveResizeWindow(dpy, clients[1].win, sw/2, 0, sw/2-2, sh-2);
}

int main(void)
{
    if(!(dpy = XOpenDisplay(NULL))) {
        fprintf(stderr, "Cannot open display\n");
        exit(EXIT_FAILURE);
    }

    XSetErrorHandler(xerror);
    sigchld(0); // kill zombie process?

    screen        = DefaultScreen(dpy);
    root          = RootWindow(dpy, screen);
    screen_width  = XDisplayWidth(dpy, screen);
    screen_height = XDisplayHeight(dpy, screen);

    XSelectInput(dpy,  root, SubstructureRedirectMask | SubstructureNotifyMask);
    grab_keys();
    XSync(dpy, False);

    XEvent ev;
    for (;;) {
        XNextEvent(dpy, &ev);

        switch (ev.type) {
        case KeyPress: {
            unsigned int clean = ev.xkey.state & ~(LockMask | Mod2Mask);

            for (size_t i = 0; i < ARRAY_LEN(keys); ++i) {
                if (keys[i].mod == clean &&
                    keys[i].keysym == XLookupKeysym(&ev.xkey, 0)) {
                    keys[i].func(keys[i].arg);
                    break;
                }
            }
            break;
        }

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

        case ConfigureNotify:
            printf("TODO: ConfigureNotify to be done\n");
            break;

        case ConfigureRequest:
            printf("TODO: ConfigureRequest to be done\n");
            break;

        }
    }

    XCloseDisplay(dpy);
    exit(EXIT_SUCCESS);
}

void sigchld(int unused)
{
    (void)unused;
    signal(SIGCHLD, sigchld);
    while (waitpid(-1, NULL, WNOHANG) > 0);
}
