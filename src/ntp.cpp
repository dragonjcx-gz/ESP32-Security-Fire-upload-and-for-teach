/** @file ntp.cpp @brief 初始化NTP客户端并提供格式化时间读取函数。 */
// 【通信协议】NTP依赖Wi-Fi；当前get_current_time()尚未参与JSON、MQTT或报警业务。
#include <ntp.h>
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org");

/** @brief 启动NTP客户端并设置UTC+8偏移。 */
void setup_ntp() {
    timeClient.begin();
    timeClient.setTimeOffset(8 * 3600);
}

/** @brief 更新时间并返回格式化字符串；有效性取决于NTP更新结果。 */
String get_current_time() {
    // 更新时间
    timeClient.update();

    // 获取当前时间
    unsigned long epochTime = timeClient.getEpochTime();
    const tm *t = localtime(reinterpret_cast<time_t *>(&epochTime));

    // 打印当前时间
    char buf[30];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    Serial.printf("当前时间: %s\n", buf);
    return {buf};
}
