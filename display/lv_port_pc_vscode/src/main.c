/**
 * @file main.c
 *
 * LVGL PC simulator.
 */

#include "lvgl/lvgl.h"
#include "hal.h"

/* 
#if HAS_UI
Header exported by the LVGL Editor into the ui/ folder
#include "ui/ui.h"
#else
#include "lvgl/demos/lv_demos.h"
#endif 
*/

/* The LVGL Editor writes the UI's resolution into lv_conf.h */
#ifndef UI_HOR_RES
#define UI_HOR_RES 240
#endif
#ifndef UI_VER_RES
#define UI_VER_RES 240
#endif

#ifdef _WIN32
#include <windows.h>
static void msleep(uint32_t ms) { Sleep(ms); }
#else
#include <unistd.h>
static void msleep(uint32_t ms) { usleep(ms * 1000); }
#endif

LV_FONT_DECLARE(Speed);
LV_FONT_DECLARE(Gear);

typedef struct {
    lv_obj_t *speed_lbl;
    lv_obj_t *gear_lbl;
    lv_obj_t *suffix_lbl;
    int speed;
    int gear_idx;
} dash_anim_t;

static const char *const gears[] = { "R", "1", "2", "3", "4", "5", "6", "N" };
static const char *gear_ordinal(const char *gear)
{
    if (gear[0] == '1' && gear[1] == '\0') return "st";
    if (gear[0] == '2' && gear[1] == '\0') return "nd";
    if (gear[0] == '3' && gear[1] == '\0') return "rd";
    if (gear[0] >= '4' && gear[0] <= '6' && gear[1] == '\0') return "th";
    return "";
}

static void dash_timer_cb(lv_timer_t *t)
{
    dash_anim_t *ctx = lv_timer_get_user_data(t);
    const char *g = gears[ctx->gear_idx];

    lv_label_set_text_fmt(ctx->speed_lbl, "%d", ctx->speed);
    lv_label_set_text(ctx->gear_lbl, g);
    lv_label_set_text(ctx->suffix_lbl, gear_ordinal(g));

    ctx->speed = (ctx->speed >= 255) ? 0 : ctx->speed + 1;
    if (ctx->speed % 36 == 0) {
        ctx->gear_idx = (ctx->gear_idx + 1) % (int)(sizeof(gears) / sizeof(gears[0]));
    }
}

int main(void)
{
    lv_init();

    /* Create the window and the input devices. Call it before lv_lock(): the
     * Win32 driver's window thread needs the lock while the window opens. */
    hal_init(UI_HOR_RES, UI_VER_RES);

    /* The Win32 driver runs its window on another thread, so build the UI
     * while holding the LVGL lock. Without an OS (SDL) this does nothing. */
    lv_lock();

//#if HAS_UI
    /* Initialize the UI exported from the LVGL Pro Editor.
     * "A:ui" tells LVGL where the file-based assets (images, fonts) are,
     * relative to the working directory (the project root). */
    //ui_init("A:ui");

    /* Load one of your screens, e.g.:
     *     lv_screen_load(home_create());
     */
//#else
    /* No UI exported yet: run the widgets demo.
     * Export your UI from the LVGL Editor into ui/ to see it here. */
    //lv_demo_widgets();
lv_obj_t *scr = lv_screen_active();
lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
lv_obj_set_style_pad_all(scr, 12, 0);

static lv_style_t speed_style;
lv_style_init(&speed_style);
lv_style_set_text_font(&speed_style, &Speed);
lv_style_set_text_color(&speed_style, lv_color_make(64, 255, 0));
lv_style_set_pad_right(&speed_style, 8); /* prevents italic slant clipping */

lv_obj_t *speed_lbl = lv_label_create(scr);
lv_label_set_text(speed_lbl, "255");
lv_obj_add_style(speed_lbl, &speed_style, 0);
lv_obj_align(speed_lbl, LV_ALIGN_TOP_LEFT, 8, 8);

lv_obj_t *unit_lbl = lv_label_create(scr);
lv_label_set_text(unit_lbl, "M P H");
lv_obj_set_style_text_color(unit_lbl, lv_color_make(180, 180, 180), 0);
lv_obj_align_to(unit_lbl, speed_lbl, LV_ALIGN_OUT_BOTTOM_LEFT, 4, 6);

lv_obj_t *gear_lbl = lv_label_create(scr);
lv_label_set_text(gear_lbl, "6");
lv_obj_set_style_text_font(gear_lbl, &Gear, 0);
lv_obj_set_style_text_color(gear_lbl, lv_color_make(64, 255, 0), 0);
lv_obj_align(gear_lbl, LV_ALIGN_BOTTOM_LEFT, 12, -12);  

lv_obj_t *suffix_lbl = lv_label_create(scr);
lv_label_set_text(suffix_lbl, "");
lv_obj_set_style_text_font(suffix_lbl, &Gear, 0);
lv_obj_set_style_text_color(suffix_lbl, lv_color_make(64, 255, 0), 0);
lv_obj_set_style_transform_pivot_x(suffix_lbl, 0, 0);
lv_obj_set_style_transform_pivot_y(suffix_lbl, 0, 0);
lv_obj_set_style_transform_scale(suffix_lbl, 179, 0);
lv_obj_align_to(suffix_lbl, gear_lbl, LV_ALIGN_OUT_RIGHT_TOP, 1, 0);

lv_obj_set_style_transform_scale(unit_lbl, 320, 0);
lv_obj_set_style_transform_scale(suffix_lbl, 96, 0);

static dash_anim_t dash_ctx;
dash_ctx.speed_lbl = speed_lbl;
dash_ctx.gear_lbl  = gear_lbl;
dash_ctx.suffix_lbl = suffix_lbl;
dash_ctx.speed     = 0;
dash_ctx.gear_idx  = 0;
lv_timer_create(dash_timer_cb, 40, &dash_ctx);

//#endif

    lv_unlock();

    while(1) {
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == LV_NO_TIMER_READY) idle_ms = LV_DEF_REFR_PERIOD;
        msleep(idle_ms);
    }

    return 0;
}
