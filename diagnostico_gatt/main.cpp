// IWAGUMI - Prueba BLE GATT de SOLO LECTURA. Nunca envia comandos de luz.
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
static const int LED_PIN=35;
static const char *AP_NAME="Iwagumi-BLE-Link";
static const char *AP_PASS="SoloPrueba26!";
static const BLEUUID UUID_SERVICE("0000fff0-0000-1000-8000-00805f9b34fb");
static const BLEUUID UUID_CHAR("0000fff3-0000-1000-8000-00805f9b34fb");
WebServer server(80);
BLEScan *scanner=nullptr;
String stage="Esperando",deviceName="Sin identificar",detail="Se iniciara la busqueda";
bool found=false,connected=false,service=false,characteristic=false,writeNoRsp=false,done=false;
int lastRSSI=0,scans=0;
uint32_t lastTry=0;
void led(int r,int g,int b){neopixelWrite(LED_PIN,r,g,b);}
String esc(String a){a.replace("&","&amp;");a.replace("<","&lt;");a.replace(">","&gt;");a.replace("\"","&quot;");return a;}
String html(){
 String h="<html><head><meta name='viewport' content='width=device-width,initial-scale=1'><meta charset='UTF-8'><meta http-equiv='refresh' content='8'>";
 h+="<style>body{background:#101923;color:white;font:18px -apple-system,Arial,sans-serif;line-height:1.55;padding:20px}strong{color:#91e6c3}small{color:#abb4c1}</style>";
 h+="</head><body><h2>IWAGUMI - Conexion Bluetooth</h2>";
 h+="<p>Estado: <strong>"+esc(stage)+"</strong></p>";
 h+="<p>Dispositivo: <strong>"+esc(deviceName)+"</strong></p>";
 h+="<p>Potencia de anuncio: "+String(lastRSSI)+" dBm</p>";
 h+="<p>Encontrado: "+String(found?"SI":"NO")+"</p>";
 h+="<p>Conexion GATT: "+String(connected?"SI, verificada":"NO verificada")+"</p>";
 h+="<p>Servicio FFF0: "+String(service?"SI":"NO")+"</p>";
 h+="<p>Caracteristica FFF3: "+String(characteristic?"SI":"NO")+"</p>";
 h+="<p>Escritura sin respuesta permitida: "+String(writeNoRsp?"SI":"NO")+"</p>";
 h+="<p>Detalle: "+esc(detail)+"</p><p>Intentos de busqueda: "+String(scans)+"</p>";
 h+="<small>Este programa conecta temporalmente y comprueba el servicio y caracteristica Bluetooth. No envia comandos, ni cambia luces. Se desconecta al terminar y solo repite si falla.</small>";
 h+="</body></html>";
 return h;
}
void runCheck(){
 if(!scanner||done)return;
 stage="Buscando pantalla";detail="Explorando dispositivos cercanos";
 BLEScanResults results=scanner->start(4,false);scans++;
 found=false;lastRSSI=0;
 for(int i=0;i<results.getCount();i++){
  BLEAdvertisedDevice d=results.getDevice(i);
  if(!d.haveName())continue;
  String nm=String(d.getName().c_str());String u=nm;u.toUpperCase();
  if(u.indexOf("BLEDOB")<0)continue;
  found=true;deviceName=nm;lastRSSI=d.getRSSI();
  stage="Pantalla encontrada, conectando";detail="Probando enlace GATT sin enviar comandos";
  BLEClient *client=BLEDevice::createClient();
  if(!client){stage="No se pudo crear cliente BLE";detail="Memoria o inicializacion";break;}
  if(client->connect(&d)){
    connected=true;
    BLERemoteService *svc=client->getService(UUID_SERVICE);
    if(svc){
      service=true;
      BLERemoteCharacteristic *ch=svc->getCharacteristic(UUID_CHAR);
      if(ch){characteristic=true;writeNoRsp=ch->canWriteNoResponse();}
    }
    if(service && characteristic && writeNoRsp){
      stage="Conexion verificada";detail="FFF0 y FFF3 compatibles, SIN enviar comandos";
      led(0,18,0);done=true;
    }else{
      stage="Conecta, pero faltan caracteristicas";
      detail="Servicio o caracteristica FFF0/FFF3 no disponibles";
      led(20,10,0);
    }
    client->disconnect();
  }else{
    stage="Detectada, conexion rechazada";detail="Cierra DuoCo Strip y evita otras conexiones simultaneas";
    led(20,0,3);
  }
  BLEDevice::deleteClient(client);
  break;
 }
 scanner->clearResults();
 if(!found){stage="No se ha encontrado pantalla";detail="Acerca el dispositivo a Pez Verde";led(5,0,12);}
 Serial.printf("Estado: %s; dispositivo: %s; potencia: %d\n",stage.c_str(),deviceName.c_str(),lastRSSI);
}
void setup(){
 Serial.begin(115200);delay(300);led(14,0,0);
 WiFi.mode(WIFI_AP);WiFi.setSleep(false);
 WiFi.softAP(AP_NAME,AP_PASS,1,0,1);
 server.on("/",HTTP_GET,[](){server.send(200,"text/html; charset=utf-8",html());});
 server.begin();
 BLEDevice::init("IWAGUMI-GATT-ONLY");
 scanner=BLEDevice::getScan();scanner->setActiveScan(true);
 scanner->setInterval(100);scanner->setWindow(75);
 led(0,8,5);lastTry=millis()-15000;
 Serial.println("IWAGUMI GATT READ-ONLY en http://192.168.4.1");
}
void loop(){
 server.handleClient();
 if(!done && millis()-lastTry>15000){lastTry=millis();runCheck();}
 delay(10);
}
