#include <string.h>

#include "screens.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "vars.h"
#include "styles.h"
#include "ui.h"

#include <string.h>

objects_t objects;

//
// Event handlers
//

lv_obj_t *tick_value_change_obj;

//
// Screens
//

void create_screen_main() {
    lv_obj_t *obj = lv_obj_create(0);
    objects.main = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 1024, 600);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x000000), LV_PART_MAIN);
    {
        lv_obj_t *parent_obj = obj;
        {
            // Tabs
            lv_obj_t *obj = lv_tabview_create(parent_obj);
            objects.tabs = obj;
            lv_obj_set_pos(obj, 0, 53);
            lv_obj_set_size(obj, 1024, 466);
            lv_tabview_set_tab_bar_position(obj, LV_DIR_TOP);
            lv_tabview_set_tab_bar_size(obj, 48);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // Overview
                    lv_obj_t *obj = lv_tabview_add_tab(parent_obj, "Overview");
                    objects.overview = obj;
                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                    lv_obj_set_style_pad_top(obj, 12, LV_PART_MAIN);
                    lv_obj_set_style_pad_bottom(obj, 12, LV_PART_MAIN);
                    lv_obj_set_style_pad_left(obj, 12, LV_PART_MAIN);
                    lv_obj_set_style_pad_right(obj, 12, LV_PART_MAIN);
                    lv_obj_set_style_pad_row(obj, 12, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj0 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), 150);
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 12, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 12, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_column(obj, 0, LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(100));
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 6, LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj1 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Voltage");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_END, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 8, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Voltage Value
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.voltage_value = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj2 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 6, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "V");
                                                }
                                            }
                                        }
                                        {
                                            // Voltage Note
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.voltage_note = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj3 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(100));
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 6, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj4 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Frequency");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_END, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 8, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Frequency Value
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.frequency_value = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj5 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 6, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Hz");
                                                }
                                            }
                                        }
                                        {
                                            // Frequency Note
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.frequency_note = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj6 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(100));
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 6, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj7 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Load");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_END, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 8, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Load Value
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.load_value = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj8 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 6, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "%");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj9 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), 8);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x262c40), LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 4, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Load Bar Fill
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.load_bar_fill = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 0, LV_PCT(100));
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x3b82f6), LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 4, LV_PART_MAIN);
                                                }
                                            }
                                        }
                                        {
                                            // Load Note
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.load_note = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj10 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(100));
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 6, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj11 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Fuel");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_END, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 8, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Fuel Value
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.fuel_value = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    // Fuel Unit Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.fuel_unit_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 6, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "gal");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj12 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), 8);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x262c40), LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 4, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Fuel Bar Fill
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.fuel_bar_fill = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 0, LV_PCT(100));
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x3b82f6), LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 4, LV_PART_MAIN);
                                                }
                                            }
                                        }
                                        {
                                            // Fuel Note
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.fuel_note = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "");
                                        }
                                    }
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), 0);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                            lv_obj_set_style_pad_column(obj, 12, LV_PART_MAIN);
                            lv_obj_set_style_flex_grow(obj, 1, LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj13 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 0, LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 12, LV_PART_MAIN);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 16, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 16, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 8, LV_PART_MAIN);
                                    lv_obj_set_style_flex_grow(obj, 1, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj14 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Engine");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW_WRAP, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 28, LV_PART_MAIN);
                                            lv_obj_set_style_pad_row(obj, 0, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj15 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj16 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Speed");
                                                        }
                                                        {
                                                            // Speed Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.speed_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj17 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj18 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Engine state");
                                                        }
                                                        {
                                                            // Engine State Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.engine_state_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj19 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj20 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Coolant");
                                                        }
                                                        {
                                                            // Water Temp Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.water_temp_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj21 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj22 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Est. runtime");
                                                        }
                                                        {
                                                            // Estimated Runtime Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.estimated_runtime_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj23 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj24 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Oil pressure");
                                                        }
                                                        {
                                                            // Oil Pressure Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.oil_pressure_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj25 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj26 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Battery");
                                                        }
                                                        {
                                                            // Battery Voltage Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.battery_voltage_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj27 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj28 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Aux sensor 1");
                                                        }
                                                        {
                                                            // Aux Sensor Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.aux_sensor_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    objects.obj29 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, 294, 43);
                                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
                                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
                                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj30 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Charger");
                                                        }
                                                        {
                                                            // Charge Voltage Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.charge_voltage_label = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "--");
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj31 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 340, LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 12, LV_PART_MAIN);
                                    lv_obj_set_style_pad_bottom(obj, 12, LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 16, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 16, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 8, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj32 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Alarms");
                                        }
                                        {
                                            // Alarm List
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.alarm_list = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), 0);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_row(obj, 6, LV_PART_MAIN);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                            lv_obj_set_style_flex_grow(obj, 1, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_label_set_text_static(obj, "Waiting for data");
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                {
                    // Power
                    lv_obj_t *obj = lv_tabview_add_tab(parent_obj, "Power");
                    objects.power = obj;
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj33 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW_WRAP, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // L1 Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.l1_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(32), LV_PCT(40));
                                    lv_obj_set_style_outline_width(obj, 3, LV_PART_MAIN);
                                    lv_obj_set_style_outline_color(obj, lv_color_hex(0xab0000), LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // L1 Label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l1_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "L1");
                                        }
                                        {
                                            // L1 Volts Label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l1_volts_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xab0000), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // L1 Amp watt Label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l1_amp_watt_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    // L2 Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.l2_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(32), LV_PCT(40));
                                    lv_obj_set_style_outline_width(obj, 3, LV_PART_MAIN);
                                    lv_obj_set_style_outline_color(obj, lv_color_hex(0xff821c), LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // L1 Label_1
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l1_label_1 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "L2");
                                        }
                                        {
                                            // L2 volts label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l2_volts_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xff821c), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // L2 amp watt label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l2_amp_watt_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    // L3 Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.l3_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(32), LV_PCT(40));
                                    lv_obj_set_style_outline_width(obj, 3, LV_PART_MAIN);
                                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x1300ff), LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // L1 Label_2
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l1_label_2 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "L3");
                                        }
                                        {
                                            // L3 volt label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l3_volt_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x1300ff), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // L3 amp watt label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.l3_amp_watt_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj34 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(60));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN_WRAP, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 5, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // L1 L2 Panel
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.l1_l2_panel = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj35 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "L1 - L2");
                                                }
                                                {
                                                    // l1 l2 label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.l1_l2_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            // L1 L3 Panel
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.l1_l3_panel = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj36 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "L1 - L3");
                                                }
                                                {
                                                    // L1 L3 Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.l1_l3_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            // L2 L3 Panel
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.l2_l3_panel = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj37 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "L2 - L3");
                                                }
                                                {
                                                    // L2 L3 Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.l2_l3_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj38 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj39 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Active Power");
                                                }
                                                {
                                                    // Active power Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.active_power_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj40 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj41 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Reactive Power");
                                                }
                                                {
                                                    // Reactive Power Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.reactive_power_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj42 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj43 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Apparent Power");
                                                }
                                                {
                                                    // Apparent Power Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.apparent_power_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj44 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj45 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Power Factor");
                                                }
                                                {
                                                    // Power Factor Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.power_factor_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.obj46 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(50), 35);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            {
                                                static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                            }
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj47 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Frequency");
                                                }
                                                {
                                                    // Frequency Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.frequency_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                {
                    // Chargers
                    lv_obj_t *obj = lv_tabview_add_tab(parent_obj, "Chargers");
                    objects.chargers = obj;
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj48 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 16, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 16, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 10, LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // Chg Status Label
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chg_status_label = obj;
                                    lv_obj_set_pos(obj, 4, 6);
                                    lv_obj_set_size(obj, 640, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN);
                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                    lv_label_set_text_static(obj, "Waiting for data");
                                }
                                {
                                    // Chg Battery Label
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chg_battery_label = obj;
                                    lv_obj_set_pos(obj, -4, 8);
                                    lv_obj_set_size(obj, 300, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_TOP_RIGHT, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
                                    lv_label_set_text_static(obj, "--");
                                }
                                {
                                    // Chg A Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.chg_a_panel = obj;
                                    lv_obj_set_pos(obj, 0, 48);
                                    lv_obj_set_size(obj, LV_PCT(49), 196);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 14, LV_PART_MAIN);
                                    lv_obj_set_style_pad_bottom(obj, 14, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // Chg A Name
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_a_name = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Charger A");
                                        }
                                        {
                                            // Chg A State
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_a_state = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 300, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_RIGHT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // Chg A Power
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_a_power = obj;
                                            lv_obj_set_pos(obj, 0, 44);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // Chg A Current
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_a_current = obj;
                                            lv_obj_set_pos(obj, 0, 104);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    // Chg B Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.chg_b_panel = obj;
                                    lv_obj_set_pos(obj, 0, 48);
                                    lv_obj_set_size(obj, LV_PCT(49), 196);
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_TOP_RIGHT, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x141720), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                                    lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                                    lv_obj_set_style_pad_top(obj, 14, LV_PART_MAIN);
                                    lv_obj_set_style_pad_bottom(obj, 14, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // Chg B Name
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_b_name = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Charger B");
                                        }
                                        {
                                            // Chg B State
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_b_state = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 300, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_RIGHT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // Chg B Power
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_b_power = obj;
                                            lv_obj_set_pos(obj, 0, 44);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                        {
                                            // Chg B Current
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_b_current = obj;
                                            lv_obj_set_pos(obj, 0, 104);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_TOP_LEFT, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj49 = obj;
                                    lv_obj_set_pos(obj, 4, -26);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                    lv_label_set_text_static(obj, "Limit per charger");
                                }
                                {
                                    // Chg Minus Button
                                    lv_obj_t *obj = lv_button_create(parent_obj);
                                    objects.chg_minus_button = obj;
                                    lv_obj_set_pos(obj, 190, -4);
                                    lv_obj_set_size(obj, 84, 68);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj50 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "-");
                                        }
                                    }
                                }
                                {
                                    // Chg Limit Label
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chg_limit_label = obj;
                                    lv_obj_set_pos(obj, 286, -20);
                                    lv_obj_set_size(obj, 120, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                    lv_label_set_text_static(obj, "--");
                                }
                                {
                                    // Chg Plus Button
                                    lv_obj_t *obj = lv_button_create(parent_obj);
                                    objects.chg_plus_button = obj;
                                    lv_obj_set_pos(obj, 418, -4);
                                    lv_obj_set_size(obj, 84, 68);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj51 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "+");
                                        }
                                    }
                                }
                                {
                                    // Chg Total Label
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chg_total_label = obj;
                                    lv_obj_set_pos(obj, 522, -26);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_LEFT, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                    lv_label_set_text_static(obj, "");
                                }
                                {
                                    // Chg Hold Button
                                    lv_obj_t *obj = lv_button_create(parent_obj);
                                    objects.chg_hold_button = obj;
                                    lv_obj_set_pos(obj, -4, -4);
                                    lv_obj_set_size(obj, 240, 68);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_RIGHT, LV_PART_MAIN);
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // Chg Hold Label
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.chg_hold_label = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Hold charging");
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                {
                    // Event Log
                    lv_obj_t *obj = lv_tabview_add_tab(parent_obj, "Event Log");
                    objects.event_log = obj;
                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // Event Log List
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.event_log_list = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 20, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                            lv_obj_set_style_text_line_space(obj, 1, LV_PART_MAIN);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                            lv_obj_set_style_border_color(obj, lv_color_hex(0x252a3a), LV_PART_MAIN);
                        }
                    }
                }
            }
        }
        {
            // Button Container
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.button_container = obj;
            lv_obj_set_pos(obj, 0, 519);
            lv_obj_set_size(obj, LV_PCT(100), 81);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
            lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
            lv_obj_set_style_pad_bottom(obj, 10, LV_PART_MAIN);
            lv_obj_set_style_pad_left(obj, 10, LV_PART_MAIN);
            lv_obj_set_style_pad_right(obj, 10, LV_PART_MAIN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // start_button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.start_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 100, LV_PCT(100));
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x22c55e), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj52 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x22c55e), LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_label_set_text_static(obj, "Start");
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_line_create(parent_obj);
                    objects.obj53 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                }
                {
                    // stop button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.stop_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 100, LV_PCT(100));
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0xef4444), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj54 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xef4444), LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_label_set_text_static(obj, "Stop");
                        }
                    }
                }
                {
                    // auto button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.auto_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 110, LV_PCT(100));
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj55 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_label_set_text_static(obj, "Auto");
                        }
                    }
                }
                {
                    // manual button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.manual_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 110, LV_PCT(100));
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj56 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_label_set_text_static(obj, "Manual");
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_line_create(parent_obj);
                    objects.obj57 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                }
                {
                    // xfer on button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.xfer_on_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 120, LV_PCT(100));
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj58 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_label_set_text_static(obj, "To Gen");
                        }
                    }
                }
                {
                    // xfer off button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.xfer_off_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 120, LV_PCT(100));
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj59 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                            lv_label_set_text_static(obj, "To Mains");
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_line_create(parent_obj);
                    objects.obj60 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                }
                {
                    // reset button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.reset_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 110, LV_PCT(100));
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1e2b), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj61 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
                            lv_label_set_text_static(obj, "Reset");
                        }
                    }
                }
            }
        }
        {
            // Header Status Panel_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.header_status_panel_1 = obj;
            lv_obj_set_pos(obj, 586, 10);
            lv_obj_set_size(obj, 180, 34);
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_border_color(obj, lv_color_hex(0xff9400), LV_PART_MAIN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // Header Serial Connectivity Status
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.header_serial_connectivity_status = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xff9400), LV_PART_MAIN);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                    lv_label_set_text_static(obj, "Connecting...");
                }
            }
        }
        {
            // Header Status Panel
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.header_status_panel = obj;
            lv_obj_set_pos(obj, 772, 10);
            lv_obj_set_size(obj, 131, 34);
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_border_color(obj, lv_color_hex(0xff0f0f), LV_PART_MAIN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // Header Status Text
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.header_status_text = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xff0f0f), LV_PART_MAIN);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                    lv_label_set_text_static(obj, "Offline");
                }
            }
        }
        {
            // Status Label
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.status_label = obj;
            lv_obj_set_pos(obj, 54, 13);
            lv_obj_set_size(obj, 526, 30);
            lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
            lv_label_set_text(obj, "Starting up");
        }
        {
            // Header Time Label
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.header_time_label = obj;
            lv_obj_set_pos(obj, 913, 19);
            lv_obj_set_size(obj, 96, LV_SIZE_CONTENT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
            lv_label_set_text_static(obj, "--:--");
        }
        {
            // Status Lamp
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.status_lamp = obj;
            lv_obj_set_pos(obj, 22, 17);
            lv_obj_set_size(obj, 20, 20);
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x3a4060), LV_PART_MAIN);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN);
        }
    }
    
    tick_screen_main();
}

void tick_screen_main() {
}

typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_main,
};
void tick_screen(int screen_index) {
    if (screen_index >= 0 && screen_index < 1) {
        tick_screen_funcs[screen_index]();
    }
}
void tick_screen_by_id(enum ScreensEnum screenId) {
    tick_screen(screenId - 1);
}

//
// Fonts
//

ext_font_desc_t fonts[] = {
#if LV_FONT_MONTSERRAT_8
    { "MONTSERRAT_8", &lv_font_montserrat_8 },
#endif
#if LV_FONT_MONTSERRAT_10
    { "MONTSERRAT_10", &lv_font_montserrat_10 },
#endif
#if LV_FONT_MONTSERRAT_12
    { "MONTSERRAT_12", &lv_font_montserrat_12 },
#endif
#if LV_FONT_MONTSERRAT_14
    { "MONTSERRAT_14", &lv_font_montserrat_14 },
#endif
#if LV_FONT_MONTSERRAT_16
    { "MONTSERRAT_16", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_18
    { "MONTSERRAT_18", &lv_font_montserrat_18 },
#endif
#if LV_FONT_MONTSERRAT_20
    { "MONTSERRAT_20", &lv_font_montserrat_20 },
#endif
#if LV_FONT_MONTSERRAT_22
    { "MONTSERRAT_22", &lv_font_montserrat_22 },
#endif
#if LV_FONT_MONTSERRAT_24
    { "MONTSERRAT_24", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_26
    { "MONTSERRAT_26", &lv_font_montserrat_26 },
#endif
#if LV_FONT_MONTSERRAT_28
    { "MONTSERRAT_28", &lv_font_montserrat_28 },
#endif
#if LV_FONT_MONTSERRAT_30
    { "MONTSERRAT_30", &lv_font_montserrat_30 },
#endif
#if LV_FONT_MONTSERRAT_32
    { "MONTSERRAT_32", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_34
    { "MONTSERRAT_34", &lv_font_montserrat_34 },
#endif
#if LV_FONT_MONTSERRAT_36
    { "MONTSERRAT_36", &lv_font_montserrat_36 },
#endif
#if LV_FONT_MONTSERRAT_38
    { "MONTSERRAT_38", &lv_font_montserrat_38 },
#endif
#if LV_FONT_MONTSERRAT_40
    { "MONTSERRAT_40", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_42
    { "MONTSERRAT_42", &lv_font_montserrat_42 },
#endif
#if LV_FONT_MONTSERRAT_44
    { "MONTSERRAT_44", &lv_font_montserrat_44 },
#endif
#if LV_FONT_MONTSERRAT_46
    { "MONTSERRAT_46", &lv_font_montserrat_46 },
#endif
#if LV_FONT_MONTSERRAT_48
    { "MONTSERRAT_48", &lv_font_montserrat_48 },
#endif
};

//
// Color themes
//

uint32_t active_theme_index = 0;

//
//
//

void create_screens() {

// Set default LVGL theme
    lv_display_t *dispp = lv_display_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), true, LV_FONT_DEFAULT);
    lv_display_set_theme(dispp, theme);
    
    // Initialize screens
    // Create screens
    create_screen_main();
}