// DIAGNOSTICO SEGURO PARA AtomS3 Lite C124 ESP32-S3FN8
// ÚNICAMENTE indicador RGB y hotspot Wi-Fi local. SIN Bluetooth.
#include <Arduino.h>
#include <WiFi.h>
#include <esp32-hal-rgb-led.h>

static constexpr int STATUS_LED_PIN=35; // WS2812C-2020 del AtomS3 Lite
static const char *TEST_AP_NAME="Iwagumi-Prueba";
static const char *TEST_AP_PASS="SoloPrueba26!"; // Wi-Fi local temporal
bool wifiReady=false;

void setup(){
  Serial.begin(115200);
  delay(250);
  Serial.println("\nIWAGUMI DIAGNOSTICO ATOMS3 LITE v1");
  neopixelWrite(STATUS_LED_PIN, 30, 0, 0);  // ROJO: inicio

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  wifiReady=WiFi.softAP(TEST_AP_NAME,TEST_AP_PASS,1,0,1);
  if(wifiReady){
    Serial.print("TEST_OK_AP IP=");
    Serial.println(WiFi.softAPIP());
    neopixelWrite(STATUS_LED_PIN, 0, 25, 0); // VERDE: AP creada
  }else{
    Serial.println("ERROR_AP");
    neopixelWrite(STATUS_LED_PIN, 25, 8, 0); // NARANJA: AP no creada
  }
}

void loop(){
  // Heartbeat suave en LED, sin ninguna conexión BLE ni control de pantalla.
  static uint32_t previous=0;
  static bool blink=false;
  if(millis()-previous>=1500){
    previous=millis();blink=!blink;
    if(wifiReady)neopixelWrite(STATUS_LED_PIN, 0, blink?16:2, 0);
    else neopixelWrite(STATUS_LED_PIN, blink?15:3, 4, 0);
  }
  delay(20);
}
