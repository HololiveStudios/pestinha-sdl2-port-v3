#ifndef PESTINHA_GFX_H
#define PESTINHA_GFX_H

#include <stdint.h>

typedef struct Canvas {
    int w, h;
    uint32_t *px;
    int dirty;
    int dirty_x0, dirty_y0;
    int dirty_x1, dirty_y1;
} Canvas;

void canvas_init(Canvas *c, int w, int h);
void canvas_free(Canvas *c);
void canvas_clear_dirty(Canvas *c);
int canvas_get_dirty(const Canvas *c, int *x, int *y, int *w, int *h);

void canvas_fill(Canvas *c, uint32_t color);
void canvas_rect(Canvas *c, int x, int y, int w, int h, uint32_t color);
void canvas_disc(Canvas *c, int cx, int cy, int r, uint32_t color);
void canvas_border(Canvas *c, int x, int y, int w, int h, int thickness, uint32_t color);

int gfx_text_width(const char *text, int scale);
int gfx_wrap(const char *text, int maxw, int scale, char out[][64], int max_lines);
void canvas_text(Canvas *c, int x, int y, const char *text, uint32_t color, int scale);

#endif
