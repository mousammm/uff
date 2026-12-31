CFLAGS += -Wall -Wextra -std=c99

LDLIBS += -lX11

all: run

main: main.c
	gcc $(CFLAGS) -o main main.c $(LDLIBS)

run-full: main
	Xephyr :1 -screen 1920x1080 -ac &
	sleep .5
	DISPLAY=:1 ./main &
	DISPLAY=:1 st &

run: main
	Xephyr :1 -screen 960x540 -ac &
	sleep .5
	DISPLAY=:1 ./main &
	DISPLAY=:1 st &
