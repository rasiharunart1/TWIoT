# TWSmarthome ESP32 Library

Library IoT untuk ESP32 yang memudahkan koneksi ke platform smart home berbasis cloud dengan dukungan MQTT, HTTP API, I2C, dan relay control.

## Fitur Utama

- 🌐 **WiFi Connectivity**: Otomatis connect dan reconnect ke WiFi
- 🔐 **Device Authentication**: Autentikasi device menggunakan device code
- 📡 **MQTT Support**: Publish dan subscribe ke MQTT broker
- 🎛️ **Widget Management**: Kelola toggle, slider, gauge, dan sensor widgets
- ⚡ **Relay Control**: Kontrol hingga 10 relay dengan mudah
- 🔌 **I2C Communication**: Komunikasi dengan device I2C eksternal
- 📊 **Auto Publish**: Otomatis publish sensor readings
- 🎯 **Callback System**: Trigger custom function saat widget berubah
- 💾 **Virtual Pins**: Simpan state di memory untuk multiple values

## Instalasi

### Persyaratan
- ESP32 Board
- Arduino IDE atau PlatformIO
- Library dependencies:
  - `WiFi.h` (built-in)
  - `HTTPClient.h` (built-in)
  - `ArduinoJson.h` (v6.x)
  - `PubSubClient.h` (mqtt)
  - `Wire.h` (built-in untuk I2C)

### Instalasi Library

1. Download repository ini
2. Copy folder `TWSmarthome` ke `Arduino/libraries/`
3. Di Arduino IDE, verify bahwa library muncul di `Sketch > Include Library`

## Quick Start

### Setup Dasar

```cpp
#include <TWSmarthome.h>

// Inisialisasi dengan API URL
TWSmarthome device("https://diklat.mdpower.io/api/devices");

void setup() {
  // Set WiFi credentials
  device.setWiFi("SSID", "PASSWORD");
  
  // Set unique device code
  device.setDeviceCode("DEVICE001");
  
  // Mulai device
  device.begin();
}

void loop() {
  // Harus dipanggil di setiap loop untuk menjaga koneksi
  device.run();
}
```

## Dokumentasi API

### Configuration Methods

#### `setWiFi(const char* ssid, const char* password)`
Mengatur WiFi credentials untuk ESP32.

```cpp
device.setWiFi("MyNetwork", "MyPassword123");
```

#### `setDeviceCode(String code)`
Mengatur unique device code untuk authentication.

```cpp
device.setDeviceCode("ESP32_LIVINGROOM_001");
```

#### `setApiBaseUrl(String url)`
Mengatur custom API base URL (default: https://diklat.mdpower.io/api/devices).

```cpp
device.setApiBaseUrl("https://custom-api.com/api/devices");
```

#### `setFetchInterval(unsigned long ms)`
Mengatur interval fetch widget values dari server (default: 5000ms).

```cpp
device.setFetchInterval(10000); // Fetch setiap 10 detik
```

#### `setPublishInterval(unsigned long ms)`
Mengatur interval publish sensor readings (default: 2000ms).

```cpp
device.setPublishInterval(5000); // Publish setiap 5 detik
```

#### `setHeartbeatInterval(unsigned long ms)`
Mengatur interval heartbeat/ping ke server (default: 5000ms).

```cpp
device.setHeartbeatInterval(30000); // Heartbeat setiap 30 detik
```

#### `enableAutoPublish(bool enable)`
Mengaktifkan auto-publish sensor data.

```cpp
device.enableAutoPublish(true);
```

### Pin Management

#### `setPinMapping(String name, int pin, String mode)`
Map widget ke GPIO pin dengan mode tertentu.

```cpp
device.setPinMapping("LED_RUANG_TAMU", 5, "OUTPUT");
device.setPinMapping("SENSOR_SUHU", 34, "INPUT");
device.setPinMapping("BUTTON_1", 18, "INPUT_PULLUP");
```

Mode yang tersedia: `OUTPUT`, `INPUT`, `INPUT_PULLUP`

#### `addPinMapping(PinMapping mapping)`
Tambah pin mapping menggunakan struct.

```cpp
PinMapping mapping = {"RELAY_PUMP", 12, "OUTPUT"};
device.addPinMapping(mapping);
```

### Relay Control

#### `setRelayPin(int index, int pin)`
Atur GPIO pin untuk relay pada index tertentu.

```cpp
device.setRelayPin(0, 32); // Relay 0 di pin 32
device.setRelayPin(1, 33); // Relay 1 di pin 33
```

#### `writeRelay(int index, bool state)`
Kontrol relay state (HIGH/LOW).

```cpp
device.writeRelay(0, true);  // Turn ON relay 0
device.writeRelay(0, false); // Turn OFF relay 0
```

#### `readRelay(int index)`
Baca state relay saat ini.

```cpp
if (device.readRelay(0)) {
  Serial.println("Relay 0 is ON");
}
```

### I2C Communication

#### `initI2C(int sda, int scl, int addr)`
Inisialisasi I2C dengan custom SDA, SCL pins dan address.

```cpp
device.initI2C(21, 22, 0x08); // SDA=21, SCL=22, Addr=0x08
```

#### `sendI2C(String text)`
Kirim data ke I2C device.

```cpp
device.sendI2C("COMMAND_1");
```

#### `receiveI2C()`
Terima data dari I2C device (max 32 bytes).

```cpp
String data = device.receiveI2C();
Serial.println(data);
```

### Widget Management

#### `getWidgetValue(String key)`
Ambil value widget berdasarkan key.

```cpp
String value = device.getWidgetValue("temperature");
```

#### `getWidgetValueByName(String name)`
Ambil value widget berdasarkan nama.

```cpp
String value = device.getWidgetValueByName("Living Room Temp");
```

#### `getWidget(String key)`
Ambil pointer ke widget object.

```cpp
Widget* w = device.getWidget("humidity");
if (w) {
  Serial.println(w->value);
}
```

#### `updateWidget(String key, String value)`
Update widget value via key.

```cpp
device.updateWidget("temperature", "25.5");
```

#### `updateWidget(int index, String value)`
Update widget value via index.

```cpp
device.updateWidget(0, "1"); // Update widget pertama ke "1"
```

#### `updateWidgetByName(String name, String value)`
Update widget value via nama.

```cpp
device.updateWidgetByName("Light Status", "on");
```

### Sensor Publishing

#### `publishSensor(String key, String/float/int value)`
Publish sensor reading ke MQTT.

```cpp
device.publishSensor("temperature", 25.5);
device.publishSensor("humidity", 60);
device.publishSensor("status", "online");
```

### Virtual Pins

Virtual pins untuk menyimpan data di memory tanpa GPIO.

#### `virtualWrite(int pin, String/float/int value)`
Write value ke virtual pin.

```cpp
device.virtualWrite(0, "sensor_data");
device.virtualWrite(1, 123.45);
```

#### `virtualRead(int pin)`
Read value dari virtual pin.

```cpp
String data = device.virtualRead(0);
```

### Callbacks

#### `onWidgetChange(String key, callback)`
Trigger callback saat widget dengan key tertentu berubah.

```cpp
device.onWidgetChange("light_switch", [](String value) {
  Serial.print("Light switch changed to: ");
  Serial.println(value);
  
  if (value == "1" || value == "true") {
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
  }
});
```

#### `onWidgetChange(int index, callback)`
Trigger callback berdasarkan widget index.

```cpp
device.onWidgetChange(0, [](String value) {
  Serial.print("Widget 0 changed to: ");
  Serial.println(value);
});
```

#### `onWidgetChangeByName(String name, callback)`
Trigger callback berdasarkan widget name.

```cpp
device.onWidgetChangeByName("Temperature", [](String value) {
  Serial.print("Temperature: ");
  Serial.println(value);
});
```

### Status & Monitoring

#### `isConnected()`
Cek apakah WiFi dan MQTT terhubung.

```cpp
if (device.isConnected()) {
  Serial.println("Device connected to cloud");
}
```

#### `isWiFiConnected()`
Cek status WiFi saja.

```cpp
if (device.isWiFiConnected()) {
  Serial.println("WiFi connected");
}
```

#### `isMQTTConnected()`
Cek status MQTT connection.

```cpp
if (device.isMQTTConnected()) {
  Serial.println("MQTT connected");
}
```

#### `getRSSI()`
Ambil WiFi signal strength (dBm).

```cpp
int rssi = device.getRSSI();
Serial.print("Signal: ");
Serial.println(rssi); // Contoh: -65 dBm
```

#### `getUptime()`
Ambil uptime device dalam detik.

```cpp
unsigned long uptime = device.getUptime();
Serial.print("Uptime: ");
Serial.print(uptime);
Serial.println(" seconds");
```

#### `getDeviceStatus()`
Ambil status device dalam format JSON.

```cpp
String status = device.getDeviceStatus();
Serial.println(status);
// Output: {"wifi_connected":true,"mqtt_connected":true,"rssi":-65,"uptime":3600,"free_heap":123456}
```

#### `printStatus()`
Print status device ke Serial.

```cpp
device.printStatus();
// Output:
// === WithinkDevice Status ===
// WiFi: Connected
// MQTT: Connected
// RSSI: -65 dBm
// Uptime: 3600 s
// Free Heap: 123456 bytes
// ============================
```

#### `printWidgets()`
Print semua widgets ke Serial.

```cpp
device.printWidgets();
// Output:
// === Widgets ===
// Key: temp, Name: Temperature, Value: 25.5, Pin: 34
// Key: light, Name: Light, Value: 1, Pin: 5
// ===============
```

### Lifecycle

#### `begin()`
Inisialisasi device, connect ke WiFi, authenticate, dan setup MQTT.

```cpp
void setup() {
  device.setWiFi("SSID", "PASSWORD");
  device.setDeviceCode("DEVICE001");
  device.begin(); // Blocking sampai berhasil
}
```

#### `run()`
Main loop function - maintain connections dan process messages.

```cpp
void loop() {
  device.run(); // Non-blocking
  delay(10);
}
```

## Contoh Lengkap

### 1. Smart Light Control

```cpp
#include <TWSmarthome.h>

#define LED_PIN 5
#define BUTTON_PIN 18

TWSmarthome device("https://diklat.mdpower.io/api/devices");

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  
  device.setWiFi("MyNetwork", "Password123");
  device.setDeviceCode("SMART_LIGHT_01");
  
  // Map widget ke pin
  device.setPinMapping("Light Control", LED_PIN, "OUTPUT");
  
  // Setup callback
  device.onWidgetChangeByName("Light Control", [](String value) {
    bool state = (value == "1" || value == "true");
    digitalWrite(LED_PIN, state ? HIGH : LOW);
    Serial.println(state ? "Light ON" : "Light OFF");
  });
  
  device.begin();
}

void loop() {
  device.run();
  
  // Baca button dan publish
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(50); // Debounce
    bool currentState = digitalRead(LED_PIN);
    digitalWrite(LED_PIN, !currentState);
    device.publishSensor("light_status", !currentState ? "on" : "off");
    delay(200);
  }
}
```

### 2. Temperature & Humidity Sensor

```cpp
#include <TWSmarthome.h>
#include <DHT.h>

#define DHTPIN 17
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);
TWSmarthome device("https://diklat.mdpower.io/api/devices");

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  device.setWiFi("MyNetwork", "Password123");
  device.setDeviceCode("SENSOR_TEMP_01");
  device.setPublishInterval(5000); // Publish setiap 5 detik
  device.enableAutoPublish(true);
  
  device.setPinMapping("Temperature", 34, "INPUT");
  device.setPinMapping("Humidity", 35, "INPUT");
  
  device.begin();
}

void loop() {
  device.run();
  
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  if (!isnan(humidity) && !isnan(temperature)) {
    device.publishSensor("temperature", temperature);
    device.publishSensor("humidity", humidity);
  }
}
```

### 3. Multiple Relay Control

```cpp
#include <TWSmarthome.h>

TWSmarthome device("https://diklat.mdpower.io/api/devices");

void setup() {
  Serial.begin(115200);
  
  device.setWiFi("MyNetwork", "Password123");
  device.setDeviceCode("RELAY_CONTROLLER_01");
  
  // Setup 4 relays
  device.setRelayPin(0, 32);
  device.setRelayPin(1, 33);
  device.setRelayPin(2, 25);
  device.setRelayPin(3, 26);
  
  // Setup callbacks untuk setiap relay
  device.onWidgetChangeByName("Relay 1", [](String value) {
    device.writeRelay(0, value == "1");
  });
  
  device.onWidgetChangeByName("Relay 2", [](String value) {
    device.writeRelay(1, value == "1");
  });
  
  device.begin();
}

void loop() {
  device.run();
}
```

### 4. Slider Control (PWM)

```cpp
#include <TWSmarthome.h>

#define PWM_PIN 5

TWSmarthome device("https://diklat.mdpower.io/api/devices");

void setup() {
  Serial.begin(115200);
  
  device.setWiFi("MyNetwork", "Password123");
  device.setDeviceCode("PWM_DIMMER_01");
  
  device.setPinMapping("Brightness", PWM_PIN, "OUTPUT");
  
  // Slider change callback
  device.onWidgetChangeByName("Brightness", [](String value) {
    // Value: 0-100 dari slider
    int brightness = constrain(value.toInt(), 0, 100);
    int pwmValue = map(brightness, 0, 100, 0, 255);
    analogWrite(PWM_PIN, pwmValue);
    
    Serial.print("Brightness: ");
    Serial.println(brightness);
  });
  
  device.begin();
}

void loop() {
  device.run();
}
```

## Troubleshooting

### WiFi Connection Failed
- Cek SSID dan password
- Pastikan router dalam range
- Periksa RSSI dengan `device.getRSSI()`

### MQTT Connection Failed
- Verify MQTT server dan port di response authentication
- Periksa device code valid
- Lihat error code di Serial output

### Widgets Not Updating
- Pastikan `device.run()` dipanggil di loop
- Check device connectivity dengan `device.isConnected()`
- Verify widget mapping dengan `device.printWidgets()`

### I2C Communication Issues
- Pastikan SDA/SCL pins correct
- Add pull-up resistors (4.7kΩ) ke SDA dan SCL
- Verify I2C address dengan scanner

## Error Codes (MQTT Connection)

| Code | Meaning | Solution |
|------|---------|----------|
| -4 | Connection timeout | Cek network connectivity |
| -3 | Connection lost | Reconnect device |
| -2 | Connect failed | Verify MQTT server/port |
| -1 | Disconnected | Device offline |
| 1 | Bad protocol | Update PubSubClient library |
| 2 | Bad client ID | Fix device code |
| 3 | Server unavailable | Check MQTT server status |
| 4 | Bad username/password | Verify credentials |
| 5 | Not authorized | Device not authorized |

## Best Practices

1. **Always call `device.run()` di loop** - Menjaga connection dan process messages
2. **Use meaningful names** - Widget names dan device codes yang deskriptif
3. **Set appropriate intervals** - Balance antara update frequency dan bandwidth
4. **Handle disconnections** - Implement fallback logic saat offline
5. **Monitor memory** - Gunakan `getDeviceStatus()` untuk track free heap
6. **Test callbacks** - Verify callbacks trigger dengan benar

## License

MIT License - Lihat LICENSE file

## Support

Untuk issues dan requests, buat Issue di repository ini.
