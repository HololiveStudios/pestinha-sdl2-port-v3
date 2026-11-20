#include "render.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>

struct RenderContext {
    SDL_Renderer* renderer;
    SDL_Texture* canvas_texture;
    int tex_w;
    int tex_h;
};

RenderContext* render_init_sdl2(SDL_Window* window) {
    RenderContext* ctx = (RenderContext*)calloc(1, sizeof(RenderContext));
    if (!ctx) return NULL;

    ctx->renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!ctx->renderer) {
        ctx->renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }

    if (!ctx->renderer) {
        fprintf(stderr, "[RENDER] Erro ao criar SDL_Renderer: %s\n", SDL_GetError());
        free(ctx);
        return NULL;
    }

    SDL_SetRenderDrawBlendMode(ctx->renderer, SDL_BLENDMODE_BLEND);
    return ctx;
}

void render_begin_frame(RenderContext* ctx) {
    if (!ctx) return;
    SDL_SetRenderDrawColor(ctx->renderer, 0, 0, 0, 0);
    SDL_RenderClear(ctx->renderer);
}

void render_draw_rect(RenderContext* ctx, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (!ctx) return;
    SDL_Rect rect = { x, y, w, h };
    SDL_SetRenderDrawColor(ctx->renderer, r, g, b, a);
    SDL_RenderFillRect(ctx->renderer, &rect);
}

void render_draw_canvas(RenderContext* ctx, const Canvas* canvas) {
    if (!ctx || !canvas || !canvas->px) return;

    if (!ctx->canvas_texture || ctx->tex_w != canvas->w || ctx->tex_h != canvas->h) {
        if (ctx->canvas_texture) SDL_DestroyTexture(ctx->canvas_texture);
        ctx->canvas_texture = SDL_CreateTexture(
            ctx->renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            canvas->w, canvas->h
        );
        ctx->tex_w = canvas->w;
        ctx->tex_h = canvas->h;
    }

    if (ctx->canvas_texture) {
        SDL_UpdateTexture(ctx->canvas_texture, NULL, canvas->px, canvas->w * sizeof(uint32_t));
        SDL_RenderCopy(ctx->renderer, ctx->canvas_texture, NULL, NULL);
    }
}

void render_end_frame(RenderContext* ctx) {
    if (!ctx) return;
    SDL_RenderPresent(ctx->renderer);
}

void render_destroy_sdl2(RenderContext* ctx) {
    if (ctx) {
        if (ctx->canvas_texture) SDL_DestroyTexture(ctx->canvas_texture);
        if (ctx->renderer) SDL_DestroyRenderer(ctx->renderer);
        free(ctx);
    }
}
