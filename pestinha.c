#include "display.h"
#include "render.h"
#include "ui.h"
#include "fx.h"
#include "neuro.h"
#include "body.h"
#include "behavior.h"
#include "homeostasis.h"
#include "sensors.h"
#include "events.h"
#include "world.h"
#include "conditioning.h"
#include "memory.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    PestinhaDisplay* display = display_open_desktop(0, 1);
    if (!display) {
        display = display_init("Pestinha C (SDL2)", 320, 200);
        if (!display) return 1;
    }

    RenderContext* render = render_init_sdl2(display->window);
    if (!render) {
        display_destroy(display);
        return 1;
    }

    Brain* brain = brain_create(7, "jorge");
    Drives drives = {0.8, 0.5, 0.5};
    Emotion emotion = {0.0, 0.0, 0.0, 0.0, 0};
    FaceState face = {0, -1, 0.0};
    Behavior behavior = {0};
    Body body;
    AiState ai;
    ConditioningState conditioning;
    EpisodeMemory memory;
    Sensors* sensors = sensors_open();
    Fx* fx = fx_open();
    Ui* ui = ui_open();

    body_init(&body, display->w > 0 ? display->w : 120, display->h > 0 ? display->h : 90, 0.35, 8.0);
    body_place(&body, (display->screen_width - body.w) / 2.0, (display->screen_height - body.h) / 2.0);
    ai_init(&ai, 7);
    conditioning_init(&conditioning);
    memory_init(&memory);

    bool running = true;
    double now_t = 0.0;
    const double dt = 1.0 / 60.0;
    double inputs[PESTINHA_CHANNELS] = {0};

    while (running) {
        now_t += dt;

        display_poll_events(display, &running);
        int key_ev = display_poll(display);
        if (key_ev == -1) {
            running = false;
        } else if (key_ev > 0) {
            Event ev = event_from_key((char)key_ev, now_t);
            if (ev.type == EVENT_CARESS) {
                homeostasis_event(&drives, "caress");
                fx_spawn_spark((float)(body.x + body.w / 2), (float)body.y, 255, 180, 200);
            } else if (ev.type == EVENT_POKE) {
                homeostasis_event(&drives, "poke");
                fx_spawn_spark((float)(body.x + body.w / 2), (float)body.y, 255, 100, 100);
            } else if (ev.type == EVENT_QUIT) {
                running = false;
            }
        }

        SensorReading sensor_data = {0};
        if (sensors) {
            sensors_poll(sensors, now_t, &sensor_data);
        }

        brain_stimulate(brain, inputs);
        brain_step(brain, dt * 1000.0);

        homeostasis_update(&drives, &behavior, dt, (fabs(body.vx) > 5.0) ? 1 : 0, emotion.arousal, 0, 1, 1, inputs);
        behavior_update(&behavior, &drives, &conditioning, brain, inputs, now_t, dt);
        behavior_update_emotion(&emotion, &behavior, &face, brain, now_t, dt);

        MoveInputs move_in = {0};
        move_in.wander = brain_motor(brain, 2);
        move_in.cheer = brain_motor(brain, 3);
        move_in.startle = brain_motor(brain, 0);
        move_in.flee = brain_motor(brain, 9);
        move_in.canto = brain_motor(brain, 11);
        move_in.asleep = behavior.asleep;
        move_in.sitting = behavior.sitting;
        move_in.corner = behavior.corner;
        move_in.nook = behavior.nook;
        move_in.pointer_valid = 1;
        move_in.pointer_x = sensor_data.pointer_x;
        move_in.pointer_y = sensor_data.pointer_y;

        Area work_area = {0, 0, display->screen_width, display->screen_height};
        ai_step(&ai, &body, &move_in, &work_area, now_t, dt);
        body_step(&body, dt, &work_area, NULL, 0);

        if (display->is_desktop) {
            display_set_position(display, (int)body.x, (int)body.y);
        }

        fx_update(fx, dt, &work_area, NULL, 0);

        render_begin_frame(render);

        display_draw(display, face.current_face, drives.energy, move_in.cheer, 0.0, 0.0, behavior.corner, behavior.asleep, now_t);
        render_draw_canvas(render, &display->canvas);

        fx_draw(fx, render);

        render_end_frame(render);

        SDL_Delay(16);
    }

    ui_close(ui);
    fx_close(fx);
    sensors_close(sensors);
    brain_destroy(brain);
    render_destroy_sdl2(render);
    display_destroy(display);

    return 0;
}
