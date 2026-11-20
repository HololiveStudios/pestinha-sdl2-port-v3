#include "fx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_POSTERS   16
#define MAX_PAPERS    32
#define MAX_PARTICLES 128

typedef struct {
    int id;
    int x, y;
    char title[64];
    char sub[64];
    int style;
    double ttl;
    bool active;
} FxPosterItem;

typedef struct {
    double x, y;
    double vx, vy;
    bool active;
} FxPaperItem;

typedef struct {
    double x, y;
    double vx, vy;
    uint8_t r, g, b, alpha;
    double ttl;
    bool active;
} FxParticleItem;

typedef struct {
    bool on;
    int pet_x, pet_y, pet_w, pet_h;
} FxNotebookState;

typedef struct {
    bool enabled;
    bool held;
    double x, y;
    double vx, vy;
    double radius;
} FxBallState;

struct Fx {
    bool visible;
    int next_poster_id;
    FxPosterItem posters[MAX_POSTERS];
    FxPaperItem papers[MAX_PAPERS];
    FxParticleItem particles[MAX_PARTICLES];
    FxNotebookState notebook;
    FxBallState ball;
    FxEvent pending_event;
    bool has_event;
};

static Fx *g_fx = NULL;

Fx *fx_open(void) {
    Fx *fx = (Fx *)calloc(1, sizeof(Fx));
    if (fx) {
        fx->visible = true;
        fx->ball.radius = 8.0;
        g_fx = fx;
    }
    return fx;
}

void fx_close(Fx *fx) {
    if (fx) {
        if (g_fx == fx) g_fx = NULL;
        free(fx);
    }
}

void fx_set_visible(Fx *fx, int visible) {
    if (fx) fx->visible = (visible != 0);
}

void fx_raise(Fx *fx) { (void)fx; }

int fx_poster(Fx *fx, int x, int y, const char *title, const char *sub, int style, double ttl) {
    if (!fx) return -1;
    for (int i = 0; i < MAX_POSTERS; i++) {
        if (!fx->posters[i].active) {
            fx->posters[i].id = ++fx->next_poster_id;
            fx->posters[i].x = x;
            fx->posters[i].y = y;
            if (title) strncpy(fx->posters[i].title, title, 63);
            else fx->posters[i].title[0] = '\0';
            if (sub) strncpy(fx->posters[i].sub, sub, 63);
            else fx->posters[i].sub[0] = '\0';
            fx->posters[i].style = style;
            fx->posters[i].ttl = ttl;
            fx->posters[i].active = true;
            return fx->posters[i].id;
        }
    }
    return -1;
}

void fx_remove(Fx *fx, int id) {
    if (!fx) return;
    for (int i = 0; i < MAX_POSTERS; i++) {
        if (fx->posters[i].active && fx->posters[i].id == id) {
            fx->posters[i].active = false;
            break;
        }
    }
}

void fx_clear(Fx *fx) {
    if (!fx) return;
    for (int i = 0; i < MAX_POSTERS; i++) {
        if (fx->posters[i].style != FX_STYLE_SIGN) {
            fx->posters[i].active = false;
        }
    }
    for (int i = 0; i < MAX_PAPERS; i++) {
        fx->papers[i].active = false;
    }
}

int fx_poster_count(Fx *fx) {
    if (!fx) return 0;
    int count = 0;
    for (int i = 0; i < MAX_POSTERS; i++) if (fx->posters[i].active) count++;
    return count;
}

void fx_paper(Fx *fx, double x, double y, double vx, double vy) {
    if (!fx) return;
    for (int i = 0; i < MAX_PAPERS; i++) {
        if (!fx->papers[i].active) {
            fx->papers[i].x = x;
            fx->papers[i].y = y;
            fx->papers[i].vx = vx;
            fx->papers[i].vy = vy;
            fx->papers[i].active = true;
            break;
        }
    }
}

int fx_paper_count(Fx *fx) {
    if (!fx) return 0;
    int count = 0;
    for (int i = 0; i < MAX_PAPERS; i++) if (fx->papers[i].active) count++;
    return count;
}

void fx_fireworks(Fx *fx, double x, double y, int style) {
    (void)style;
    if (!fx) return;
    for (int i = 0; i < 24; i++) {
        for (int p = 0; p < MAX_PARTICLES; p++) {
            if (!fx->particles[p].active) {
                double angle = ((double)rand() / RAND_MAX) * 6.28318;
                double speed = 40.0 + ((double)rand() / RAND_MAX) * 100.0;
                fx->particles[p].x = x;
                fx->particles[p].y = y;
                fx->particles[p].vx = cos(angle) * speed;
                fx->particles[p].vy = sin(angle) * speed;
                fx->particles[p].r = 200 + rand() % 55;
                fx->particles[p].g = 100 + rand() % 155;
                fx->particles[p].b = 50 + rand() % 150;
                fx->particles[p].alpha = 255;
                fx->particles[p].ttl = 1.5;
                fx->particles[p].active = true;
                break;
            }
        }
    }
}

int fx_particle_count(Fx *fx) {
    if (!fx) return 0;
    int count = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) if (fx->particles[i].active) count++;
    return count;
}

void fx_notebook(Fx *fx, int on, int pet_x, int pet_y, int pet_w, int pet_h) {
    if (!fx) return;
    fx->notebook.on = (on != 0);
    fx->notebook.pet_x = pet_x;
    fx->notebook.pet_y = pet_y;
    fx->notebook.pet_w = pet_w;
    fx->notebook.pet_h = pet_h;
}

void fx_ball_enable(Fx *fx, int on, double x, double y) {
    if (!fx) return;
    fx->ball.enabled = (on != 0);
    fx->ball.x = x;
    fx->ball.y = y;
    fx->ball.vx = 0;
    fx->ball.vy = 0;
    fx->ball.held = false;
}

int fx_ball_enabled(Fx *fx) { return (fx && fx->ball.enabled) ? 1 : 0; }
int fx_ball_held(Fx *fx) { return (fx && fx->ball.held) ? 1 : 0; }

void fx_ball_center(Fx *fx, double *cx, double *cy) {
    if (!fx) return;
    if (cx) *cx = fx->ball.x;
    if (cy) *cy = fx->ball.y;
}

void fx_ball_kick(Fx *fx, double vx, double vy) {
    if (!fx) return;
    fx->ball.vx = vx;
    fx->ball.vy = vy;
}

int fx_poll(Fx *fx, FxEvent *event) {
    if (!fx || !fx->has_event || !event) return 0;
    *event = fx->pending_event;
    fx->has_event = false;
    return 1;
}

void fx_update(Fx *fx, double dt, const Area *work, const Platform *plats, int nplats) {
    (void)plats; (void)nplats;
    if (!fx) return;

    for (int i = 0; i < MAX_POSTERS; i++) {
        if (fx->posters[i].active && fx->posters[i].ttl > 0) {
            fx->posters[i].ttl -= dt;
            if (fx->posters[i].ttl <= 0) {
                fx->posters[i].active = false;
            }
        }
    }

    for (int i = 0; i < MAX_PAPERS; i++) {
        if (fx->papers[i].active) {
            fx->papers[i].vy += 300.0 * dt;
            fx->papers[i].x += fx->papers[i].vx * dt;
            fx->papers[i].y += fx->papers[i].vy * dt;

            if (work && fx->papers[i].y >= work->y + work->h - 10) {
                fx->papers[i].y = work->y + work->h - 10;
                fx->papers[i].vx *= 0.6;
                fx->papers[i].vy = -fx->papers[i].vy * 0.3;
            }
        }
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (fx->particles[i].active) {
            fx->particles[i].ttl -= dt;
            if (fx->particles[i].ttl <= 0) {
                fx->particles[i].active = false;
                continue;
            }

            fx->particles[i].x += fx->particles[i].vx * dt;
            fx->particles[i].y += fx->particles[i].vy * dt;
            fx->particles[i].vy += 100.0 * dt;

            double fade = fx->particles[i].ttl / 1.5;
            fx->particles[i].alpha = (uint8_t)(255.0 * (fade > 1.0 ? 1.0 : (fade < 0 ? 0 : fade)));
        }
    }

    if (fx->ball.enabled && !fx->ball.held) {
        fx->ball.vy += 400.0 * dt;
        fx->ball.x += fx->ball.vx * dt;
        fx->ball.y += fx->ball.vy * dt;

        if (work && fx->ball.y >= work->y + work->h - fx->ball.radius) {
            fx->ball.y = work->y + work->h - fx->ball.radius;
            fx->ball.vy = -fx->ball.vy * 0.5;
            fx->ball.vx *= 0.8;
        }
    }
}

void fx_draw(Fx *fx, RenderContext *render) {
    if (!fx || !fx->visible || !render) return;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (fx->particles[i].active) {
            render_draw_rect(
                render,
                (int)fx->particles[i].x, (int)fx->particles[i].y, 3, 3,
                fx->particles[i].r, fx->particles[i].g, fx->particles[i].b, fx->particles[i].alpha
            );
        }
    }

    for (int i = 0; i < MAX_PAPERS; i++) {
        if (fx->papers[i].active) {
            render_draw_rect(render, (int)fx->papers[i].x, (int)fx->papers[i].y, 6, 6, 220, 220, 220, 255);
        }
    }

    if (fx->ball.enabled) {
        render_draw_rect(render, (int)(fx->ball.x - fx->ball.radius), (int)(fx->ball.y - fx->ball.radius), 16, 16, 230, 80, 80, 255);
    }
}

void fx_init(void) {
    if (!g_fx) g_fx = fx_open();
}

void fx_spawn_spark(float x, float y, uint8_t r, uint8_t g, uint8_t b) {
    if (!g_fx) fx_init();
    if (!g_fx) return;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_fx->particles[i].active) {
            g_fx->particles[i].x = x;
            g_fx->particles[i].y = y;
            g_fx->particles[i].vx = (((double)rand() / RAND_MAX) - 0.5) * 80.0;
            g_fx->particles[i].vy = (((double)rand() / RAND_MAX) - 0.8) * 100.0;
            g_fx->particles[i].r = r;
            g_fx->particles[i].g = g;
            g_fx->particles[i].b = b;
            g_fx->particles[i].alpha = 255;
            g_fx->particles[i].ttl = 1.0;
            g_fx->particles[i].active = true;
            break;
        }
    }
}

void fx_update_and_draw(RenderContext* render) {
    if (!g_fx) fx_init();
    if (g_fx) {
        fx_update(g_fx, 1.0 / 60.0, NULL, NULL, 0);
        fx_draw(g_fx, render);
    }
}
