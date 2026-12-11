# VAntAGE for Linux / Raspberry Pi (SDL2)
#
#   make                 native build (on the Pi itself, or a Linux PC)
#   make PI=1            add Raspberry Pi Zero / Pi 1 (ARM1176) tuning
#   make clean
#
# Dependencies (Raspberry Pi OS): sudo apt install build-essential libsdl2-dev zlib1g-dev

TARG     = vantage
VERSION  = $(shell sed -n 's/^\#define VT_RELEASE "\(.*\)"/\1/p' version.h)
CC      ?= gcc

SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null || echo -I/usr/include/SDL2 -D_REENTRANT)
SDL_LIBS   := $(shell sdl2-config --libs 2>/dev/null || echo -lSDL2)

OPT      = -O2 -fomit-frame-pointer
ifeq ($(PI),1)
OPT     += -march=armv6zk -mtune=arm1176jzf-s -mfpu=vfp -mfloat-abi=hard
endif

# -fsigned-char: DJGPP char was signed (ARM's default is unsigned)
# -fgnu89-inline: fm.c relies on GNU89 extern-inline semantics
CFLAGS  += $(OPT) -fsigned-char -fgnu89-inline -fno-strict-aliasing -fcommon \
           -Wall -Wno-unused -Wno-sign-compare -Wno-pointer-sign -Wno-char-subscripts \
           -Wno-parentheses -Wno-misleading-indentation -Wno-format-overflow \
           -Wno-unused-result -Wno-format-truncation -Wno-array-bounds -Wno-stringop-overflow \
           -DHAS_YM2203=1 -DVERSION=\"$(VERSION)\" $(SDL_CFLAGS) -I.
LDLIBS  += $(SDL_LIBS) -lz -lm

CORE_OBJS  = main.o cz80.o key.o fixed.o blit.o boards.o sound.o \
             unzip.o fileio.o dip.o ui.o mem.o control.o video.o pcx.o vidasm.o
PLAT_OBJS  = compat.o vt_video.o vt_input.o seal_sdl.o hiscore.o
BOARD_OBJS = galvid.o galsnd.o scramvid.o scramsnd.o \
             pacvid.o vanvnsnd.o phnxvid.o phnxsnd.o \
             invvid.o dkvid.o dksnd.o amdvid.o \
             frogvid.o frogsnd.o mcrstvid.o mcrstsnd.o \
             bjvid.o bjsnd.o zaxvid.o zaxsnd.o \
             1942vid.o 1942snd.o pyanvid.o pyansnd.o \
             mrdovid.o mrdosnd.o galagvid.o pengovid.o scobrvid.o \
             doctlvid.o doctlsnd.o ldybvid.o ldybsnd.o \
             jrpacvid.o 1943vid.o 1943snd.o \
             gsmkevid.o gyrodvid.o
SOUND_OBJS = namcosnd.o ay8910.o sn76496.o fm.o ym2203.o
OBJS = $(CORE_OBJS) $(PLAT_OBJS) $(BOARD_OBJS) $(SOUND_OBJS)

all: $(TARG)

$(TARG): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARG)

.PHONY: all clean
