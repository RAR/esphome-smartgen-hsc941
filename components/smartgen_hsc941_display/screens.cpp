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
            lv_tabview_set_tab_bar_size(obj, 32);
            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN);
            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // Overview
                    lv_obj_t *obj = lv_tabview_add_tab(parent_obj, "Overview");
                    objects.overview = obj;
                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW_WRAP, LV_PART_MAIN);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
                    lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
                    lv_obj_set_style_pad_bottom(obj, 10, LV_PART_MAIN);
                    lv_obj_set_style_pad_left(obj, 10, LV_PART_MAIN);
                    lv_obj_set_style_pad_right(obj, 10, LV_PART_MAIN);
                    lv_obj_set_style_pad_row(obj, 0, LV_PART_MAIN);
                    lv_obj_set_style_pad_column(obj, 0, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // Guage Container
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.guage_container = obj;
                            lv_obj_set_pos(obj, -19, -20);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(45));
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            add_style_guages_container(obj);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_pad_row(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_column(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 5, LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // Volt Guage Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.volt_guage_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(18), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    add_style_guage_panel(obj);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj0 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Voltage");
                                        }
                                        {
                                            // Voltage Guage
                                            lv_obj_t *obj = lv_arc_create(parent_obj);
                                            objects.voltage_guage = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 150, 150);
                                            lv_arc_set_range(obj, 200, 280);
                                            lv_arc_set_value(obj, 0);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_KNOB);
                                            lv_obj_set_style_arc_color(obj, lv_color_hex(0x4368ff), LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_MAIN);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Voltage Guage Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.voltage_guage_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdfdfdf), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj1 = obj;
                                                    lv_obj_set_pos(obj, 0, 30);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xd3d3d3), LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Volts");
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    // Freq Guage Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.freq_guage_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(18), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    add_style_guage_panel(obj);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj2 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Frequency");
                                        }
                                        {
                                            // HZ Guage
                                            lv_obj_t *obj = lv_arc_create(parent_obj);
                                            objects.hz_guage = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 150, 150);
                                            lv_arc_set_range(obj, 45, 65);
                                            lv_arc_set_value(obj, 0);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_KNOB);
                                            lv_obj_set_style_arc_color(obj, lv_color_hex(0x4368ff), LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_MAIN);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // HZ Guage Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.hz_guage_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdfdfdf), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj3 = obj;
                                                    lv_obj_set_pos(obj, 3, 30);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xd3d3d3), LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Hertz");
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    // RPM Guage Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.rpm_guage_panel = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(18), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    add_style_guage_panel(obj);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj4 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Speed");
                                        }
                                        {
                                            // RPM Guage
                                            lv_obj_t *obj = lv_arc_create(parent_obj);
                                            objects.rpm_guage = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 150, 150);
                                            lv_arc_set_range(obj, 0, 2000);
                                            lv_arc_set_value(obj, 0);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_KNOB);
                                            lv_obj_set_style_arc_color(obj, lv_color_hex(0x4368ff), LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_MAIN);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // RPM Guage Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.rpm_guage_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdfdfdf), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj5 = obj;
                                                    lv_obj_set_pos(obj, 0, 30);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xd3d3d3), LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "RPM");
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    // HZ Guage Panel
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.hz_guage_panel = obj;
                                    lv_obj_set_pos(obj, 5, 0);
                                    lv_obj_set_size(obj, LV_PCT(18), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    add_style_guage_panel(obj);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj6 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Load");
                                        }
                                        {
                                            // Load Guage
                                            lv_obj_t *obj = lv_arc_create(parent_obj);
                                            objects.load_guage = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 150, 150);
                                            lv_arc_set_value(obj, 0);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_KNOB);
                                            lv_obj_set_style_arc_color(obj, lv_color_hex(0x4368ff), LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_MAIN);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Load Guage Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.load_guage_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdfdfdf), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj7 = obj;
                                                    lv_obj_set_pos(obj, 0, 30);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xd3d3d3), LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Percent");
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    // HZ Guage Panel_1
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.hz_guage_panel_1 = obj;
                                    lv_obj_set_pos(obj, 5, 0);
                                    lv_obj_set_size(obj, LV_PCT(18), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    add_style_guage_panel(obj);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj8 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Fuel");
                                        }
                                        {
                                            // Fuel Guage
                                            lv_obj_t *obj = lv_arc_create(parent_obj);
                                            objects.fuel_guage = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 150, 150);
                                            lv_arc_set_range(obj, 0, 325);
                                            lv_arc_set_value(obj, 0);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_KNOB);
                                            lv_obj_set_style_arc_color(obj, lv_color_hex(0x4368ff), LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_INDICATOR);
                                            lv_obj_set_style_arc_width(obj, 15, LV_PART_MAIN);
                                            lv_obj_set_style_arc_rounded(obj, false, LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    // Fuel Guage Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.fuel_guage_label = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xdfdfdf), LV_PART_MAIN);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_40, LV_PART_MAIN);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "--");
                                                }
                                                {
                                                    // Fuel Unit Label
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.fuel_unit_label = obj;
                                                    lv_obj_set_pos(obj, 0, 30);
                                                    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0xd3d3d3), LV_PART_MAIN);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN);
                                                    lv_label_set_text_static(obj, "Gallons");
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, -19, 235);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(55));
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW_WRAP, LV_PART_MAIN);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
                            lv_obj_set_style_pad_top(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_bottom(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 5, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_row(obj, 0, LV_PART_MAIN);
                            lv_obj_set_style_pad_column(obj, 5, LV_PART_MAIN);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(62), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    {
                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                    }
                                    {
                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                    }
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj9 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Engine");
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
                                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN_WRAP, LV_PART_MAIN);
                                            lv_obj_set_style_pad_row(obj, 5, LV_PART_MAIN);
                                            lv_obj_set_style_pad_column(obj, 5, LV_PART_MAIN);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj10 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Water Temperature");
                                                        }
                                                        {
                                                            // Water Temp Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.water_temp_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj11 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Oil Pressure");
                                                        }
                                                        {
                                                            // Oil Pressure Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.oil_pressure_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj12 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Battery Voltage");
                                                        }
                                                        {
                                                            // Battery Voltage Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.battery_voltage_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj13 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Charge Voltage");
                                                        }
                                                        {
                                                            // Charge Voltage Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.charge_voltage_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj14 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Aux Sensor 1");
                                                        }
                                                        {
                                                            // Aux Sensor Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.aux_sensor_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj15 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Engine State");
                                                        }
                                                        {
                                                            // Engine State Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.engine_state_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj16 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Mode");
                                                        }
                                                        {
                                                            // Auto State Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.auto_state_label = obj;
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
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_PCT(49), 36);
                                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_row_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        static lv_coord_t dsc[] = {0, LV_GRID_TEMPLATE_LAST};
                                                        lv_obj_set_style_grid_column_dsc_array(obj, dsc, LV_PART_MAIN);
                                                    }
                                                    {
                                                        lv_obj_t *parent_obj = obj;
                                                        {
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.obj17 = obj;
                                                            lv_obj_set_pos(obj, 0, 0);
                                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                                            lv_label_set_text_static(obj, "Estimated Runtime");
                                                        }
                                                        {
                                                            // Estimated Runtime Label
                                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                                            objects.estimated_runtime_label = obj;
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
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(30), LV_PCT(100));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj18 = obj;
                                            lv_obj_set_pos(obj, 0, 10);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "Alarms");
                                        }
                                        {
                                            // Alarm List
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            objects.alarm_list = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(95));
                                            lv_obj_set_style_pad_top(obj, 10, LV_PART_MAIN);
                                            lv_obj_set_style_pad_bottom(obj, 10, LV_PART_MAIN);
                                            lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                                            lv_obj_set_style_pad_row(obj, 3, LV_PART_MAIN);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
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
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
                            lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW_WRAP, LV_PART_MAIN);
                            lv_obj_set_style_pad_left(obj, 10, LV_PART_MAIN);
                            lv_obj_set_style_pad_right(obj, 20, LV_PART_MAIN);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN);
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
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1e2024), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1e2024), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x1e2024), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN);
                                            lv_label_set_text_static(obj, "--");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(60));
                                    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN_WRAP, LV_PART_MAIN);
                                    lv_obj_set_style_pad_row(obj, 5, LV_PART_MAIN);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj19 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj20 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj21 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj22 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj23 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj24 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj25 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj26 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN);
                                                    lv_obj_set_style_text_color(obj, lv_color_hex(0x8d8d8d), LV_PART_MAIN);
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
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x22c55e), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj27 = obj;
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
                    objects.obj28 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                }
                {
                    // stop button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.stop_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 100, LV_PCT(100));
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0xef4444), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj29 = obj;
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
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj30 = obj;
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
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj31 = obj;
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
                    objects.obj32 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                }
                {
                    // xfer on button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.xfer_on_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 120, LV_PCT(100));
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj33 = obj;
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
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj34 = obj;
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
                    objects.obj35 = obj;
                    lv_obj_set_pos(obj, 5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_PCT(100));
                    static lv_point_precise_t line_points[] = {
                        { 0, 0 },
                        { 0, 60 }
                    };
                    lv_line_set_points(obj, line_points, 2);
                    lv_obj_set_style_line_rounded(obj, true, LV_PART_MAIN);
                    lv_obj_set_style_line_width(obj, 5, LV_PART_MAIN);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                }
                {
                    // reset button
                    lv_obj_t *obj = lv_button_create(parent_obj);
                    objects.reset_button = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 110, LV_PCT(100));
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x8b93b3), LV_PART_MAIN);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x282b30), LV_PART_MAIN);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj36 = obj;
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
            lv_obj_set_pos(obj, 692, 10);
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
            lv_obj_set_pos(obj, 878, 10);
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
            lv_obj_set_pos(obj, 54, 10);
            lv_obj_set_size(obj, 526, 36);
            lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_28, LV_PART_MAIN);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xdee2ec), LV_PART_MAIN);
            lv_label_set_text(obj, "Starting up");
        }
        {
            // Header Time Label
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.header_time_label = obj;
            lv_obj_set_pos(obj, 586, 19);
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