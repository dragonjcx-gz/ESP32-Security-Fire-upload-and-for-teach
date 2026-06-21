/** @file ws2812.cpp @brief 初始化并控制GPIO18上的单颗WS2812状态灯。 */
// 【硬件接口】WS2812使用单线颜色数据；灯与ESP32需正确共地。
#include <ws2812.h>
#define NUM_LEDS 1
#define DATA_PIN 18

CRGB leds[NUM_LEDS];

/** @brief 按WS2812和GRB颜色顺序初始化FastLED。 */
void setup_ws2812() {
    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
}

/** @brief 设置并发送颜色；当前代码使用黑、绿、红、黄表示不同连接或命令状态。 */
void ws2812_show(const int color) {
    leds[0] = color;
    FastLED.show();
}
