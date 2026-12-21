# Build VAntAGE and the game menu natively on the Raspberry Pi (or any Linux PC)
#   sudo apt install build-essential libsdl2-dev zlib1g-dev libssl-dev
#   make            (add PI=1 on a Pi Zero / Pi 1 for ARM1176 tuning)
all:
	$(MAKE) -C src $(if $(PI),PI=$(PI))
	$(CC) -O2 -Wall gpio/vantage-gpio.c -o gpio/vantage-gpio
	$(CC) -O2 -Wall -funwind-tables -Isrc frontend/vantage-menu.c -o frontend/vantage-menu $$(sdl2-config --cflags --libs) -ldl -lm -lz -lssl -lcrypto -lpthread
clean:
	$(MAKE) -C src clean
	rm -f frontend/vantage-menu gpio/vantage-gpio
.PHONY: all clean
