#ifndef __PIXEL_MAP_TYPES_H__
#define __PIXEL_MAP_TYPES_H__

typedef enum {
	NETBSD_PIXEL_MAP_FORMAT_NONE = 0,

	/* 24 bit pixels */
	NETBSD_PIXEL_MAP_FORMAT_RGB888 = 1,
	NETBSD_PIXEL_MAP_FORMAT_BGR888 = 2,

	/* 16 bit pixels */
	NETBSD_PIXEL_MAP_FORMAT_BGR565 = 3,

	/* 32 bit pixels */
	NETBSD_PIXEL_MAP_FORMAT_RGBA888 = 4,
	NETBSD_PIXEL_MAP_FORMAT_BGRA888 = 5,
} netbsd_pixel_map_format_t;

#endif  /* __PIXEL_MAP_TYPES_H__ */

