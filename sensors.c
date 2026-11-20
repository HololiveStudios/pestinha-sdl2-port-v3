#include "sensors.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_KNOWN_APPS 32
#define MAX_APP_NAME 64

struct Sensors {
    double last_t;
    double last_activity_t;
    double pointer_x, pointer_y;
    int pointer_initialized;
    double motion;
    double typing;
    double sound;
    double work;
    double web;
    double novelty;
    char known_apps[MAX_KNOWN_APPS][MAX_APP_NAME];
    int num_known_apps;
};

Sensors *sensors_open(void) {
    Sensors *s = (Sensors *)calloc(1, sizeof(Sensors));
    return s;
}

void sensors_close(Sensors *s) {
    if (s) free(s);
}

void sensors_poll(Sensors *s, double now, SensorReading *out) {
    double dt;
    int motion_detected = 0;
    int gx = 0, gy = 0;

    if (!s || !out) return;

    if (s->last_t <= 0.0) {
        s->last_t = now;
        s->last_activity_t = now;
        dt = 0.033;
    } else {
        dt = now - s->last_t;
        if (dt < 0.0001) dt = 0.0001;
        if (dt > 1.0) dt = 1.0;
        s->last_t = now;
    }

    SDL_GetGlobalMouseState(&gx, &gy);
    double px = (double)gx;
    double py = (double)gy;

    if (s->pointer_initialized) {
        double dx = px - s->pointer_x;
        double dy = py - s->pointer_y;
        double dist = sqrt(dx * dx + dy * dy);
        if (dist > 2.0) {
            motion_detected = 1;
            s->last_activity_t = now;
        }
    } else {
        s->pointer_initialized = 1;
    }
    s->pointer_x = px;
    s->pointer_y = py;

    double current_idle = now - s->last_activity_t;
    if (current_idle < 0.0) current_idle = 0.0;

    {
        double inst_motion = motion_detected ? 1.0 : 0.0;
        double alpha_m = 1.0 - exp(-dt * (motion_detected ? 15.0 : 1.5));
        s->motion += (inst_motion - s->motion) * alpha_m;
    }

    out->work = s->work;
    out->web = s->web;
    out->novelty = s->novelty;
    out->idle_seconds = current_idle;
    out->motion = s->motion;
    out->pointer_x = s->pointer_x;
    out->pointer_y = s->pointer_y;
    out->typing = s->typing;
    out->sound = s->sound;
}
