#include "ui.h"
#include <stdio.h>
#include <stdlib.h>

struct Ui {
    UiState state;
    bool busy;
    int menu_x, menu_y;
};

Ui *ui_open(void) {
    Ui *ui = (Ui *)calloc(1, sizeof(Ui));
    return ui;
}

void ui_close(Ui *ui) {
    if (ui) free(ui);
}

int ui_hotkey(Ui *ui) {
    (void)ui;
    return 1;
}

void ui_set_state(Ui *ui, const UiState *state) {
    if (ui && state) ui->state = *state;
}

void ui_menu_open(Ui *ui, int x, int y) {
    if (!ui) return;
    ui->menu_x = x;
    ui->menu_y = y;
    ui->busy = true;
}

void ui_privacy_open(Ui *ui, int first_run) {
    (void)first_run;
    if (ui) ui->busy = true;
}

int ui_busy(Ui *ui) {
    return (ui && ui->busy) ? 1 : 0;
}

int ui_poll(Ui *ui, UiAction *action) {
    if (!ui || !action) return 0;
    *action = UI_NONE;
    return 0;
}

void ui_raise(Ui *ui) {
    (void)ui;
}

void ui_draw_box(RenderContext* render, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    render_draw_rect(render, x, y, w, h, r, g, b, 220);
    render_draw_rect(render, x, y, w, 2, 30, 30, 30, 255);
    render_draw_rect(render, x, y + h - 2, w, 2, 30, 30, 30, 255);
    render_draw_rect(render, x, y, 2, h, 30, 30, 30, 255);
    render_draw_rect(render, x + w - 2, y, 2, h, 30, 30, 30, 255);
}

void ui_draw_punishment_corner(RenderContext* render, int x, int y) {
    ui_draw_box(render, x, y, 120, 40, 240, 200, 50);
}
