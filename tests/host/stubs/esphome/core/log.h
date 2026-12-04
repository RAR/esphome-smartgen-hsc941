#pragma once
#include <cstdio>
#define ESP_LOGX(l, tag, fmt, ...) fprintf(stderr, "[" l "][%s] " fmt "\n", tag, ##__VA_ARGS__)
#define ESP_LOGE(tag, ...) ESP_LOGX("E", tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) ESP_LOGX("W", tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) ESP_LOGX("I", tag, __VA_ARGS__)
#define ESP_LOGD(tag, ...) ESP_LOGX("D", tag, __VA_ARGS__)
#define ESP_LOGCONFIG(tag, ...) ESP_LOGX("C", tag, __VA_ARGS__)
