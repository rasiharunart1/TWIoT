#ifndef TWSMARTHOME_H
#define TWSMARTHOME_H


#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <functional>
#include <vector>
#include <map>


#define MAX_WIDGETS 20
#define MAX_RELAYS 10
#define MAX_VIRTUAL_PINS 10


struct PinMapping {
  String widgetName;
  int pin;
  String mode;
};

struct Widget {
  String key;
  String name;
  String type;
  String value;
  int pin;
  int displayIndex;
  float minValue;
  float maxValue;
  bool autoSetup;
};


class TWSmarthome{
private:
  const char* wifiSSID;
  const char* wifiPassword;

  String deviceCode;
  String apiBaseUrl;

  WiFiClient espClient;
  PubSubClient mqttClient;


  String mqttServer;
  int mqttPort;
  String mqttUser;
  String mqttPassword;
  int userId;

  unsigned long lastWidgetFetch;
  unsigned long widgetFetchInterval = 5000;
  unsigned long lastSensorPublish;
  unsigned long sensorPublishInterval = 2000;
  unsigned long lastHeartbeat;
  unsigned long heartbeatInterval = 5000;



  Widget widgets[MAX_WIDGETS];
  int widgetCount;

  Widget* getWidgetByName(String name);

  std::map<String, std::function<void(String)>> callbacksByName;
  
  std::map<String, std::function<void(String)>> callbacksByKey;
  std::vector<std::function<void(String)>> callbacksByIndex;


  std::vector<PinMapping> pinMappings;

  int relayPins[MAX_RELAYS];
  bool relayStates[MAX_RELAYS];
  String virtualPins[MAX_VIRTUAL_PINS];

  int i2cAddress;
  bool i2cInitialized;

  bool autoPublishEnabled;

  bool authenticateDevice();
  bool fetchWidgets();
  bool fetchWidgetValues();
  void autoSetupWidgets();
  void processWidgets();
  void readAndPublishSensors();
  void connectMQTT();
  void connectWiFi();
  static void mqttCallbackStatic(char* topic, byte* payload, unsigned int length, void* userData);
  void triggerCallback(String key, String value);
  void triggerCallbackByName(String name, String value);
  void triggerCallbackByIndex(int index, String value);

public:
  TWSmarthome(String apiUrl = "https://diklat.mdpower.io/api/devices");

  void setWiFi(const char* ssid, const char* password);
  void setDeviceCode(String code);
  void setApiBaseUrl(String url);
  void setFetchInterval(unsigned long ms);
  void setPublishInterval(unsigned long ms);
  void setHeartbeatInterval(unsigned long ms);
  void enableAutoPublish(bool enable);


  //callbacks
  void onWidgetChange(String key, std::function<void(String)>callback);
  void onWidgetChange(int index, std::function<void(String)>callback);
  void onWidgetChangeByName(String name, std::function<void(String)>callback);


  void setPinMapping(String name, int pin, String mode);
  void addPinMapping(PinMapping mapping);

  void setRelayPin(int index, int pin);
  void writeRelay(int index, bool state);
  bool readRelay(int index);

  void initI2C(int sda, int scl, int addr);
  void sendI2C(String text);
  String receiveI2C();

  void publishSensor(String key, String value);
  void publishSensor(String key,float value);
  void publishSensor(String key, int value);

  void virtualWrite(int pin, String value);
  void virtualWrite(int pin, float value);
  void virtualWrite(int pin, int value);
  String virtualRead(int pin);


  String getWidgetValue(String key);
  String getWidgetValueByName(String name);
  Widget* getWidget(String key);
  void updateWidget(String key, String value);
  void updateWidget(int index, String value);
  void updateWidgetByName(String name, String value);

  bool isConnected();
  bool isWiFiConnected();
  bool isMQTTConnected();
  int getRSSI();
  unsigned long getUptime();
  String getDeviceStatus();

  void printStatus();
  void printWidgets();

  void begin();
  void run();


};

#endif 