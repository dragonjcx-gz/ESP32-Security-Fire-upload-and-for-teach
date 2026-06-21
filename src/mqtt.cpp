/**
 * @file mqtt.cpp
 * @brief Wi-Fi配网、MQTT连接维护、命令接收和共享MQTT资源管理
 *
 * 【通信协议】WiFiManager负责获取并保存网络配置；WiFiClient提供TCP连接，
 * PubSubClient在其上实现MQTT连接、订阅、发布和回调。
 */
#include "WiFiManager.h"
#include <mqtt.h>

auto mqtt_server = "IP";
auto mqtt_username = "esp32";
auto mqtt_password = "password";

WiFiClient espClient;
PubSubClient mqtt_client(espClient);

SemaphoreHandle_t mqttMutex = NULL;

/**
 * @brief 使用WiFiManager连接已保存网络，必要时开启配网页面
 *
 * 【故障排查】若看不到配网热点，可能是设备已经保存网络并正在自动连接。
 */
void setup_wifi()
{
    ws2812_show(CRGB::Black);
    WiFiManager manager;
    // manager.resetSettings(); // 临时加这一句，清空已保存的 WiFi
    // delay(1000);

    manager.autoConnect("ESP32安防报警器");
    Serial.println("准备连接WiFi，请打开手机搜索WiFi热点[ESP32安防报警器]，连接网络");
    while (!WiFi.isConnected())
    {
        Serial.print(".");
        delay(1000);
    }
    Serial.println("");
    Serial.println("WiFi连接成功");
}

/**
 * @brief 在MQTT断线时循环尝试连接，并在成功后订阅命令主题
 *
 * 连接用于建立会话，订阅用于接收指定主题，发布用于向主题发送消息。
 */
void reconnect()
{
    while (!mqtt_client.connected())
    {
        Serial.println("Attempting MQTT connection...");
        if (mqtt_client.connect("ESP32-power-", mqtt_username, mqtt_password))
        {
            Serial.println("mqtt connected");
            mqtt_client.subscribe("/command");
            mqtt_client.publish("home-assistant/security/fire/online/state", "online", true);
        }
        else
        {
            Serial.print("failed, rc=");
            Serial.print(mqtt_client.state());
            Serial.println(" try again in 5 seconds");
            vTaskDelay(3000);
        }
        vTaskDelay(1);
    }
}

/**
 * @brief 持续维护MQTT连接并处理收包、心跳和回调
 * @param ptr FreeRTOS任务参数，当前未使用
 */
void check_mqtt(void *ptr)
{
    while (true)
    {
        if (!mqtt_client.connected())
        {
            reconnect();
        }
        mqtt_client.loop();
        vTaskDelay(1);
    }
}

/**
 * @brief 处理订阅主题收到的命令消息
 *
 * 【项目逻辑】on/off控制GPIO2和状态灯，add_sensor/clear_sensor调用探头管理函数。
 * 回调中的延时会占用MQTT维护路径，其影响记录在REVIEW_NOTES.md，本次不修改。
 */
void callback(char *topic, const byte *payload, const unsigned int length)
{
    char message[length];
    for (int i = 0; i < length; i++)
    {
        message[i] = static_cast<char>(payload[i]);
    }
    message[length] = '\0';
    Serial.printf("收到消息: %s\n", message);
    if (strstr(message, "on"))
    {
        digitalWrite(2, 1);
        ws2812_show(CRGB::Red);
    }
    else if (strstr(message, "off"))
    {
        digitalWrite(2, 0);
        ws2812_show(CRGB::Yellow);
        delay(2000);

        ws2812_show(CRGB::Green);
    }
    else if (strstr(message, "add_sensor")) // 探头配对
    {
        pair_infrared();
    }
    else if (strstr(message, "clear_sensor")) // 清空探头
    {
        clear_infrared();
    }
}

/**
 * @brief 创建MQTT互斥锁，完成联网、客户端配置并启动维护任务
 *
 * 【并发安全】当前互斥锁供传感器与红外任务保护各自的发布片段，
 * 并未覆盖mqtt_client.loop()、重连等全部客户端访问，不能视为完整线程安全方案。
 */
void setup_mqtt()
{
    if (mqttMutex == NULL)
    {
        mqttMutex = xSemaphoreCreateMutex();
    }

    setup_wifi();
    mqtt_client.setServer(mqtt_server, 1883);
    mqtt_client.setCallback(callback);
    reconnect();
    ws2812_show(CRGB::Green);
    xTaskCreatePinnedToCore(check_mqtt, "check_mqtt", 8192, nullptr, 1, nullptr, 1);
}
