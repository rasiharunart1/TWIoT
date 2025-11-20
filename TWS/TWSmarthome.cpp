// #include "esp32-hal-gpio.h"
#include "TWSmarthome.h"

TWSmarthome::TWSmarthome(String apiUrl) : apiBaseUrl(apiUrl), widgetCount(0), i2cInitialized(false), autoPublishEnabled(false), wifiSSID(nullptr), wifiPassword(nullptr), deviceCode(""){


  mqttClient.setClient(espClient);
  mqttClient.setBufferSize(512);
  lastWidgetFetch =0;
  lastSensorPublish = 0;
  lastHeartbeat = 0;

  for (int i =0; i<MAX_RELAYS; i++){
    relayPins[i]=-1;
    relayStates[i]=false;
  }
  for (int i =0; i<MAX_VIRTUAL_PINS;i++){
    virtualPins[i]="";
    
  }
  i2cAddress =0x08;
}


void TWSmarthome::setWiFi(const char* ssid, const char* password){
  this->wifiSSID = ssid;
  this->wifiPassword = password;
}

void TWSmarthome::setDeviceCode(String code){
  this->deviceCode = code;
}
void TWSmarthome::setApiBaseUrl(String url){
  this->apiBaseUrl= url;
}
void TWSmarthome::setFetchInterval(unsigned long ms){
  this->widgetFetchInterval = ms;
}

void TWSmarthome::setPublishInterval(unsigned long ms){
  this->sensorPublishInterval = ms;
}

void TWSmarthome::setHeartbeatInterval(unsigned long ms){
  this->heartbeatInterval = ms;
}

void TWSmarthome::enableAutoPublish(bool enable){
  this->autoPublishEnabled = enable;
}



void TWSmarthome::onWidgetChange(String key, std::function<void(String)>callback){
  callbacksByKey[key]=callback;
}
void TWSmarthome::onWidgetChange(int index, std::function<void(String)>callback){
    if(index>=0 &&index <MAX_WIDGETS){
      if(callbacksByIndex.size()<=(size_t)index){
        callbacksByIndex.resize(index+1);
      }
      callbacksByIndex[index]=callback;
    }
}

void TWSmarthome::onWidgetChangeByName(String name, std::function<void(String)>callback){
  callbacksByName[name] = callback;
}

void TWSmarthome::setPinMapping(String name, int pin, String mode){
  PinMapping mapping = {name, pin, mode};
  pinMappings.push_back(mapping);
}

void TWSmarthome::addPinMapping(PinMapping mapping){
  pinMappings.push_back(mapping);
}

void TWSmarthome::setRelayPin(int index, int pin){
  if(index >=0 && index <MAX_RELAYS){
    relayPins[index] = pin;
    pinMode(pin, OUTPUT);
  }
}


void TWSmarthome::writeRelay(int index, bool state){
  if(index >=0 && index <MAX_RELAYS && relayPins[index]!=1){
    digitalWrite(relayPins[index],state ? HIGH:LOW);
    relayStates[index] = state;
  }
}


bool TWSmarthome::readRelay(int index){
  if(index >=0 && index <MAX_RELAYS){
    return relayStates[index];
  }
  return false;
}



void TWSmarthome::initI2C(int sda, int scl, int addr){
  Wire.begin(sda, scl);
  i2cAddress = addr;
  i2cInitialized = true;
}

void TWSmarthome::sendI2C(String text){
  if(i2cInitialized){
    Wire.beginTransmission(i2cAddress);
    Wire.write(text.c_str());
    Wire.endTransmission();
  }

}

String TWSmarthome::receiveI2C(){
  if(i2cInitialized){
    Wire.requestFrom(i2cAddress, 32);
    String data="";
    while(Wire.available()){
      char c = Wire.read();
      data +=c;
    }
    return data;
  }
  return "";
}

void TWSmarthome::publishSensor(String key, String value){
  if(mqttClient.connected()){
    String topic = "users/"+String(userId)+"/devices/"+String(deviceCode)+"/widget/"+key;
    mqttClient.publish(topic.c_str(), value.c_str());
  }
}

void TWSmarthome::publishSensor(String key, float value){
  publishSensor(key, String(value,2));
}
void TWSmarthome::publishSensor(String key, int value){
  publishSensor(key, String(value));
}


void TWSmarthome::virtualWrite(int pin, String value){
  if(pin>=0 && pin < MAX_VIRTUAL_PINS){
    virtualPins[pin]=value;
  }
}


void TWSmarthome::virtualWrite(int pin, float value){
  virtualWrite(pin, String(value,2));
}
void TWSmarthome::virtualWrite(int pin, int value){
  virtualWrite(pin, String(value));
}



String TWSmarthome::virtualRead(int pin){
  if(pin >=0 && pin <MAX_VIRTUAL_PINS){
    return virtualPins[pin];
  }
  return "";
}


String TWSmarthome::getWidgetValue(String key){
  for (int i =0; i<widgetCount; i++){
    if(widgets[i].key ==key){
      return widgets[i].value;
    }
  }
  return "";
}


String TWSmarthome::getWidgetValueByName(String name){
  for (int i=0; i<widgetCount; i++){
    if(widgets[i].name == name){
      return widgets[i].value;
    }
  }
  return "";
}


Widget* TWSmarthome::getWidget(String key){
  for (int i =0; i<widgetCount; i++){
    if(widgets[i].key ==key){
      return &widgets[i];
    }
  }
  return nullptr;
}



void TWSmarthome::updateWidget(String key, String value){
  for (int i =0; i<widgetCount; i++){
    if(widgets[i].key ==key){
      widgets[i].value = value;
      triggerCallback(key, value);
      triggerCallbackByName(widgets[i].name, value);
      triggerCallbackByIndex(i, value);
      processWidgets();

      publishSensor(key, value);
      break;
    }
  }
}

void TWSmarthome::updateWidget(int index, String value){
  if (index >= 0 && index < widgetCount) {
    widgets[index].value = value;
    triggerCallback(widgets[index].key, value);
    triggerCallbackByName(widgets[index].name, value);
    triggerCallbackByIndex(index, value);

    processWidgets();
    publishSensor(widgets[index].key, value);
  }
}

void TWSmarthome::updateWidgetByName(String name, String value){
  Widget* widget = getWidgetByName(name);
  if(widget){
    updateWidget(widget->key, value);
  }
}


bool TWSmarthome::isConnected(){
  return isWiFiConnected() && isMQTTConnected();
}

bool TWSmarthome::isWiFiConnected(){
  return WiFi.status()==WL_CONNECTED;
}

bool TWSmarthome::isMQTTConnected(){
  return mqttClient.connected();
}

int TWSmarthome::getRSSI(){
  return WiFi.RSSI();
}

unsigned long TWSmarthome::getUptime(){
  return millis()/1000;
}

String TWSmarthome::getDeviceStatus(){
  JsonDocument doc;
  doc["wifi_connected"] = isWiFiConnected();
  doc["mqtt_connected"] = isMQTTConnected();
  doc["rssi"] = getRSSI();
  doc["uptime"] = getUptime();
  doc["free_heap"] = ESP.getFreeHeap();
  String status;
  serializeJson(doc, status);
  return status;
}

void TWSmarthome::printStatus(){
   Serial.println("=== WithinkDevice Status ===");
    Serial.printf("WiFi: %s\n", isWiFiConnected() ? "Connected" : "Disconnected");
    Serial.printf("MQTT: %s\n", isMQTTConnected() ? "Connected" : "Disconnected");
    Serial.printf("RSSI: %d dBm\n", getRSSI());
    Serial.printf("Uptime: %lu s\n", getUptime());
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
    Serial.println("============================");
}


void TWSmarthome::printWidgets(){
  Serial.println("=== Widgets ===");
    for (int i = 0; i < widgetCount; i++) {
        Serial.printf("Key: %s, Name: %s, Value: %s, Pin: %d\n",
                      widgets[i].key.c_str(), widgets[i].name.c_str(),
                      widgets[i].value.c_str(), widgets[i].pin);
    }
    Serial.println("===============");
}


void TWSmarthome::triggerCallback(String key, String value){
  if(callbacksByKey.count(key)){
    callbacksByKey[key](value);
  }
}

void TWSmarthome::triggerCallbackByName(String name, String value){
  if(callbacksByName.count(name)){
    callbacksByName[name](value);
  }
}

void TWSmarthome::triggerCallbackByIndex(int index, String value){
  if(index >= 0 && index< (int)callbacksByIndex.size()){
    if(callbacksByIndex[index]){
      callbacksByIndex[index](value);
    }
  }
}

void TWSmarthome::begin(){
  Serial.begin(115200);
  delay(1000);
  Serial.println("initializing TWSmarthome device...");
  connectWiFi();
  if(!authenticateDevice()){
    Serial.println("Authentication failed");
    delay(9000);
    ESP.restart();
  }
  mqttClient.setServer(mqttServer.c_str(), mqttPort);
  mqttClient.setCallback([this](char* t, byte* p, unsigned int l){this->mqttCallbackStatic(t, p, l, this);});
  if(fetchWidgets()){
    autoSetupWidgets();
  }
  connectMQTT();
}


void TWSmarthome::run(){
  if(!isWiFiConnected()){
    connectWiFi();
  }
  if(!isMQTTConnected()){
    connectMQTT();
  }
  mqttClient.loop();

  if(millis() - lastWidgetFetch >= widgetFetchInterval){
    fetchWidgetValues();
    lastWidgetFetch = millis();
  }
  if(autoPublishEnabled && millis() - lastSensorPublish >= sensorPublishInterval){
    readAndPublishSensors();
    lastSensorPublish = millis();
  }
}


void TWSmarthome::connectWiFi(){
  if(!wifiSSID || !wifiPassword){
    Serial.println("Wifi Credential not Set ! call setWiFi() first!");
    return;
  }

  Serial.print("Connecting to WiFi ....");
  Serial.println(wifiSSID);
  WiFi.begin(wifiSSID, wifiPassword);
  int attempts =0;
  while(WiFi.status() != WL_CONNECTED && attempts <30){
    delay(500);
    Serial.print("'");
    attempts++;
  }
  if(WiFi.status() == WL_CONNECTED){
    Serial.println("\nWifi Connected ");
    Serial.print("IP : ");
    Serial.println(WiFi.localIP());

  }
  else{
    Serial.println("WiFi failed to connect");
  }
}


bool TWSmarthome::authenticateDevice(){
  if(!isWiFiConnected()){
    Serial.println("WiFi not Connected");
    return false;
  }
  if(deviceCode.length() == 0){
    Serial.println("DeviceCode not set");
    return false;
  }


  HTTPClient http;
  String url = apiBaseUrl + "/auth";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  JsonDocument doc;
  doc["device_code"]=deviceCode;
  String payload;
  serializeJson(doc, payload);
  Serial.printf("  Payload: %s\n", payload.c_str());

  int httpCode = http.POST(payload);
  Serial.printf("  HTTP response Code : %d\n", httpCode);

  if(httpCode ==200){
    String response = http.getString();
    Serial.printf("  Response : %s\n", response.c_str());
    JsonDocument responseDoc;
    DeserializationError error = deserializeJson(responseDoc, response);

    if (!error && responseDoc["success"]) {
            userId = responseDoc["device"]["user_id"];
            mqttServer = responseDoc["mqtt"]["host"].as<String>();
            mqttPort = responseDoc["mqtt"]["port"] | 1883;
            mqttUser = responseDoc["mqtt"]["username"].as<String>();
            mqttPassword = responseDoc["mqtt"]["password"].as<String>();
          
          Serial.println("Authentication Successful");
          http.end();
          return true;
    }
    else{
      Serial.println("Json Parsing failed");
      if(error){
        Serial.printf(" json error : %s\n", error.c_str());
      }
    }

  }else{
    Serial.printf("HTTP request failed %s\n", httpCode);
    if(httpCode >0){
      Serial.printf(" response : %s\n", http.getString().c_str());
    }
  }
  http.end();
  return false;
}


bool TWSmarthome::fetchWidgets(){
  if(!isWiFiConnected())return false;
  HTTPClient http;
  String url = apiBaseUrl + "/"+deviceCode+"/widgets";
  http.begin(url);
  http.addHeader("Accept", "application/json");
  int httpCode = http.GET();
  if(httpCode == 200){
    String payload = http.getString();
    JsonDocument doc;
    if(!deserializeJson(doc, payload) && doc["success"]){
      JsonObject widgetsData = doc["widgets"];
      widgetCount = 0;
      for(JsonPair kv : widgetsData){
        if(widgetCount >= MAX_WIDGETS)break;
        String widgetKey = kv.key().c_str();
                JsonObject widget = kv.value();
                widgets[widgetCount].key = widgetKey;
                widgets[widgetCount].name = widget["name"].as<String>();
                widgets[widgetCount].type = widget["type"].as<String>();
                widgets[widgetCount].value = widget["value"].as<String>();
                widgets[widgetCount].displayIndex = widget["order"] | widgetCount;
                widgets[widgetCount].minValue = widget["min"] | 0;
                widgets[widgetCount].maxValue = widget["max"] | 100;
                widgets[widgetCount].pin = -1;
                widgets[widgetCount].autoSetup = false;
                widgetCount++;

      }
      http.end();
      return true;
    }

  }
  http.end();
  return false;
}


bool TWSmarthome::fetchWidgetValues(){
  if(!isWiFiConnected()) return false;
  HTTPClient http;
  String url = apiBaseUrl +"/"+deviceCode+"/widgets";
  http.begin(url);
  http.addHeader("Accept", "application/json");
  int httpCode = http.GET();
  if(httpCode == 200){
    String payload = http.getString();
    JsonDocument doc; 
    if(!deserializeJson(doc, payload) && doc["success"]){
      JsonObject widgetsData = doc["widgets"];
      for(JsonPair kv : widgetsData){
        String widgetKey = kv.key().c_str();
        JsonObject widget = kv.value();
        String newValue = widget["value"].as<String>();
        for (int i =0; i<widgetCount; i++){
          if(widgets[i].key ==widgetKey){
            widgets[i].value = newValue;
            break;
          }
        }
      }
      http.end();
      return true;
    }
  }
  http.end();
  return false;
}



void TWSmarthome::autoSetupWidgets(){
  for(auto& mapping : pinMappings){
    for(int i =0; i<widgetCount; i++){
      if(widgets[i].name == mapping.widgetName){
        widgets[i].pin = mapping.pin;
        widgets[i].autoSetup = true;
        if(mapping.mode == "OUTPUT"){
          pinMode(mapping.pin, OUTPUT);
        }else if(mapping.mode == "INPUT"){
          pinMode(mapping.pin, INPUT);
        }else if(mapping.mode == "INPUT_PULLUP"){
          pinMode(mapping.pin, INPUT_PULLUP);
        }
        break;
      }
    }
  }
}


void TWSmarthome::processWidgets(){
  for(int i=0; i<widgetCount; i++){
    Widget &w = widgets[i];
    if(w.pin >=0){
      if(w.type =="toggle"){
        bool state = (w.value =="1"|| w.value == "true");
        digitalWrite(w.pin, state ? HIGH:LOW);
      }
      else if(w.type == "slider"){
        int pwmValue = map(w.value.toInt(), (int)w.minValue,(int)w.maxValue, 0, 255);
        analogWrite(w.pin, pwmValue);
      }
    }
  }
}

void TWSmarthome::readAndPublishSensors(){
  if(!isMQTTConnected())return;
  for(int i = 0; i<widgetCount; i++){
    Widget &w = widgets[i];
    if(w.type == "gauge"|| w.type == "sensor"){
      int rawValue = analogRead(w.pin);
      publishSensor(w.key, rawValue);
    }
  }
}


void TWSmarthome::connectMQTT() {
  if(isMQTTConnected()){
    Serial.println("Mqtt ready");
    return;
  }
  if(mqttServer.length() == 0){
    Serial.println("MQTT server not set");
    return;
  }

  String clientId = "ESP32-"+deviceCode+"-"+String(millis());
  Serial.printf(" Client ID: %s\n", clientId.c_str());

  bool connected = mqttClient.connect(clientId.c_str(), mqttUser.c_str(), mqttPassword.c_str());

  if(connected){
    Serial.println("MQTT connected");
    String widgetTopic ="users/"+String(userId)+"/devices/"+String(deviceCode)+"/widget/#";
    bool subscribed = mqttClient.subscribe(widgetTopic.c_str());

    Serial.printf("Subscribed to : %s", widgetTopic.c_str());
    Serial.println(subscribed ? "Success":"failed");

  }else{
    int state = mqttClient.state();
    Serial.printf("Mqtt connection failed, rc=%d\n", state);
    switch(state) {
            case -4:
                Serial.println("   ERROR: Connection timeout");
                break;
            case -3:
                Serial.println("   ERROR: Connection lost");
                break;
            case -2:
                Serial.println("   ERROR: Connect failed (network issue or wrong server/port)");
                Serial.println("   CHECK: Is Mosquitto running? Is port 1883 open?");
                Serial.println("   CHECK: Can ESP32 reach the server?");
                break;
            case -1:
                Serial.println("   ERROR: Disconnected");
                break;
            case 1:
                Serial.println("   ERROR: Bad protocol");
                break;
            case 2:
                Serial.println("   ERROR: Bad client ID");
                break;
            case 3:
                Serial.println("   ERROR: Server unavailable");
                break;
            case 4:
                Serial.println("   ERROR: Bad username or password");
                break;
            case 5:
                Serial.println("   ERROR: Not authorized");
                break;
            default:
                Serial.printf("   ERROR: Unknown error code %d\n", state);
        
        // Serial.println(" Trying to ping MQTT Server ..");
        // HTTPClient.http;
        // String pingUrl= "https://"+mqttServer+":"
    }
  }
}

void TWSmarthome::mqttCallbackStatic(char* topic, byte* payload, unsigned int length, void* userData){
  TWSmarthome* device = (TWSmarthome*)userData;
  String message;
  for(unsigned int i=0; i<length;i++) message+= (char)payload[i];
  String topicStr = String(topic);
  int lastSlash = topicStr.lastIndexOf('/');
  if(lastSlash>0){
    String widgetName = topicStr.substring(lastSlash+1);
    for(int i=0; i<device->widgetCount; i++){
      if(device->widgets[i].name==widgetName){
        device->widgets[i].value =message;
        device->triggerCallback(device->widgets[i].key, message);
        device->triggerCallbackByName(widgetName, message);
        device->triggerCallbackByIndex(i, message);
        device->processWidgets();
        break;
      }
    }
  }
}