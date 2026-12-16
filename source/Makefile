# Build VAntAGE and the game menu natively on the Raspberry Pi (or any Linux PC)
#   sudo apt install build-essential libsdl2-dev zlib1g-dev
#   make            (add PI=1 on a Pi Zero / Pi 1 for ARM1176 tuning)
all:
	$(MAKE) -C src $(if $(PI),PI=$(PI))
	$(CC) -O2 -Wall -funwind-tables -Isrc frontend/vantage-menu.c -o frontend/vantage-menu $$(sdl2-config --cflags --libs) -ldl -lm -lz
clean:
	$(MAKE) -C src clean
	rm -f frontend/vantage-menu
.PHONY: all clean
