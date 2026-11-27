#include "board.h"
#include "display.h"

enum {
    FRAME_MS = 16,
    SUBPIXELS = 256, MAX_SPEED = 4 * SUBPIXELS, ACCELERATION = 100, DRAG = 20,
    INSET = 7, RADIUS = 13, DIAMETER = 2 * RADIUS + 1,
    PATCH_SIDE = DIAMETER + MAX_SPEED / SUBPIXELS,
    BACKGROUND = 0x0864, GRID = 0x2169, BORDER = 0x326b, REST_HUE = 288,
};

typedef struct {
    int position;
    int velocity;
} Axis;

static uint16_t patch[PATCH_SIDE * PATCH_SIDE];

static void advance(Axis *axis, int direction, int extent)
{
    const int low = (INSET + 1 + RADIUS) * SUBPIXELS;
    const int high = (extent - INSET - 2 - RADIUS) * SUBPIXELS;
    int velocity = axis->velocity;
    if (direction) {
        velocity += direction * ACCELERATION;
        if (velocity > MAX_SPEED) velocity = MAX_SPEED;
        if (velocity < -MAX_SPEED) velocity = -MAX_SPEED;
    } else if (velocity > DRAG) {
        velocity -= DRAG;
    } else if (velocity < -DRAG) {
        velocity += DRAG;
    } else {
        velocity = 0;
    }

    int position = axis->position + velocity;
    if (position < low || position > high) {
        position = position < low ? low : high;
        velocity = -velocity * 3 / 4;
    }
    *axis = (Axis){position, velocity};
}

static uint16_t ball_color(int vx, int vy)
{
    const unsigned limit = MAX_SPEED * MAX_SPEED;
    const unsigned speed_squared = vx * vx + vy * vy;
    const unsigned color_speed = speed_squared < limit ? speed_squared : limit;
    return display_hue_rgb565(REST_HUE - color_speed * REST_HUE / limit);
}

static void draw_ball(int x, int y, int old_x, int old_y, uint16_t color)
{
    const int left = (x < old_x ? x : old_x) - RADIUS;
    const int right = (x > old_x ? x : old_x) + RADIUS;
    const int top = (y < old_y ? y : old_y) - RADIUS;
    const int bottom = (y > old_y ? y : old_y) + RADIUS;
    // Restore the background and draw the new ball in one SPI window.
    uint16_t *pixel = patch;
    for (int py = top; py <= bottom; ++py) {
        const int dy = py - y;
        for (int px = left; px <= right; ++px) {
            const int dx = px - x;
            const int distance = dx * dx + dy * dy;
            if (distance <= RADIUS * RADIUS) *pixel++ = color;
            else *pixel++ = ((px | py) & 15) == 0 ? GRID : BACKGROUND;
        }
    }
    display_blit(left, top, right - left + 1, bottom - top + 1, patch);
}

int main(void)
{
    board_init();
    display_init();
    display_fill(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, BACKGROUND);
    display_fill(INSET, INSET, DISPLAY_WIDTH - 2 * INSET, 1, BORDER);
    display_fill(INSET, DISPLAY_HEIGHT - INSET - 1, DISPLAY_WIDTH - 2 * INSET, 1, BORDER);
    display_fill(INSET, INSET + 1, 1, DISPLAY_HEIGHT - 2 * INSET - 2, BORDER);
    display_fill(DISPLAY_WIDTH - INSET - 1, INSET + 1, 1, DISPLAY_HEIGHT - 2 * INSET - 2, BORDER);
    for (unsigned y = 16; y < DISPLAY_HEIGHT - INSET; y += 16)
        for (unsigned x = 16; x < DISPLAY_WIDTH - INSET; x += 16)
            display_fill(x, y, 1, 1, GRID);

    Axis horizontal = {DISPLAY_WIDTH / 2 * SUBPIXELS, 0};
    Axis vertical = {DISPLAY_HEIGHT / 2 * SUBPIXELS, 0};
    int x = horizontal.position / SUBPIXELS, y = vertical.position / SUBPIXELS;
    uint16_t color = ball_color(0, 0);
    draw_ball(x, y, x, y, color);
    board_clock_start();
    uint32_t deadline = FRAME_MS;
    for (;;) {
        while ((int32_t)(board_millis() - deadline) < 0) __asm volatile("wfi");
        deadline = board_millis() + FRAME_MS;
        const uint32_t buttons = board_buttons();
        advance(&horizontal, !!(buttons & BUTTON_RIGHT) - !!(buttons & BUTTON_LEFT), DISPLAY_WIDTH);
        advance(&vertical, !!(buttons & BUTTON_DOWN) - !!(buttons & BUTTON_UP), DISPLAY_HEIGHT);
        const int next_x = horizontal.position / SUBPIXELS, next_y = vertical.position / SUBPIXELS;
        const uint16_t next_color = ball_color(horizontal.velocity, vertical.velocity);
        if (x == next_x && y == next_y && color == next_color) continue;
        draw_ball(next_x, next_y, x, y, next_color);
        x = next_x;
        y = next_y;
        color = next_color;
    }
}
