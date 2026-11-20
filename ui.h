#ifndef PESTINHA_UI_H
#define PESTINHA_UI_H

#include "render.h"

typedef enum {
    UI_NONE = 0,
    UI_CARESS,
    UI_POKE,
    UI_WORK,
    UI_DISMISS,
    UI_CORNER,
    UI_VISIT,
    UI_RELEASE,
    UI_MISCHIEF,
    UI_THROW,
    UI_BALL,
    UI_PLATFORMS,
    UI_SENSORS,
    UI_SIZE,
    UI_CLEAR_FX,
    UI_SENSORS_ON,
    UI_SENSORS_OFF,
    UI_FORGET,
    UI_HIDE,
    UI_QUIT
} UiAction;

typedef struct {
    int sensors, ball, platforms, size;
} UiState;

typedef struct Ui Ui;

Ui *ui_open(void);
void ui_close(Ui *ui);
int ui_hotkey(Ui *ui);
void ui_set_state(Ui *ui, const UiState *state);
void ui_menu_open(Ui *ui, int x, int y);
void ui_privacy_open(Ui *ui, int first_run);
int ui_busy(Ui *ui);
int ui_poll(Ui *ui, UiAction *action);
void ui_raise(Ui *ui);

void ui_draw_box(RenderContext* render, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);
void ui_draw_punishment_corner(RenderContext* render, int x, int y);

#endif
