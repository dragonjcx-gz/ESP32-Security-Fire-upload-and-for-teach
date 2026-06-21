/** @file infrared.h @brief 声明由infrared.cpp定义的433监听、初始化和探头管理接口。 */
#pragma once

void listen_infrared(void *ptr);

void setup_infrared();

void pair_infrared();

void clear_infrared();
