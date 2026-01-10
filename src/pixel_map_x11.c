/* $NetBSD: xsetwallpaper.c,v 1.4 2022/02/11 14:43:27 wiz Exp $ */

/*-
 * Copyright (c) 2011 Jared D. McNeill <jmcneill@invisible.ca>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <sys/cdefs.h>
__RCSID("$NetBSD$");

#include <sys/endian.h>

#include <err.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <assert.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "pixel_map_types.h"
#include "pixel_map_funcs.h"
#include "pixel_map_funcs_x11.h"

struct netbsd_pixel_format_x11_entry {
	uint32_t red_mask;
	uint32_t green_mask;
	uint32_t blue_mask;
	int bpp;
	netbsd_pixel_map_format_t format;
};

struct netbsd_pixel_format_x11_entry netbsd_pixel_format_x11_entries[] = {
	{ 0x0000ff, 0x00ff00, 0xff0000, 24, NETBSD_PIXEL_MAP_FORMAT_RGB888 },
	{ 0xff0000, 0x00ff00, 0x0000ff, 24, NETBSD_PIXEL_MAP_FORMAT_BGR888 },

	{ 0x0000ff, 0x00ff00, 0xff0000, 32, NETBSD_PIXEL_MAP_FORMAT_RGBA888 },
	{ 0xff0000, 0x00ff00, 0x0000ff, 32, NETBSD_PIXEL_MAP_FORMAT_BGRA888 },

	{ 0x00f800, 0x0007e0, 0x00001f, 16, NETBSD_PIXEL_MAP_FORMAT_BGR565 },

	{ 0, 0, 0, 0, NETBSD_PIXEL_MAP_FORMAT_NONE },
};

/*
 * XXX TODO: put this in a non-static library function!
 *
 * From Mesa3D.
 */
static int
fetch_bits_per_pixel(Display *d, XVisualInfo *v)
{
	XImage *img;
	int bitsPerPixel;

	/* Create a temporary XImage */
	img = XCreateImage(d, v->visual, v->depth,
	    ZPixmap, 0,		/* format, offset */
	    malloc(8),		/* data */
	    1, 1,		/* width, height */
	    32,			/* bitmap_pad */
	    0			/* bytes_per_line */
	);

	assert(img);
	if (img == NULL)
		return (-1);

	/* grab the bits/pixel value */
	bitsPerPixel = img->bits_per_pixel;

	/* free the XImage */
	free(img->data);
	img->data = NULL;
	XDestroyImage(img);

	return (bitsPerPixel);
}

/**
 * Lookup a given pixel type from the given X11 visual.
 * The pixel value is in local/host endian.
 *
 * Returns NETBSD_PIXEL_MAP_FORMAT_NONE if it couldn't be determined.
 */
netbsd_pixel_map_format_t
netbsd_pixel_map_format_lookup_x11_visual(Display *d, Visual *v)
{
	XVisualInfo *vi, vt;
	int cnt = 0;
	netbsd_pixel_map_format_t rv = NETBSD_PIXEL_MAP_FORMAT_NONE;
	int bpp, r;

	/*
	 * Do the legwork to get the visual info struct to extract
	 * the pixel format from.
	 */
	memset(&vt, 0, sizeof(vt));
	vt.visualid = XVisualIDFromVisual(v);

	vi = XGetVisualInfo(d, VisualIDMask, &vt, &cnt);
	if (vi == NULL) {
		/* Can't get visual, return no pixel format */
		return (NETBSD_PIXEL_MAP_FORMAT_NONE);
	}

	/*
	 * Get the actual storage bpp size, not the plane count.
	 */
	bpp = vi->depth;
	r = fetch_bits_per_pixel(d, vi);
	if (r > 0)
		bpp = r;

	/* Do further processing based on class */
	switch (vi->class) {
	/* These are indexed colour/greyscale values */
	/* TODO: implement; look at colormap_size */
	case PseudoColor:
	case GrayScale:
	/* Similar to PseudoColor/GreyScale, but CI entries are fixed */
	case StaticColor:
	case StaticGray:
	/* DirectColor has each R, G, B index a colourmap */
	case DirectColor:
		rv = NETBSD_PIXEL_MAP_FORMAT_NONE;
		break;

	/* TrueColor has fixed R, G, B ramps, not via colourmaps */
	case TrueColor:
		/* Default value if not found */
		rv = NETBSD_PIXEL_MAP_FORMAT_NONE;
		for (r = 0;
		    netbsd_pixel_format_x11_entries[r].format !=
		      NETBSD_PIXEL_MAP_FORMAT_NONE;
		    r++) {
			const struct netbsd_pixel_format_x11_entry *ri;
			ri = &netbsd_pixel_format_x11_entries[r];

			if (vi->red_mask == ri->red_mask &&
			    vi->green_mask == ri->green_mask &&
			    vi->blue_mask == ri->blue_mask &&
			    bpp == ri->bpp) {
				rv = ri->format;
				break;
			}
		}
		break;
	}

finish:
	XFree(vi);
	return (rv);
}
