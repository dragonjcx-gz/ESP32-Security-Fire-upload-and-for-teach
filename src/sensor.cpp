/**
 * @file sensor.cpp
 * @brief 温湿度、燃气采集、报警判断和传感器状态上传
 *
 * 【数据流】Modbus温湿度探头经RS485转换后进入UART1；MQ-4由ADC采样。
 * 数据完成换算和判断后写入本任务独立的JsonDocument与字符缓冲区，再发布到MQTT。
 */
#include <sensor.h>
#include <ModbusMaster.h>
#include <ArduinoJson.h>
#include <mqtt.h>
#include <math.h>

ModbusMaster node;
HardwareSerial mySerial(1);

// 传感器数据变量
float temp = 0.0f;
float hum = 0.0f;
float ppm = 0.0f;

bool success = false;
uint32_t voltage = 0;
uint8_t result = 0;

/**
 * @brief 周期读取温湿度和燃气数据，控制报警输出并发布状态
 * @param ptr FreeRTOS任务参数，当前未使用
 *
 * 【通信协议】UART规定串行收发方式，RS485是差分物理接口，Modbus规定设备地址、
 * 寄存器和报文含义；三者共同组成温湿度数据链。
 */
void sensor_task(void *ptr)
{
    while (true)
    {
        success = false;

        // =========================
        // 1. 读取温湿度
        // =========================
        result = node.readHoldingRegisters(0x0000, 2);
        Serial.printf("Modbus result = %d\n", result);

        if (result == ModbusMaster::ku8MBSuccess)
        {
            // 【基础知识】寄存器保存的是放大10倍的整数，除以10恢复为实际温湿度数值。
            // 0000H = 湿度
            hum = static_cast<float>(node.getResponseBuffer(0)) / 10.0f;

            // 0001H = 温度
            temp = static_cast<float>(node.getResponseBuffer(1)) / 10.0f;

            success = true;
        }
        else
        {
            Serial.println("温湿度读取失败");
        }

        // =========================
        // 2. 读取 MQ-4 燃气值
        // =========================
        // 【硬件接口】GPIO34读取ADC毫伏值；乘2是当前代码采用的电压补偿。
        // 具体分压比例和ppm公式精度仍需结合硬件电路、标定条件确认。
        voltage = 2 * analogReadMilliVolts(34);
        ppm = 47.362f * exp(1.4151f * (voltage / 1000.0f));

        if (ppm > 10000.0f)
        {
            ppm = 10000.0f;
        }

        // =========================
        // 3. 燃气报警判断
        // =========================
        bool fireAlarm = (ppm > 500.0f);

        if (fireAlarm)
        {
            digitalWrite(19, HIGH);
        }
        else
        {
            digitalWrite(19, LOW);
        }

        // =========================
        // 4. 组装自己的 JSON
        //    不再和红外共用 doc/jsonBuffer
        // =========================
        JsonDocument sensorDoc;
        char sensorBuffer[256];

        // 【并发安全】这是内存中的独立JSON对象和字符缓冲区，不是JSON文件，
        // 可避免与红外任务互相覆盖组包数据，但共享mqtt_client仍需另外加锁。
        sensorDoc["fireState"] = fireAlarm ? "on" : "off";
        sensorDoc["gas"] = ppm;

        if (success)
        {
            sensorDoc["temperature"] = temp;
            sensorDoc["humidity"] = hum;
        }

        // =========================
        // 5. 发布 MQTT（加锁，避免与红外任务抢占）
        // =========================
        if (mqtt_client.connected() && mqttMutex != NULL)
        {
            // 获取成功后进入MQTT发布临界区；若200 ms内未获得锁，本轮按现有逻辑跳过发布。
            if (xSemaphoreTake(mqttMutex, pdMS_TO_TICKS(200)) == pdTRUE)
            {
                serializeJson(sensorDoc, sensorBuffer, sizeof(sensorBuffer));
                mqtt_client.publish("home-assistant/security/fire/state", sensorBuffer);
                // 已获取的互斥锁必须释放，否则其他发布任务可能长期无法进入临界区。
                xSemaphoreGive(mqttMutex);
            }
        }

        // =========================
        // 6. 串口打印
        // =========================
        Serial.printf(
            "ADC电压值: %lu, ppm: %.2f, 温度: %.1f, 湿度: %.1f\n",
            (unsigned long)voltage,
            ppm,
            temp,
            hum);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief 配置UART1和Modbus从站，并创建传感器任务
 *
 * 当前参数为9600、8N1、RX=GPIO22、TX=GPIO23、从站地址1。
 */
void setup_sensor()
{
    // 温湿度探头：UART1
    // RX = GPIO22
    // TX = GPIO23
    mySerial.begin(9600, SERIAL_8N1, 22, 23);

    // Modbus 从站地址 = 1
    node.begin(1, mySerial);

    xTaskCreatePinnedToCore(
        sensor_task,
        "sensor_task",
        4096,
        NULL,
        1,
        NULL,
        1);
}
