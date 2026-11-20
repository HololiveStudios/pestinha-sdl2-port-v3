#include "display.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

DisplayContext* display_init(const char* title, int width, int height) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        fprintf(stderr, "[DISPLAY] Erro ao inicializar SDL: %s\n", SDL_GetError());
        return NULL;
    }

    DisplayContext* ctx = (DisplayContext*)calloc(1, sizeof(DisplayContext));
    if (!ctx) return NULL;

    SDL_DisplayMode dm;
    if (SDL_GetCurrentDisplayMode(0, &dm) == 0) {
        ctx->screen_width = dm.w;
        ctx->screen_height = dm.h;
    } else {
        ctx->screen_width = 1920;
        ctx->screen_height = 1080;
    }

    ctx->w = width;
    ctx->h = height;

    ctx->window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP
    );

    if (!ctx->window) {
        fprintf(stderr, "[DISPLAY] Erro ao criar janela: %s\n", SDL_GetError());
        free(ctx);
        SDL_Quit();
        return NULL;
    }

    canvas_init(&ctx->canvas, 320, 200);

    return ctx;
}

PestinhaDisplay* display_open(int jorge) {
    (void)jorge;
    return display_init("Pestinha C", 320, 200);
}

PestinhaDisplay* display_open_desktop(int jorge, int level) {
    (void)jorge;
    int w = 120, h = 90;
    if (level == 0) { w = 90; h = 68; }
    else if (level == 2) { w = 160; h = 120; }
    DisplayContext *d = display_init("Pestinha C", w, h);
    if (d) d->is_desktop = 1;
    return d;
}

void display_poll_events(DisplayContext* ctx, bool* running) {
    (void)ctx;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            *running = false;
        } else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                *running = false;
            }
        }
    }
}

int display_poll(DisplayContext* ctx) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) return -1;
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_c: return 'c';
                case SDLK_p: return 'p';
                case SDLK_w: return 'w';
                case SDLK_x: return 'x';
                case SDLK_l: return 'l';
                case SDLK_v: return 'v';
                case SDLK_f: return 'f';
                case SDLK_m: return 'm';
                case SDLK_a: return 'a';
                case SDLK_t: return 't';
                case SDLK_q: return 'q';
                case SDLK_ESCAPE: return -1;
                default: break;
            }
        }
    }
    return 0;
}

void display_get_mouse_pos(int* x, int* y) {
    SDL_GetGlobalMouseState(x, y);
}

void display_set_position(DisplayContext* ctx, int x, int y) {
    if (ctx && ctx->window) {
        SDL_SetWindowPosition(ctx->window, x, y);
    }
}

void display_move(DisplayContext* d, int x, int y) {
    display_set_position(d, x, y);
}

void display_size(DisplayContext* d, int* w, int* h) {
    if (!d) return;
    if (w) *w = d->w;
    if (h) *h = d->h;
}

void display_screen(DisplayContext* d, int* sw, int* sh) {
    if (!d) return;
    if (sw) *sw = d->screen_width;
    if (sh) *sh = d->screen_height;
}

void display_work_area(DisplayContext* d, Area* wa) {
    if (!d || !wa) return;
    wa->x = 0; wa->y = 0;
    wa->w = d->screen_width;
    wa->h = d->screen_height;
}

int display_platforms(DisplayContext* d, int min_top, Platform* out, int max) {
    (void)d; (void)min_top; (void)out; (void)max;
    return 0;
}

void display_destroy(DisplayContext* ctx) {
    if (ctx) {
        canvas_free(&ctx->canvas);
        if (ctx->window) SDL_DestroyWindow(ctx->window);
        free(ctx);
    }
    SDL_Quit();
}

void display_close(PestinhaDisplay* d) {
    display_destroy(d);
}

void display_draw(PestinhaDisplay *d, int face, double energy, double cheer, double anger, double sadness, int corner, int sleeping, double elapsed) {
    (void)energy; (void)cheer; (void)anger; (void)sadness; (void)corner; (void)sleeping; (void)elapsed;
    if (!d) return;
    canvas_fill(&d->canvas, 0x3B4252);
    char text_buf[32];
    snprintf(text_buf, sizeof(text_buf), "Face: %d", face);
    canvas_text(&d->canvas, 20, 20, text_buf, 0x3EE877, 1);
}
