#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>

#define ARRAY_LEN(x) (sizeof(x)/sizeof(*x))

typedef union {
    const char **argv; // argument for spawn
    const int    dt_n; // desktop_num
} Arg;

typedef struct {
    unsigned int mod;
    KeySym       keysym;
    void (*func)(const Arg arg);
    const Arg    arg;
} Key;

//
// variables
//
static Display *dpy;
static int screen;
static int screen_width;
static int screen_height;
static Window root; 

static int quit = 0;
static void quit_wm(const Arg arg) { (void)arg; quit = 1; }

//
// core functions
//
void spawn(const Arg arg) {
    if(fork() == 0) {
        if(fork() == 0) {
            if(dpy)
                close(ConnectionNumber(dpy));

            setsid();
            execvp((char*)arg.argv[0],(char**)arg.argv);
        }
        exit(0);
    }
}

#include "config.h"

//
// setup function
//
static int xerror(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }

void sigchld(int unused)
{
    (void)unused;
    signal(SIGCHLD, sigchld);
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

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

//
// Window stuff
//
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

//
// events
//
void keypress(XEvent *e)
{
    unsigned int clean = e->xkey.state & ~(LockMask | Mod2Mask);

    for (size_t i = 0; i < ARRAY_LEN(keys); ++i) {
        if (keys[i].mod == clean &&
            keys[i].keysym == XLookupKeysym(&e->xkey, 0)) {
            keys[i].func(keys[i].arg);
            break;
        }
    }
}

void maprequest(XEvent *e)
{
    Window new_win = e->xmaprequest.window;
    XWindowAttributes wa;
    if (XGetWindowAttributes(dpy, new_win, &wa) && wa.override_redirect) {
        XMapWindow(dpy, new_win);
        return;
    }
    add_client(new_win);
    XMapWindow(dpy, new_win);
    tile();
    printf("New window = %zd\n", client_count);
    fflush(stdout);
}

void destroynotify(XEvent *e)
{
    remove_client(e->xdestroywindow.window);
    tile();
}

void configurenotify(XEvent *e)
{
    (void)(e);
    fprintf(stderr, "configurenotify::Not implemented yet\n");
}

void configurerequest(XEvent *e)
{
    (void)(e);
    fprintf(stderr, "configurerequest::Not implemented yet\n");
}

static void (*events[LASTEvent])(XEvent *e) = {
    [KeyPress]          = keypress,
    [MapRequest]        = maprequest,
    [DestroyNotify]     = destroynotify,
    [ConfigureNotify]   = configurenotify,
    [ConfigureRequest]  = configurerequest
};

int main(void)
{
    XEvent ev;

    if(!(dpy = XOpenDisplay(NULL))) {
        fprintf(stderr, "Cannot open display\n");
        exit(EXIT_FAILURE);
    }

    XSetErrorHandler(xerror);
    sigchld(0);

    screen        = DefaultScreen(dpy);
    root          = RootWindow(dpy, screen);
    screen_width  = XDisplayWidth(dpy, screen);
    screen_height = XDisplayHeight(dpy, screen);

    XSelectInput(dpy,  root, SubstructureRedirectMask | SubstructureNotifyMask);
    grab_keys();
    XSync(dpy, False);

    // taken from sowm
    while (!quit && !XNextEvent(dpy, &ev))
        if (events[ev.type]) events[ev.type](&ev);

    XCloseDisplay(dpy);
    exit(EXIT_SUCCESS);
}
