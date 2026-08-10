# 编译与烧录

## 需要的软件

- Keil MDK-ARM，工程当前使用 ARM Compiler 5。
- ST-Link 驱动和下载器。
- 嘉立创EDA，用于查看和修改 `.epro2` PCB 工程。

## 配置 WiFi

编辑：

```text
firmware/HARDWARE/inc/wifi.h
```

确认：

```c
#define SSID "WiFi名称"
#define PASS "WiFi密码"
```

ESP8266 使用 STA 模式连接热点，不会主动创建热点。热点需要启用 2.4 GHz。

## 配置阿里云 MQTT

编辑：

```text
firmware/HARDWARE/inc/mqtt.h
```

检查当前启用的：

- `PRODUCTKEY`
- `DEVICENAME`
- `DEVICESECRE`
- `S_TOPIC_NAME`
- `P_TOPIC_NAME`

程序会根据 ProductKey 生成阿里云华东 2 区域 MQTT 域名，并连接 1883 端口。

## Keil 编译

1. 打开 `firmware/USER/工程文件.uvprojx`。
2. 选择目标 `工程`。
3. 确认编译器为 ARM Compiler 5。
4. 执行 Rebuild。
5. 确认结果为 `0 Error(s)`，再下载到 STM32。

## 上电检查

建议按下面顺序排查：

1. OLED 是否正常显示六个页面。
2. PB12-PB15 四个按键是否都能响应。
3. GY906 温度和 MSP20 压力值是否更新。
4. 手指覆盖 MAX30102 后，心率和血氧是否在一个完整采样周期后出现。
5. GPS 在室外或窗边是否输出有效经纬度。
6. ESP8266 是否连接 2.4 GHz WiFi。
7. 阿里云设备是否在线并持续收到两组属性数据。

若 Keil 下载时出现兼容芯片提示，应同时检查擦除、编程和 Verify 的实际结果，不能只根据一行提示
判断是否烧录成功。
