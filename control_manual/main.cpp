/*
 IWAGUMI CIELO - Diagnostico COLOR y BRILLO por separado, siempre voluntario
 ATOMS3 Lite C124 - BLUETOOTH ELK-BLEDOB.
 NO ENVIA NADA AL ARRANCAR. SOLO comando tras pulsar boton web.
 Rojo puro RGB 255,0,0 solo-color; brillo 10 y 30 por separado.
 OFF: bytes comprobados previamente con nRF Connect.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include <esp32-hal-rgb-led.h>

static const char *AP_NAME="Iwagumi-Control-Test";
static const char *AP_PASSWORD="SoloPrueba26!";
static const BLEUUID UUID_SERVICE("0000fff0-0000-1000-8000-00805f9b34fb");
static const BLEUUID UUID_WRITE("0000fff3-0000-1000-8000-00805f9b34fb");
static const uint8_t BRIGHTNESS_10[9]={0x7E,0x04,0x01,0x0A,0x01,0xFF,0x02,0x01,0xEF};
static const uint8_t RED_FULL[9]={0x7E,0x07,0x05,0x03,0xFF,0x00,0x00,0x10,0xEF};
static const uint8_t BRIGHTNESS_30[9]={0x7E,0x04,0x01,0x1E,0x01,0xFF,0x02,0x01,0xEF};
static const uint8_t POWER_OFF[9]={0x7E,0x07,0x04,0x00,0x00,0x00,0x02,0x01,0xEF};

WebServer web(80);
BLEScan *scanner=nullptr;
BLEClient *client=nullptr;
String statusText="Preparado. Ninguna orden enviada.";
String lastDevice="-";
int lastSignal=0;
bool busy=false;
uint32_t commandCount=0;
enum Op {CHECK,RED,BR30,BR10,OFF};

void led(uint8_t r,uint8_t g,uint8_t b){neopixelWrite(35,r,g,b);}
String esc(String s){s.replace("&","&amp;");s.replace("<","&lt;");s.replace(">","&gt;");s.replace("\"","&quot;");return s;}
String page(){
 String s="<html><head><meta name='viewport' content='width=device-width,initial-scale=1'><meta charset='UTF-8'>";
 s+="<style>body{background:#101923;color:#f8f8fa;font:18px -apple-system,Arial,sans-serif;margin:26px;line-height:1.5}button{padding:18px;margin:8px 0;border:0;border-radius:12px;background:#83dbb3;color:#08191c;font-size:18px;width:100%;font-weight:600}button.red{background:#ffbdb8}button.off{background:#c9cbd3}small{color:#bdc5cc}</style></head><body>";
 s+="<h2>IWAGUMI - Color y brillo separados (v2)</h2>";
 s+="<p>Estado: <strong>"+esc(statusText)+"</strong></p>";
 s+="<p>Dispositivo: "+esc(lastDevice)+" (ultima senal "+String(lastSignal)+" dBm)</p>";
 s+="<p>Ordenes de luz solicitadas: "+String(commandCount)+"</p>";
 s+="<form method='POST' action='/check'><button type='submit'>1. Comprobar conexion (sin cambiar luz)</button></form>";
 s+="<form method='POST' action='/red'><button class='red' type='submit'>2. SOLO ROJO (sin cambiar brillo)</button></form>";
 s+="<form method='POST' action='/br30'><button type='submit'>3. SOLO BRILLO 30% (sin cambiar color)</button></form>";
 s+="<form method='POST' action='/br10'><button type='submit'>4. SOLO BRILLO 10% (sin cambiar color)</button></form>";
 s+="<form method='POST' action='/off'><button class='off' type='submit'>Apagar fondo (solo si quieres)</button></form>";
 s+="<small>Al encender el dispositivo NO se envian ordenes. Solo al pulsar un boton. Esta version NO restaura el color anterior. Para recuperarlo, abre DuoCo Strip cuando termine la prueba.</small>";
 s+="</body></html>";return s;
}
bool connectAndTest(Op op){
 busy=true;
 statusText="Buscando ELK-BLEDOB...";
 led(0,5,12);
 if(!scanner){statusText="Bluetooth no inicializado";busy=false;return false;}
 BLEScanResults results=scanner->start(4,false);
 bool located=false;
 BLEAdvertisedDevice target;
 for(int i=0;i<results.getCount();i++){
   BLEAdvertisedDevice d=results.getDevice(i);
   if(!d.haveName())continue;
   String name=String(d.getName().c_str());String up=name;up.toUpperCase();
   if(up.indexOf("BLEDOB")<0)continue;
   target=d;lastDevice=name;lastSignal=d.getRSSI();located=true;break;
 }
 scanner->clearResults();
 if(!located){statusText="No detectada. Acerca ATOM al controlador y cierra DuoCo Strip.";led(14,0,4);busy=false;return false;}
 statusText="Encontrada. Comprobando enlace...";
 if(!client)client=BLEDevice::createClient();
 if(!client || !client->connect(&target)){
   statusText="Encontrada, pero no se pudo conectar.";led(14,0,4);busy=false;return false;
 }
 BLERemoteService *svc=client->getService(UUID_SERVICE);
 BLERemoteCharacteristic *ch=svc?svc->getCharacteristic(UUID_WRITE):nullptr;
 if(!ch || !ch->canWriteNoResponse()){
   statusText="Se conecto, pero la caracteristica FFF3 no permite escritura.";
   client->disconnect();led(12,5,0);busy=false;return false;
 }
 if(op==CHECK){
   statusText="Conexion FFF0/FFF3 verificada. No se ha enviado ninguna orden.";
 }else{
   if(op==RED){
      ch->writeValue(const_cast<uint8_t *>(RED_FULL),9,false);
      statusText="Enviado SOLO COLOR ROJO RGB(255,0,0). No se ha cambiado el brillo.";
   }else if(op==BR30){
      ch->writeValue(const_cast<uint8_t *>(BRIGHTNESS_30),9,false);
      statusText="Enviado SOLO BRILLO 30%. No se ha cambiado el color.";
   }else if(op==BR10){
      ch->writeValue(const_cast<uint8_t *>(BRIGHTNESS_10),9,false);
      statusText="Enviado SOLO BRILLO 10%. No se ha cambiado el color.";
   }else{
      ch->writeValue(const_cast<uint8_t *>(POWER_OFF),9,false);
      statusText="Enviada orden APAGAR. Comprueba si la luz se ha apagado.";
   }
   commandCount++;
   delay(150);
 }
 client->disconnect();led(0,14,0);
 busy=false;return true;
}
void setup(){
  Serial.begin(115200);delay(300);led(20,0,0);
  WiFi.mode(WIFI_AP);WiFi.setSleep(false);
  if(!WiFi.softAP(AP_NAME,AP_PASSWORD,1,0,1)){statusText="Fallo creando Wi-Fi";led(15,3,0);return;}
  web.on("/",HTTP_GET,[](){web.send(200,"text/html; charset=utf-8",page());});
  web.on("/check",HTTP_POST,[](){if(!busy)connectAndTest(CHECK);web.sendHeader("Location","/",true);web.send(303,"text/plain","");});
  web.on("/red",HTTP_POST,[](){if(!busy)connectAndTest(RED);web.sendHeader("Location","/",true);web.send(303,"text/plain","");});
  web.on("/br30",HTTP_POST,[](){if(!busy)connectAndTest(BR30);web.sendHeader("Location","/",true);web.send(303,"text/plain","");});
  web.on("/br10",HTTP_POST,[](){if(!busy)connectAndTest(BR10);web.sendHeader("Location","/",true);web.send(303,"text/plain","");});
  web.on("/off",HTTP_POST,[](){if(!busy)connectAndTest(OFF);web.sendHeader("Location","/",true);web.send(303,"text/plain","");});
  web.begin();
  BLEDevice::init("IWAGUMI-MANUAL-TEST");
  scanner=BLEDevice::getScan();
  scanner->setActiveScan(true);scanner->setInterval(100);scanner->setWindow(75);
  led(0,12,8);
  Serial.println("IWAGUMI manual only: http://192.168.4.1");
}
void loop(){web.handleClient();delay(10);}
