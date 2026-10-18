#pragma once
// CIELO 9.5: fuente UNICA de diagnostico, visible localmente o copiada a Github
// mediante relay Cloudflare Worker con un token dedicado. NO contiene PAT GitHub.
// No sincronizar durante Chihiros CIELO, tormenta, ensayos BLE u OTA.
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_heap_caps.h>
#include "cielo95_gts_root.h"
static const uint32_t MASTER_INTERVAL_MS=6UL*60UL*60UL*1000UL;
static volatile bool masterBusy=false;
static uint32_t masterLastOkAt=0,masterLastAttemptAt=0,masterHttpCode=0,masterLastScheduledAt=0;
static char masterLastResult[160]="Sin sincronizaciones";
struct MasterJob{String url,secret,payload;};
static String masterRelayUrl="",masterRelayKey="";
static bool masterConfigured=false;
static String masterEscape(String s){
 s.replace("\\","\\\\");s.replace("\"","\\\"");s.replace("\r"," ");s.replace("\n"," ");
 return s;
}
String masterReport(){
 String output;output.reserve(34000);
 output+="IWAGUMI CIELO 9.5 - INFORME MAESTRO UNICO\n";
 output+="Fecha del ATOM: "+srvTime()+"\n";
 output+="Firmware: 9.5.0 | Hardware: ATOMS3 Lite C124 ESP32-S3\n";
 output+="Tiempo encendido (s): "+String(millis()/1000UL)+"; reset="+String(int(esp_reset_reason()))+"\n";
 output+="Estado: "+String(masterBusy?"sincronizando":"ejecutandose")+
    "; Wi-Fi="+String(WiFi.status()==WL_CONNECTED?"conectado":"sin conexion")+"\n";
 output+="Memoria libre: "+String(ESP.getFreeHeap())+
    "; minima desde arranque="+String(srvLowestHeap)+
    "; bloque contiguo="+String(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT))+"\n";
 output+="Watchdog/BLE: "+cieloHealthSummary()+"\n";
 output+="Chihiros: "+String(chEveningEnabled?"CIELO activado manualmente":"My Chihiros AUTO previsto")+
    "; ultimo estado="+chStatus+
    "; pendiente de restauracion AUTO="+String(chRestorePending?"SI":"NO")+"\n";
 output+="Pez Verde: "+String(manualMode?"modo manual":"curva intensa AUTO")+
    "; ultima potencia="+String(lastState.brightness)+
    "; RGB solicitado="+String(lastState.r)+","+String(lastState.g)+","+String(lastState.b)+"\n";
 output+="BLE tramas: PV="+String(txFrames)+" CH="+String(chWriteFrames)+
    "; errores PV="+String(bleFailures)+" CH="+String(chFailures)+"\n";
 output+="Wi-Fi: SSID y credenciales ocultos; cortes="+String(srvWifiDropEvents)+
    "; RSSI="+String(WiFi.status()==WL_CONNECTED?WiFi.RSSI():0)+" dBm\n";
 output+="OTA: confirmado="+String(preferences.getString("otaPinHash","").length()==64?"SI":"NO")+
    "; ultimo="+otaError+"\n";
 output+="Cloud: configurada="+String(masterConfigured?"SI":"NO")+
    "; ultimo HTTP="+String(masterHttpCode)+
    "; ultimo resultado="+String(masterLastResult)+"\n";
 output+="Nota: un comando BLE transmitido NO confirma visualmente el cambio de la luz.\n";
 output+="Nota: sin respuesta del bucle principal, el registro puede omitir la ultima operacion.\n\n";
 output+="--- REGISTRO CONSOLIDADO E INCIDENCIAS ---\n";
 output+=srvReport(false);
 if(output.length()>42000)output.remove(42000);
 return output;
}
static bool masterSafe(){
 return !masterBusy&&!stormActive&&!chEveningEnabled&&!chLiveEnabled&&
    chPhase==CH_IDLE&&!chRestorePending&&!manualMode&&!fullDemoRunning&&
    !wifiAttempting&&!otaStarted&&!cloudInstalling;
}
static bool masterUrlValid(const String& u){
 if(!u.startsWith("https://")||u.length()<40||u.length()>180)return false;
 String rest=u.substring(8);
 int slash=rest.indexOf('/');
 if(slash<1)return false;
 String host=rest.substring(0,slash);
 return host.endsWith(".workers.dev") && host.indexOf('@')<0 &&
        host.indexOf(':')<0 && rest.substring(slash)=="/ingest";
}
static void masterTask(void *ptr){
 MasterJob* job=(MasterJob*)ptr;
 uint32_t code=0;String message="No conectado";
 // Core separado. La respuesta HTTP no interviene en operaciones BLE ni web.
 if(WiFi.status()==WL_CONNECTED && time(nullptr)>1700000000LL){
  WiFiClientSecure ssl;
  ssl.setCACert(CIELO95_GTS_R4);ssl.setTimeout(13000);
  HTTPClient http;http.setTimeout(13000);http.setReuse(false);
  if(http.begin(ssl,job->url)){
   http.addHeader("Content-Type","text/plain; charset=utf-8");
   http.addHeader("X-Cielo-Token",job->secret);
   http.addHeader("X-Cielo-Schema","cielo-master-v1");
   int result=http.POST((uint8_t*)job->payload.c_str(),job->payload.length());
   if(result>=200&&result<300){message="Sincronizado con GitHub privado";code=result;}
   else {message=result>0?String("Relay rechazado HTTP ")+result:
        String("Error de red/TLS: ")+http.errorToString(result);
        code=result>0?result:0;}
   http.end();
  }else message="No se pudo abrir el relay HTTPS";
 }else message="Sin conexion Wi-Fi o reloj HTTPS";
 masterHttpCode=code;
 if(code>=200&&code<300)masterLastOkAt=millis();
 snprintf(masterLastResult,sizeof(masterLastResult),"%s",message.c_str());
 delete job;
 masterBusy=false;
 vTaskDelete(nullptr);
}
bool masterStartSync(){
 if(!masterConfigured||!masterUrlValid(masterRelayUrl)||masterRelayKey.length()<32)return false;
 if(!masterSafe()||WiFi.status()!=WL_CONNECTED)return false;
 MasterJob* job=new(std::nothrow)MasterJob();
 if(!job)return false;
 job->url=masterRelayUrl;job->secret=masterRelayKey;job->payload=masterReport();
 if(job->payload.length()<100||job->payload.length()>45000){delete job;return false;}
 masterBusy=true;masterLastAttemptAt=millis();
 if(xTaskCreatePinnedToCore(masterTask,"CIELO_SYNC",16384,job,1,nullptr,0)!=pdPASS){
  masterBusy=false;delete job;return false;
 }
 return true;
}
void masterBoot(){
 masterRelayUrl=preferences.getString("masterURL","");
 masterRelayKey=preferences.getString("masterKey","");
 masterConfigured=masterUrlValid(masterRelayUrl)&&masterRelayKey.length()>=32;
 masterLastScheduledAt=millis();
 srvEvent("INFORME_MAESTRO",String("Servicio unificado; sincronizacion privada ")+
     (masterConfigured?"configurada":"pendiente de vincular"));
}
void masterTick(){
 if(!masterConfigured||masterBusy)return;
 uint32_t now=millis();
 if(now-masterLastScheduledAt<MASTER_INTERVAL_MS)return;
 if(masterSafe()&&WiFi.status()==WL_CONNECTED){
   masterLastScheduledAt=now;
   masterStartSync();
 }
}
void masterReportRoute(){
 if(!authorized())return;
 web.sendHeader("Content-Disposition","attachment; filename=CIELO_INFORME_MAESTRO.txt");
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"text/plain; charset=utf-8",masterReport());
}
void masterStatusRoute(){
 if(!authorized())return;
 String out="{\"configured\":"+boolStr(masterConfigured)+
   ",\"busy\":"+boolStr(masterBusy)+",\"lastHttp\":"+String(masterHttpCode)+
   ",\"lastSyncUptime\":"+String(masterLastOkAt/1000UL)+
   ",\"lastTryUptime\":"+String(masterLastAttemptAt/1000UL)+
   ",\"status\":\""+masterEscape(masterLastResult)+"\","+
   "\"worker\":\""+(masterConfigured?"Cloudflare Worker privado":"Pendiente de activar")+"\"}";
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"application/json; charset=utf-8",out);
}
void masterConfigRoute(){
 if(!authorized())return;
 if(masterBusy){web.send(409,"text/plain","Sincronizando; espera");return;}
 String url=web.arg("url"),key=web.arg("secret");
 url.trim();key.trim();
 if(url==""&&key==""){
  preferences.remove("masterURL");preferences.remove("masterKey");
  masterRelayUrl="";masterRelayKey="";masterConfigured=false;
  web.send(200,"text/plain","Sincronizacion privada desactivada");return;
 }
 if(!masterUrlValid(url)||key.length()<32||key.length()>120){
  web.send(400,"text/plain","Requiere https://NOMBRE.workers.dev/ingest y clave de 32-120 caracteres");return;
 }
 if(preferences.putString("masterURL",url)==0||preferences.putString("masterKey",key)==0){
  web.send(500,"text/plain","No se pudo guardar configuracion");return;
 }
 masterRelayUrl=url;masterRelayKey=key;masterConfigured=true;
 srvEvent("SINCRONIZACION","Relay privado vinculado (no se registran credenciales)");
 web.send(200,"text/plain","Sincronizacion configurada. Pulsa Sincronizar ahora para probar.");
}
void masterSyncRoute(){
 if(!authorized())return;
 if(!masterConfigured){web.send(409,"text/plain","Primero vincula el relay privado");return;}
 if(!masterSafe()){web.send(409,"text/plain","Esperar: CIELO da prioridad al control de luces");return;}
 if(!masterStartSync()){web.send(503,"text/plain","No se pudo iniciar sincronizacion");return;}
 web.send(202,"text/plain","Sincronizacion en curso; consulta Servicio para ver resultado");
}
