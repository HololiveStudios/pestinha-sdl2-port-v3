#ifndef PESTINHA_BODY_H
#define PESTINHA_BODY_H

typedef struct { unsigned long id; int x, y, w, h; } Platform;
typedef struct { int x, y, w, h; } Area;

typedef struct {
    double x, y, vx, vy;
    int w, h;
    double bounce;
    double friction;
    double walk_target;
    int dragging, grounded;
    unsigned long ground_id;
    double ground_x, ground_y;
    double drag_dx, drag_dy;
    double hist_t[8], hist_x[8], hist_y[8];
    int hist_n;
} Body;

typedef struct {
    double timer, dir, hop_timer, startle_timer;
    double sprint_until, rest_until, now;
    unsigned rng;
} AiState;

typedef struct {
    double wander, cheer, startle, flee, canto;
    int asleep, sitting, corner, nook, strike;
    int pointer_valid;
    double pointer_x, pointer_y;
} MoveInputs;

void body_init(Body *b, int w, int h, double bounce, double friction);
void body_place(Body *b, double x, double y);
double body_step(Body *b, double dt, const Area *work, const Platform *plats, int nplats);
void body_grab(Body *b, double px, double py, double now);
void body_drag(Body *b, double px, double py, double now);
void body_release(Body *b, double now, double *speed);
void body_hop(Body *b, double vy);

void ai_init(AiState *ai, unsigned seed);
double ai_random(AiState *ai);
void ai_sprint(AiState *ai, double until, double dir);
void ai_rest(AiState *ai, double until);
void ai_step(AiState *ai, Body *b, const MoveInputs *in, const Area *work, double now, double dt);

#endif
