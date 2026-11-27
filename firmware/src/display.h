#ifndef HANDHELD_DISPLAY_H
#define HANDHELD_DISPLAY_H

#include <stdint.h>

enum { DISPLAY_WIDTH = 240, DISPLAY_HEIGHT = 320, DISPLAY_HUE_COUNT = 6 * 64 };
void display_init(void);
void display_fill(unsigned x, unsigned y, unsigned width, unsigned height, uint16_t color);
// Writes an in-bounds rectangle of RGB565 pixels in row-major order.
void display_blit(unsigned x, unsigned y, unsigned width, unsigned height, const uint16_t *pixels);

// Hue runs from 0 to DISPLAY_HUE_COUNT - 1.
static inline uint16_t display_hue_rgb565(unsigned hue)
{
    const unsigned rising = hue & 63u;
    const unsigned falling = 63u - rising;
    unsigned red, green, blue;
    switch (hue >> 6) {
    case 0: red = 63;      green = rising;  blue = 0;       break;
    case 1: red = falling; green = 63;      blue = 0;       break;
    case 2: red = 0;       green = 63;      blue = rising;  break;
    case 3: red = 0;       green = falling; blue = 63;      break;
    case 4: red = rising;  green = 0;       blue = 63;      break;
    default: red = 63;     green = 0;       blue = falling; break;
    }
    return (uint16_t)(((red >> 1) << 11) | (green << 5) | (blue >> 1));
}

#endif
