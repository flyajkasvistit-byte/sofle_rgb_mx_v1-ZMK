/*
 * Copyright (c) 2024 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include "bongo_cat.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>

#define CAT_WIDTH 60
#define CAT_HEIGHT 26
#define CAT_WIDGET_HEIGHT 38
#define CAT_IMAGE_X (CAT_WIDTH - 50)
#define CAT_ACTIVE_MS 2000
#define CAT_FRAME_MS 160

LV_IMG_DECLARE(bongo_cat_left1);
LV_IMG_DECLARE(bongo_cat_right1);
LV_IMG_DECLARE(bongo_cat_both1);

static const void *cat_frames[] = {
    &bongo_cat_left1, &bongo_cat_both1, &bongo_cat_right1, &bongo_cat_both1,
};

static lv_obj_t *cat_image;
static atomic_t cat_ready;
static atomic_t last_press_ms;
static size_t frame;

static void draw_cat(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(cat_work, draw_cat);

/* All image updates, including the final resting pose, run on the display queue. */
static void draw_cat(struct k_work *work) {
    uint32_t elapsed = k_uptime_get_32() - (uint32_t)atomic_get(&last_press_ms);
    if (elapsed >= CAT_ACTIVE_MS) {
        lv_img_set_src(cat_image, &bongo_cat_both1);
        frame = 0;
        return;
    }

    lv_img_set_src(cat_image, cat_frames[frame]);
    frame = (frame + 1) % ARRAY_SIZE(cat_frames);
    k_work_schedule_for_queue(zmk_display_work_q(), &cat_work,
                              K_MSEC(MIN(CAT_FRAME_MS, CAT_ACTIVE_MS - elapsed)));
}

static int cat_key_event(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev->state && atomic_get(&cat_ready)) {
        atomic_set(&last_press_ms, k_uptime_get_32());
        /* An already scheduled frame keeps its deadline during rapid input. */
        k_work_schedule_for_queue(zmk_display_work_q(), &cat_work, K_NO_WAIT);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sofle_cat, cat_key_event);
ZMK_SUBSCRIPTION(sofle_cat, zmk_position_state_changed);

static lv_obj_t *create_keyboard_half(lv_obj_t *parent, bool right_half) {
    static lv_style_t keyboard_style;
    static lv_style_t key_line_style;
    static bool styles_ready;

    static const lv_point_t left_top_points[] = {{17, 2}, {1, 0}};
    static const lv_point_t left_bottom_points[] = {{18, 9}, {2, 7}};
    static const lv_point_t left_left_points[] = {{17, 2}, {18, 9}};
    static const lv_point_t left_right_points[] = {{1, 0}, {2, 7}};
    static const lv_point_t left_row_points[] = {{18, 6}, {2, 4}};
    static const lv_point_t left_col1_points[] = {{12, 1}, {13, 8}};
    static const lv_point_t left_col2_points[] = {{7, 1}, {8, 8}};

    static const lv_point_t right_top_points[] = {{1, 0}, {17, 2}};
    static const lv_point_t right_bottom_points[] = {{2, 7}, {18, 9}};
    static const lv_point_t right_left_points[] = {{1, 0}, {2, 7}};
    static const lv_point_t right_right_points[] = {{17, 2}, {18, 9}};
    static const lv_point_t right_row_points[] = {{2, 4}, {18, 6}};
    static const lv_point_t right_col1_points[] = {{8, 1}, {9, 8}};
    static const lv_point_t right_col2_points[] = {{13, 1}, {14, 8}};

    if (!styles_ready) {
        lv_style_init(&keyboard_style);
        lv_style_set_bg_opa(&keyboard_style, LV_OPA_TRANSP);
        lv_style_set_border_width(&keyboard_style, 0);
        lv_style_set_radius(&keyboard_style, 0);
        lv_style_set_pad_all(&keyboard_style, 0);

        lv_style_init(&key_line_style);
        lv_style_set_line_width(&key_line_style, 1);
        lv_style_set_line_color(&key_line_style, lv_color_black());

        styles_ready = true;
    }

    lv_obj_t *half = lv_obj_create(parent);
    lv_obj_remove_style_all(half);
    lv_obj_add_style(half, &keyboard_style, LV_PART_MAIN);
    lv_obj_set_size(half, 19, 10);

    lv_obj_t *top = lv_line_create(half);
    lv_line_set_points(top, right_half ? right_top_points : left_top_points, 2);
    lv_obj_add_style(top, &key_line_style, LV_PART_MAIN);

    lv_obj_t *bottom = lv_line_create(half);
    lv_line_set_points(bottom, right_half ? right_bottom_points : left_bottom_points, 2);
    lv_obj_add_style(bottom, &key_line_style, LV_PART_MAIN);

    lv_obj_t *left = lv_line_create(half);
    lv_line_set_points(left, right_half ? right_left_points : left_left_points, 2);
    lv_obj_add_style(left, &key_line_style, LV_PART_MAIN);

    lv_obj_t *right = lv_line_create(half);
    lv_line_set_points(right, right_half ? right_right_points : left_right_points, 2);
    lv_obj_add_style(right, &key_line_style, LV_PART_MAIN);

    lv_obj_t *row = lv_line_create(half);
    lv_line_set_points(row, right_half ? right_row_points : left_row_points, 2);
    lv_obj_add_style(row, &key_line_style, LV_PART_MAIN);

    lv_obj_t *col1 = lv_line_create(half);
    lv_line_set_points(col1, right_half ? right_col1_points : left_col1_points, 2);
    lv_obj_add_style(col1, &key_line_style, LV_PART_MAIN);

    lv_obj_t *col2 = lv_line_create(half);
    lv_line_set_points(col2, right_half ? right_col2_points : left_col2_points, 2);
    lv_obj_add_style(col2, &key_line_style, LV_PART_MAIN);

    return half;
}

int zmk_widget_bongo_cat_init(struct zmk_widget_bongo_cat *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_set_size(widget->obj, CAT_WIDTH, CAT_WIDGET_HEIGHT);
    lv_obj_center(widget->obj);

    cat_image = lv_img_create(widget->obj);
    lv_img_set_src(cat_image, &bongo_cat_both1);
    lv_obj_set_pos(cat_image, CAT_IMAGE_X + 3, 5);

    lv_obj_set_pos(create_keyboard_half(widget->obj, false), 17, 21);
    lv_obj_set_pos(create_keyboard_half(widget->obj, true), 36, 25);
    atomic_set(&cat_ready, 1);

    return 0;
}

lv_obj_t *zmk_widget_bongo_cat_obj(struct zmk_widget_bongo_cat *widget) {
    return widget->obj;
}
