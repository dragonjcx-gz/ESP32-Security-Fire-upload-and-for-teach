/**
 * @file infrared.cpp
 * @brief 接收433 MHz模块串口报码、保持安防状态并上传MQTT
 *
 * 【数据流】红外探头负责检测人体活动并无线发射，433接收模块将报码转换为串口数据，
 * ESP32通过Serial2识别触发前缀。完整LC报文含义仍需结合模块资料确认。
 */
#include <infrared.h>
#include <ArduinoJson.h>
#include <mqtt.h>

#define KEY_PIN 21

// 最近一次收到红外报码的时间
unsigned long lastInfraredTriggerTime = 0;

// 当前安防状态，避免重复无意义发布
bool lastSecurityState = false;

/**
 * @brief 轮询Serial2，识别触发报文并仅在安防状态变化时发布
 * @param ptr FreeRTOS任务参数，当前未使用
 */
void listen_infrared(void *ptr)
{
    while (true)
    {
        // =========================
        // 1. 读取 433 模块串口输出
        // =========================
        if (Serial2.available() > 0)
        {
            // 【基础知识】available()表示接收缓冲区已有可读数据，随后读取到换行符并去除首尾空白。
            String cmd = Serial2.readStringUntil('\n');
            cmd.trim();

            Serial.print("收到红外信号: ");
            Serial.println(cmd);

            // 只要收到合法 LC 帧头，就认为红外触发
            if (cmd.startsWith("LC:"))
            {
                lastInfraredTriggerTime = millis();
            }
        }

        // =========================
        // 2. 触发后保持 3 秒为 on
        // =========================
        bool currentSecurityState = false;

        // 【基础知识】millis()差值实现非阻塞计时；任务仍可继续轮询串口和判断状态。
        if (millis() - lastInfraredTriggerTime < 3000)
        {
            currentSecurityState = true;
        }
        else
        {
            currentSecurityState = false;
        }

        // =========================
        // 3. 只有状态变化时才发布，避免疯狂刷 MQTT
        // =========================
        if (currentSecurityState != lastSecurityState)
        {
            JsonDocument infraredDoc;
            char infraredBuffer[128];

            // 【并发安全】红外任务使用独立的内存JSON对象和缓冲区，避免与传感器任务互相覆盖。
            infraredDoc["securityState"] = currentSecurityState ? "on" : "off";

            if (mqtt_client.connected() && mqttMutex != NULL)
            {
                if (xSemaphoreTake(mqttMutex, pdMS_TO_TICKS(200)) == pdTRUE)
                {
                    // mqtt_client是跨任务共享对象，互斥锁使两个业务发布片段不能同时执行。
                    serializeJson(infraredDoc, infraredBuffer, sizeof(infraredBuffer));
                    mqtt_client.publish("home-assistant/security/fire/state", infraredBuffer);
                    xSemaphoreGive(mqttMutex);
                }
            }

            // 当前逻辑无论是否成功获得锁、完成发布，都会更新状态；相关风险只作记录，不改代码。
            lastSecurityState = currentSecurityState;
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * @brief 配置433接收串口和模块按键控制脚，并创建监听任务
 */
void setup_infrared()
{
    // 433 串口接收
    // RX = GPIO16
    // TX = GPIO17（即使模块只有 TX，这里写上也没关系）
    Serial2.begin(9600, SERIAL_8N1, 16, 17);

    pinMode(KEY_PIN, OUTPUT);
    digitalWrite(KEY_PIN, HIGH);

    xTaskCreatePinnedToCore(
        listen_infrared,
        "listen_infrared",
        4096,
        nullptr,
        1,
        nullptr,
        1);
}

// 连续短按两次开始配对
/**
 * @brief 通过GPIO21模拟两次短按，触发接收模块的配对操作
 */
void pair_infrared()
{
    Serial.println("执行红外探头配对逻辑");

    digitalWrite(KEY_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(150));

    digitalWrite(KEY_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(200));

    digitalWrite(KEY_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(150));

    digitalWrite(KEY_PIN, HIGH);
}

// 长按 8 秒以上清除所有探头
/**
 * @brief 通过GPIO21保持低电平约8.5秒，触发接收模块清空操作
 */
void clear_infrared()
{
    Serial.println("执行红外探头清空逻辑");

    digitalWrite(KEY_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(8500));
    digitalWrite(KEY_PIN, HIGH);
}
