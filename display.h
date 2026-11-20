#ifndef DISPLAY_H
#define DISPLAY_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include "body.h"
#include "gfx.h"

typedef struct DisplayContext {
    SDL_Window* window;
    int screen_width;
    int screen_height;
    int w, h;
    int is_desktop;
    Canvas canvas;
} DisplayContext;

typedef DisplayContext PestinhaDisplay;

DisplayContext* display_init(const char* title, int width, int height);
PestinhaDisplay* display_open(int jorge);
PestinhaDisplay* display_open_desktop(int jorge, int level);

void display_poll_events(DisplayContext* ctx, bool* running);
int display_poll(DisplayContext* ctx);
void display_get_mouse_pos(int* x, int* y);
void display_set_position(DisplayContext* ctx, int x, int y);
void display_destroy(DisplayContext* ctx);
void display_close(PestinhaDisplay* d);

void display_size(DisplayContext* d, int* w, int* h);
void display_screen(DisplayContext* d, int* sw, int* sh);
void display_work_area(DisplayContext* d, Area* wa);
void display_move(DisplayContext* d, int x, int y);
int display_platforms(DisplayContext* d, int min_top, Platform* out, int max);

void display_draw(PestinhaDisplay *d, int face, double energy, double cheer, double anger, double sadness, int corner, int sleeping, double elapsed);

#endif // DISPLAY_H
