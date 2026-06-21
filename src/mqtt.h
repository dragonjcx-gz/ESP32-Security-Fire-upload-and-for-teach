/** @file mqtt.h @brief 声明MQTT初始化接口，以及由mqtt.cpp定义的共享客户端和互斥锁。 */
// extern只提供跨文件引用声明，不会在本头文件中重复创建对象。
#pragma once
#include <PubSubClient.h>
#include <WiFi.h>
#include <ws2812.h>
#include <infrared.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

extern PubSubClient mqtt_client;
extern SemaphoreHandle_t mqttMutex;

void setup_wifi();
void setup_mqtt();
