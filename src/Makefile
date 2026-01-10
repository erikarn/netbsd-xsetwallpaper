
default: xsetwallpaper

CFLAGS=-I/usr/local/include -O2 -g -ggdb
LDFLAGS=-L/usr/local/lib

xsetwallpaper: xsetwallpaper.o stb_image.o pixel_map.o pixel_map_x11.o
	$(CC) -o xsetwallpaper xsetwallpaper.o stb_image.o pixel_map.o pixel_map_x11.o $(CFLAGS) $(LDFLAGS) -lX11 -lm

clean:
	rm -f xsetwallpaper *.o
