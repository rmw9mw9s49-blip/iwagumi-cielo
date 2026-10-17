// IWAGUMI DIAGNOSTICO BLE C124 - SOLO BUSQUEDA, NO CONTROLA LUCES
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <esp32-hal-rgb-led.h>

static const int LED_PIN=35;
static const char *AP_SSID="Iwagumi-BLE-Test";
static const char *AP_PASSWORD="SoloPrueba26!";
static const char *TARGET="BLEDOB";
WebServer server(80);
BLEScan *scanner=nullptr;
bool wifiOk=false, scanning=false, found=false;
unsigned long lastScan=0;
int seen=0;
String lastError="Sin explorar";
String visibleNames="Aun no hay resultados";
int deviceCount=0, unnamedCount=0;
String matchedName="";

void led(uint8_t r,uint8_t g,uint8_t b){neopixelWrite(LED_PIN,r,g,b);}
String html(){
  String s="<html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  s+="<meta charset='UTF-8'><meta http-equiv='refresh' content='8'>";
  s+="<title>IWAGUMI - Diagnostico Bluetooth</title>";
  s+="<style>body{background:#101923;color:#fff;font:18px -apple-system,Arial,sans-serif;margin:28px;line-height:1.5}strong{color:#7ee3bb}small{color:#aab}</style></head><body>";
  s+="<h2>IWAGUMI - Prueba Bluetooth</h2>";
  s+="<p>Wi-Fi local: <strong>"+String(wifiOk?"conectado":"fallo")+"</strong></p>";
  s+="<p>Objetivo: <strong>nombre que contenga BLEDOB</strong></p>";
  s+="<p>Estado: <strong>"+String(scanning?"Buscando...":found?"Pantalla encontrada":"Pantalla no encontrada")+"</strong></p>";
  s+="<p>Exploraciones: "+String(seen)+"</p>";
  s+="<p>Detalle: "+lastError+"</p>";
  if(found)s+="<p>Nombre detectado: <strong>"+matchedName+"</strong></p>";
  s+="<p>Dispositivos recibidos en el ultimo barrido: "+String(deviceCount)+" (sin nombre: "+String(unnamedCount)+")</p>";
  s+="<h3>Nombres Bluetooth detectados</h3><p>"+visibleNames+"</p>";
  s+="<small>Esta prueba solo escucha anuncios Bluetooth. NO conecta ni manda comandos a la pantalla. Actualiza cada 8 segundos.</small>";
  s+="</body></html>";
  return s;
}
void setup(){
  Serial.begin(115200); delay(300);
  led(30,0,0);
  WiFi.mode(WIFI_AP);WiFi.setSleep(false);
  wifiOk=WiFi.softAP(AP_SSID,AP_PASSWORD,1,0,1);
  server.on("/",HTTP_GET,[](){server.send(200,"text/html; charset=utf-8",html());});
  server.on("/status",HTTP_GET,[](){
    server.send(200,"application/json",String("{\"wifi\":")+(wifiOk?"true":"false")+",\"found\":"+(found?"true":"false")+",\"scanning\":"+(scanning?"true":"false")+",\"scans\":"+String(seen)+"}");
  });
  server.begin();
  if(!wifiOk){led(20,8,0);return;}
  led(0,15,0);
  BLEDevice::init("IWAGUMI-SCAN-ONLY");
  scanner=BLEDevice::getScan();
  scanner->setActiveScan(true);
  scanner->setInterval(100);
  scanner->setWindow(75);
  lastScan=millis();
  Serial.println("IWAGUMI SCAN ONLY: http://192.168.4.1");
}
void loop(){
  server.handleClient();
  if(scanner && !scanning && millis()-lastScan>12000){
    scanning=true;
    lastScan=millis();
    BLEScanResults items=scanner->start(3,false);
    found=false; matchedName=""; unnamedCount=0;
    deviceCount=items.getCount();
    visibleNames="";
    int listed=0;
    for(int i=0;i<items.getCount();i++){
      BLEAdvertisedDevice d=items.getDevice(i);
      if(!d.haveName() || d.getName().empty()){unnamedCount++;continue;}
      String name=String(d.getName().c_str());
      String upper=name; upper.toUpperCase();
      if(upper.indexOf(TARGET)>=0){found=true;matchedName=name;}
      if(listed<20){
        // Escape basic HTML metacharacters in device-supplied names.
        name.replace("&","&amp;");name.replace("<","&lt;");name.replace(">","&gt;");
        name.replace("\"","&quot;");name.replace("'","&#39;");
        if(listed)visibleNames+="<hr>";
        visibleNames+=name+" <small>("+String(d.getRSSI())+" dBm)</small>";
        listed++;
      }
    }
    if(!listed)visibleNames="No se han recibido nombres Bluetooth";
    seen++;
    lastError=found?"Se ha encontrado un nombre que contiene BLEDOB":"No aparece BLEDOB entre los nombres anunciados";
    scanner->clearResults();
    scanning=false;
    led(found?0:0,found?4:15,found?20:0);
    Serial.println(lastError);
  }
  delay(10);
}
