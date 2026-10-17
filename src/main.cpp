/*
 * IWAGUMI CIELO v4.0-S3
 * M5Stack ATOMS3 Lite C124 / ESP32-S3.
 * Luz de fondo Pez Verde BLE ELK-BLEDOB. Chihiros continua independiente.
 * Color RGB, brillo 10/30% y OFF verificados fisicamente desde ATOMS3.
 * POWER_ON incluido en secuencia automatica; ON y 1% lunar aun no verificados.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include "schedule_core.h"
#include "ui.h"

static const char *AP_NAME="Iwagumi-RGB";
static const char *AP_PASS="AcuarioRGB26!";
static const char *WEB_USER="iwagumi";
static const char *WEB_PASS="AcuarioRGB26!";
static const char *BLE_MATCH="BLEDOB";
static const char *MADRID_TZ="CET-1CEST,M3.5.0/2,M10.5.0/3";
static const uint32_t BLE_RETRY=45000, SEND_PERIOD=5000, HEARTBEAT=240000;
static const BLEUUID SERVICE_UUID("0000fff0-0000-1000-8000-00805f9b34fb");
static const BLEUUID WRITE_UUID("0000fff3-0000-1000-8000-00805f9b34fb");
static const uint8_t POWER_ON[]={0x7E,0x07,0x04,0xFF,0x00,0x01,0x02,0x01,0xEF};
static const uint8_t POWER_OFF[]={0x7E,0x07,0x04,0x00,0x00,0x00,0x02,0x01,0xEF};

Preferences preferences;
WebServer web(80);
LightPoint points[MAX_POINTS];
size_t pointCount=DEFAULT_POINT_COUNT;
BLEClient* bleClient=nullptr;
BLEScan* bleScanner=nullptr;
BLERemoteCharacteristic* bleTx=nullptr;
BLEAdvertisedDevice* candidate=nullptr;
uint32_t lastBle=0,lastWifi=0,lastSend=0,lastTick=0,manualUntil=0;
bool powerKnown=false,powerOn=false,manualMode=false,ntpStarted=false;
LightState lastState={0,0,0,0,false},manualState={0,0,0,0,false};
String wifiSsid,wifiPass,bleError="Pendiente";

static bool clockValid() { return time(nullptr)>1780000000; }
static bool connected() { return bleClient && bleClient->isConnected() && bleTx && bleTx->canWriteNoResponse(); }
static String bstr(bool v) {return v?"true":"false";}
static bool allowed() { if(web.authenticate(WEB_USER,WEB_PASS))return true;web.requestAuthentication();return false;}
static uint32_t secOfDay(){
  time_t t=time(nullptr); struct tm local; localtime_r(&t,&local);
  return uint32_t(local.tm_hour)*3600+uint32_t(local.tm_min)*60+local.tm_sec;
}
static String clockText(){
  if(!clockValid())return "SIN HORA";
  time_t t=time(nullptr);struct tm local;localtime_r(&t,&local);
  char buf[32];strftime(buf,sizeof(buf),"%d/%m/%Y %H:%M:%S",&local);return String(buf);
}
static String encodePoints(){
  String s; s.reserve(pointCount*22);
  for(size_t i=0;i<pointCount;i++){
    if(i)s+=';';
    s+=String(points[i].minute)+","+String(points[i].r)+","+String(points[i].g)+","+String(points[i].b)+","+String(points[i].brightness);
  }
  return s;
}
static bool decodePoints(const String& input,LightPoint *output,size_t& count){
  count=0;if(input.length()<14||input.length()>1024)return false;
  int start=0;
  while(start<input.length() && count<MAX_POINTS){
    int end=input.indexOf(';',start); if(end<0)end=input.length();
    String token=input.substring(start,end);
    int min,r,g,b,br;char extra;
    if(sscanf(token.c_str(),"%d,%d,%d,%d,%d%c",&min,&r,&g,&b,&br,&extra)!=5)return false;
    if(min<0||min>1440||r<0||r>255||g<0||g>255||b<0||b>255||br<0||br>100)return false;
    output[count++]={(uint16_t)min,(uint8_t)r,(uint8_t)g,(uint8_t)b,(uint8_t)br};
    start=end+1;
  }
  if(start<input.length())return false;
  return scheduleValid(output,count);
}
static void loadCurve(){
  pointCount=DEFAULT_POINT_COUNT;
  for(size_t i=0;i<pointCount;i++)points[i]=DEFAULT_POINTS[i];
  String saved=preferences.getString("curve31","");
  LightPoint tmp[MAX_POINTS];size_t n=0;
  if(decodePoints(saved,tmp,n)){pointCount=n;for(size_t i=0;i<n;i++)points[i]=tmp[i];}
}

static bool connectBackground(){
  bleTx=nullptr;
  if(bleClient && bleClient->isConnected())bleClient->disconnect();
  if(candidate){delete candidate;candidate=nullptr;}
  Serial.println("[BLE] Buscando BLEDOB...");
  // Misma forma de escaneo y seleccion que funciono en el diagnostico real.
  BLEScanResults results=bleScanner->start(4,false);
  for(int i=0;i<results.getCount();i++){
    BLEAdvertisedDevice d=results.getDevice(i);
    if(!d.haveName())continue;
    String name=String(d.getName().c_str());name.toUpperCase();
    if(name.indexOf(BLE_MATCH)<0)continue;
    candidate=new BLEAdvertisedDevice(d);
    break;
  }
  bleScanner->clearResults();
  if(!candidate){bleError="Pantalla no encontrada. Cierra DuoCo Strip.";return false;}
  if(!bleClient)bleClient=BLEDevice::createClient();
  if(!bleClient){bleError="No se pudo crear cliente Bluetooth";return false;}
  if(!bleClient->connect(candidate)){bleError="No pudo conectarse al fondo";return false;}
  BLERemoteService* service=bleClient->getService(SERVICE_UUID);
  if(!service){bleError="Servicio FFF0 no disponible";bleClient->disconnect();return false;}
  bleTx=service->getCharacteristic(WRITE_UUID);
  if(!bleTx || !bleTx->canWriteNoResponse()){
    bleError="FFF3 no permite escritura";bleClient->disconnect();bleTx=nullptr;return false;
  }
  bleError="OK";powerKnown=false;lastSend=0;lastTick=0;
  Serial.println("[BLE] Enlace FFF0/FFF3 listo.");
  return true;
}
static bool writeFrame(const uint8_t bytes[9]){
  if(!connected())return false;
  // En Arduino-ESP32 core 2.x el método writeValue no devuelve bool.
  bleTx->writeValue(const_cast<uint8_t*>(bytes),9,false);
  delay(25);
  return true;
}
static bool writeColor(const LightState& v){
  uint8_t msg[]={0x7E,0x07,0x05,0x03,v.r,v.g,v.b,0x10,0xEF};
  return writeFrame(msg);
}
static bool writeBrightness(uint8_t pct){
  uint8_t msg[9];fillBrightnessFrame(pct,msg);return writeFrame(msg);
}
static void output(const LightState& target){
  if(!connected())return;
  uint32_t now=millis();
  bool heartbeat=now-lastSend>HEARTBEAT;
  if(!target.on){
    if(!powerKnown || powerOn || heartbeat){
      if(!writeFrame(POWER_OFF))return;
      powerKnown=true;powerOn=false;lastSend=now;
    }
    lastState={0,0,0,0,false};
    return;
  }
  if(!powerKnown || !powerOn){
    // Antes probamos que color y brillo NO encienden una pantalla apagada.
    // Encender primero, despues fijar brillo y color por separado.
    if(!writeFrame(POWER_ON))return;
    delay(100);
    if(!writeBrightness(target.brightness))return;
    delay(100);
    if(!writeColor(target))return;
    powerKnown=true;powerOn=true;lastState=target;lastSend=now;return;
  }
  bool colorChanged=heartbeat||target.r!=lastState.r||target.g!=lastState.g||target.b!=lastState.b;
  bool brightChanged=heartbeat||target.brightness!=lastState.brightness;
  if(!colorChanged && !brightChanged)return;
  bool dimming=target.brightness<lastState.brightness;
  if(brightChanged && dimming)if(!writeBrightness(target.brightness))return;
  if(colorChanged)if(!writeColor(target))return;
  if(brightChanged && !dimming)if(!writeBrightness(target.brightness))return;
  lastState=target;lastSend=now;
}
static void root(){if(!allowed())return;web.send_P(200,"text/html; charset=utf-8",UI_HTML);}
static void status(){
  if(!allowed())return;
  bool w=WiFi.status()==WL_CONNECTED;
  String s="{";
  s+="\"ble\":"+bstr(connected())+",\"clockValid\":"+bstr(clockValid());
  s+=",\"clock\":\""+clockText()+"\"";
  s+=",\"wifi\":"+bstr(w)+",\"ip\":\""+(w?WiFi.localIP().toString():WiFi.softAPIP().toString())+"\"";
  s+=",\"manual\":"+bstr(manualMode)+",\"power\":"+bstr(powerOn);
  s+=",\"bleError\":\""+bleError+"\"";
  s+=",\"rgb\":["+String(lastState.r)+","+String(lastState.g)+","+String(lastState.b)+"]";
  s+=",\"brightness\":"+String(lastState.brightness);
  s+=",\"points\":\""+encodePoints()+"\"}";
  web.send(200,"application/json; charset=utf-8",s);
}
static void save(){
  if(!allowed())return;
  LightPoint tmp[MAX_POINTS];size_t n=0;
  if(!web.hasArg("points")||!decodePoints(web.arg("points"),tmp,n)){
    web.send(400,"text/plain; charset=utf-8","Curva invalida: comprueba horas, orden y apagado 24:00.");return;
  }
  pointCount=n;for(size_t i=0;i<n;i++)points[i]=tmp[i];
  preferences.putString("curve31",encodePoints());
  lastTick=0;web.send(200,"text/plain; charset=utf-8","Curva guardada en el ATOMS3 Lite.");
}
static void restore(){
  if(!allowed())return;
  preferences.remove("curve31");loadCurve();lastTick=0;
  web.send(200,"text/plain; charset=utf-8","Restaurada la curva de fabrica del proyecto.");
}
static void manual(){
  if(!allowed())return;
  if(web.arg("mode")=="auto"){
    manualMode=false;lastTick=0;
    web.send(200,"text/plain","Modo automatico restaurado.");return;
  }
  if(!clockValid()||web.arg("confirm")!="daytime"||
      secOfDay()<uint32_t(points[0].minute)*60||secOfDay()>=23UL*3600){
    web.send(403,"text/plain","Prueba manual permitida solamente de 14:30 a 23:00, con hora valida.");return;
  }
  if(!web.hasArg("r")||!web.hasArg("g")||!web.hasArg("b")||!web.hasArg("bright")){
    web.send(400,"text/plain","Faltan parametros");return;
  }
  int r=web.arg("r").toInt(),g=web.arg("g").toInt(),b=web.arg("b").toInt(),br=web.arg("bright").toInt();
  if(r<0||r>255||g<0||g>255||b<0||b>255||br<0||br>100){
    web.send(400,"text/plain","Valores fuera del intervalo");return;
  }
  manualState={(uint8_t)r,(uint8_t)g,(uint8_t)b,(uint8_t)br,br>0&&(r+g+b)>0};
  manualMode=true;manualUntil=millis()+30000;lastTick=0;
  web.send(200,"text/plain","Prueba de 30 segundos iniciada.");
}
static void setWifi(){
  if(!allowed())return;
  String ssid=web.arg("ssid"),pass=web.arg("password");
  if(ssid.length()<1||ssid.length()>32||pass.length()>64){
    web.send(400,"text/plain","Wi-Fi invalida");return;
  }
  preferences.putString("wifiSsid",ssid);preferences.putString("wifiPass",pass);
  web.send(200,"text/plain","Wi-Fi guardada, reiniciando...");
  delay(400);ESP.restart();
}
static void clockSync(){
  if(!allowed())return;
  uint32_t epoch=strtoul(web.arg("epoch").c_str(),nullptr,10);
  if(epoch<1780000000UL){web.send(400,"text/plain","Fecha no valida");return;}
  struct timeval tv;tv.tv_sec=epoch;tv.tv_usec=0;
  settimeofday(&tv,nullptr);
  web.send(200,"text/plain","Hora sincronizada.");
}
static void serverSetup(){
  web.on("/",HTTP_GET,root);
  web.on("/api/status",HTTP_GET,status);
  web.on("/api/save",HTTP_POST,save);
  web.on("/api/reset",HTTP_POST,restore);
  web.on("/api/manual",HTTP_POST,manual);
  web.on("/api/wifi",HTTP_POST,setWifi);
  web.on("/api/clock",HTTP_POST,clockSync);
  web.onNotFound([](){if(!allowed())return;web.send(404,"text/plain","Pagina no encontrada");});
  web.begin();
}
void setup(){
  Serial.begin(115200);delay(300);
  Serial.println("IWAGUMI CIELO v4.0-S3 DIO80");
  preferences.begin("iwagumi-rgb",false);
  loadCurve();
  wifiSsid=preferences.getString("wifiSsid","");
  wifiPass=preferences.getString("wifiPass","");
  WiFi.mode(WIFI_AP_STA);WiFi.setSleep(false);
  WiFi.softAP(AP_NAME,AP_PASS);
  if(wifiSsid.length()){WiFi.begin(wifiSsid.c_str(),wifiPass.c_str());lastWifi=millis();}
  setenv("TZ",MADRID_TZ,1);tzset();
  serverSetup();
  BLEDevice::init("Iwagumi-ATOMS3");
  bleScanner=BLEDevice::getScan();
  bleScanner->setActiveScan(true);
  bleScanner->setInterval(100);bleScanner->setWindow(80);
  lastBle=millis()-BLE_RETRY;
  Serial.println("AP Iwagumi-RGB y panel 192.168.4.1 preparados");
}
void loop(){
  web.handleClient();
  uint32_t now=millis();
  if(WiFi.status()==WL_CONNECTED&&!ntpStarted){
    configTzTime(MADRID_TZ,"pool.ntp.org","time.google.com","es.pool.ntp.org");
    ntpStarted=true;
  }
  if(WiFi.status()!=WL_CONNECTED && wifiSsid.length() && now-lastWifi>30000){
    WiFi.reconnect();lastWifi=now;
  }
  if(!connected() && now-lastBle>=BLE_RETRY){
    lastBle=now;connectBackground();lastTick=0;
  }
  if(manualMode && int32_t(now-manualUntil)>=0){manualMode=false;lastTick=0;}
  uint32_t cycle=(clockValid() && secOfDay()>=23*3600+59*60)?500:SEND_PERIOD;
  if(!lastTick||now-lastTick>=cycle){
    lastTick=now;
    // Sin reloj, no alterar la luz: esperar sincronizacion del telefono o NTP.
    // Asi no apagamos accidentalmente el acuario tras un corte de corriente.
    if(manualMode)output(manualState);
    else if(clockValid())output(evaluateSchedule(points,pointCount,secOfDay()));
  }
  delay(5);
}