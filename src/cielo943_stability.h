#pragma once
// CIELO 9.4.3: registrar la última operación BLE y recuperar panel si se detiene.
#include <esp_task_wdt.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>

enum CieloPhase : uint32_t {
 C_IDLE=0,C_PV_CONNECT=10,C_PV_SEND=11,C_CH_CONNECT=20,
 C_CH_SEND=21,C_CH_AUTO=22,C_OTA=30
};
struct CieloRtcState {
 uint32_t magic,phase,started,prevPhase,lastMs,maxMs,longCount,boots;
};
RTC_NOINIT_ATTR static CieloRtcState cieloRtc;
static bool cieloWdtReady=false;
static uint32_t cieloTotalSlow=0;
static String cieloPrevious="Sin datos anteriores";
static String cieloWdtInfo="Sin configurar";
const char* cieloPhaseName(uint32_t phase){
 switch(phase){
 case C_PV_CONNECT:return "PV_CONEXION";
 case C_PV_SEND:return "PV_ESCRITURA";
 case C_CH_CONNECT:return "CH_CONEXION";
 case C_CH_SEND:return "CH_ESCRITURA";
 case C_CH_AUTO:return "CH_AUTO";
 case C_OTA:return "OTA";
 default:return "EN_REPOSO";
 }
}
void cieloPulse(){if(cieloWdtReady)esp_task_wdt_reset();}
void cieloEnter(uint32_t phase){cieloRtc.phase=phase;cieloRtc.started=millis();}
void cieloLeave(){
 uint32_t phase=cieloRtc.phase;
 uint32_t ms=millis()-cieloRtc.started;
 cieloRtc.lastMs=ms;
 if(ms>cieloRtc.maxMs)cieloRtc.maxMs=ms;
 cieloRtc.phase=C_IDLE;
 if(phase!=C_IDLE&&ms>5000UL){
  ++cieloRtc.longCount;++cieloTotalSlow;
  srvEvent("BLE_LENTO",String(cieloPhaseName(phase))+" ms="+String(ms));
 }
}
void cieloStabilityBoot(){
 const uint32_t reason=uint32_t(esp_reset_reason());
 if(cieloRtc.magic!=0xC943C943UL){
  memset((void*)&cieloRtc,0,sizeof(cieloRtc));
  cieloRtc.magic=0xC943C943UL;
 }
 uint32_t prior=cieloRtc.phase;
 cieloPrevious=String("reinicio=")+String(reason)+" anterior="+cieloPhaseName(prior);
 cieloRtc.prevPhase=prior;cieloRtc.phase=C_IDLE;
 cieloRtc.lastMs=0;cieloRtc.maxMs=0;cieloRtc.longCount=0;cieloRtc.boots++;
 if(prior!=C_IDLE)srvEvent("REINICIO_EN_BLE",cieloPrevious);
 esp_err_t a=esp_task_wdt_init(40,true);
 esp_err_t b=esp_task_wdt_add(NULL);
 cieloWdtReady=(a==ESP_OK&&b==ESP_OK);
 cieloWdtInfo=String("WDT 40s configurado=")+String(int(a))+
  " tarea="+String(int(b));
 srvEvent("ESTABILIDAD",cieloWdtInfo+"; "+cieloPrevious);
}
String cieloHealthSummary(){
 return String("WDT=")+(cieloWdtReady?"activo":"no confirmado")+
  "; fase="+cieloPhaseName(cieloRtc.phase)+"; "+cieloPrevious+
  "; máximo="+String(cieloRtc.maxMs)+"ms; lentas="+String(cieloTotalSlow)+
  "; RAM_contigua="+String(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}
void cieloHealthRoute(){
 if(!authorized())return;
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"text/plain; charset=utf-8",cieloHealthSummary());
}
