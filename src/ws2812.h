/** @file ws2812.h @brief 声明由ws2812.cpp定义的状态灯初始化和显示接口。 */
#pragma once
#include <FastLED.h>

void setup_ws2812();

void ws2812_show(int color);
