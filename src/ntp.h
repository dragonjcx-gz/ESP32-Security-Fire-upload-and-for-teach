/** @file ntp.h @brief 声明NTP接口；extern对象实际定义在ntp.cpp中。 */
#pragma once
#include <WiFiUdp.h>
#include <NTPClient.h>
extern WiFiUDP ntpUDP;
extern NTPClient timeClient;

void setup_ntp();

String get_current_time();
