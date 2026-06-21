/**
 * @file main.cpp
 * @brief 项目启动入口，按依赖关系初始化联网、时间、安防和消防模块
 *
 * 【项目逻辑】setup()完成一次性初始化；各业务模块随后由FreeRTOS任务持续运行。
 */
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <mqtt.h>
#include <sensor.h>
#include <ws2812.h>
#include <infrared.h>
#include <ntp.h>

/**
 * @brief 初始化串口、输出引脚和各功能模块
 *
 * 先初始化状态灯，再完成Wi-Fi与MQTT连接，最后启动依赖通信资源的业务模块，
 * 可避免业务任务在共享MQTT客户端尚未就绪时开始发布。
 */
void setup()
{
  Serial.begin(115200);
  delay(3000);
  Serial.println("ESP32启动开始");

  pinMode(2, OUTPUT);
  pinMode(19, OUTPUT);

  setup_ws2812();

  // 先联网
  setup_mqtt();

  // 再启动依赖网络的模块
  setup_ntp();
  setup_infrared();
  setup_sensor();
}

void loop()
{
  // 【FreeRTOS】周期工作已交给各模块创建的任务，因此Arduino主循环无需重复调度业务。
}
