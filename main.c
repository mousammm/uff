#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>

#define ARRAY_LEN(x) (sizeof(x)/sizeof(*x))

//
// varibales
//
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

static Display *dpy;
static int screen;
static int screen_width;
static int screen_height;
static Window root; 

//
// These are the func called by kemaps
// configured in config.h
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

static int quit = 0;
static void quit_wm(const Arg arg) { (void)arg; quit = 1; }

#include "config.h"

//
// setup function in order they are called in main
// currently there are only 3 hopefully it dont increase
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

static void place(Window w, int cell_x, int cell_y, int cell_w, int cell_h, unsigned long border)
{
    int gap = GAP_SIZE;
    XSetWindowBorderWidth(dpy, w, BORDER_SIZE);
    XSetWindowBorder(dpy, w, border);
    XMoveResizeWindow(dpy, w,
        cell_x + gap,
        cell_y + gap,
        cell_w - 2*gap - 2*BORDER_SIZE,
        cell_h - 2*gap - 2*BORDER_SIZE);
}

void tile(void)
{
    if (client_count == 0) return;

    int sw = DisplayWidth(dpy, screen);
    int sh = DisplayHeight(dpy, screen);
    int mw = (int)(sw * MASTER_SIZE);

    if (client_count == 1) {
        place(clients[0].win, 0, 0, sw, sh, COLOR_FOCUS);
        return;
    }

    /* master cell: left, full height */
    place(clients[0].win, 0, 0, mw, sh, COLOR_FOCUS);

    /* stack column: right of master, full height, split evenly */
    int stack_count = client_count - 1;
    int col_x = mw;
    int col_w = sw - mw;

    for (size_t i = 1; i < client_count; ++i) {
        int row = (int)(i - 1);
        int cell_y = row * (sh / stack_count);
        int cell_h = sh / stack_count;
        place(clients[i].win, col_x, cell_y, col_w, cell_h, COLOR_UNFOCUS);
    }
}

//
// events func which are called infinitely in loop
// currently we are only handling 5, only 3 are implemented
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

    XSetInputFocus(dpy, new_win, RevertToPointerRoot, CurrentTime);

    printf("New window = %zd\n", client_count);
    fflush(stdout);
}

void destroynotify(XEvent *e)
{
    remove_client(e->xdestroywindow.window);
    tile();

    if (client_count > 0) {
        XSetInputFocus(dpy, clients[0].win, RevertToPointerRoot, CurrentTime);
    } else {
        XSetInputFocus(dpy, root, RevertToPointerRoot, CurrentTime);
    }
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

    while (!quit && !XNextEvent(dpy, &ev))
        if (events[ev.type]) events[ev.type](&ev);

    XCloseDisplay(dpy);
    exit(EXIT_SUCCESS);
}
