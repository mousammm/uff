CFLAGS += -Wall -Wextra

LDLIBS += -lX11

main: main.c
	gcc $(CFLAGS) -o main main.c $(LDLIBS)

run: main
	Xephyr :1 -screen 960x540 &
	DISPLAY=:1 ./main &
	sleep .5
	DISPLAY=:1 xterm &
