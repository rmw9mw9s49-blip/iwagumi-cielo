#pragma once
// CIELO 9.5. Sincronización privada opt-in, en tarea FreeRTOS de prioridad baja.
// Ningún token de GitHub se guarda en el equipo; solo secreto HMAC del relay.
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mbedtls/md.h>
#include <new>
#include "cielo95_cloud_ca.h"

static volatile bool cielo95CloudRunning=false;
static volatile bool cielo95CloudDone=false;
static volatile bool cielo95CloudOK=false;
static uint32_t cielo95LastAttempt=0,cielo95LastSuccess=0;
static uint32_t cielo95StartedAt=0;
static char cielo95CloudResult[156]="Nube sin configurar";
struct Cielo95CloudPayload {String endpoint,secret,report;};

static String cielo95Hex(const uint8_t* data,size_t size){
 const char* letters="0123456789abcdef";String out;out.reserve(size*2);
 for(size_t i=0;i<size;i++){out+=letters[(data[i]>>4)&15];out+=letters[data[i]&15];}
 return out;
}
static bool cielo95ValidEndpoint(const String &s){
 if(!s.startsWith("https://")||!s.endsWith(".workers.dev/ingest")&&
    s.indexOf(".workers.dev/ingest")!=int(s.length())-int(strlen(".workers.dev/ingest")))
     return false;
 if(s.length()<35||s.length()>180||s.indexOf('@')>=0||s.indexOf('?')>=0||
    s.indexOf('#')>=0||s.indexOf(':',8)>=0)return false;
 for(size_t i=8;i<s.length();i++){
   char c=s[i];
   if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||
        c=='.'||c=='-'||c=='/'))return false;
 }
 if(s.indexOf('/',8)!=(s.length()-strlen("/ingest")))return false;
 return true;
}
static void cielo95CloudTask(void *argument){
 Cielo95CloudPayload *job=(Cielo95CloudPayload*)argument;
 int status=-1;
 String reason="Sin conexión HTTPS";
 bool success=false;
 if(WiFi.status()==WL_CONNECTED && time(nullptr)>1700000000LL){
   // HMAC incremental: evitar duplicar 20-28 KB del informe en la RAM.
   const String ts=String((unsigned long)time(nullptr));
   uint8_t hmac[32]={0};
   bool signedOK=false;
   const mbedtls_md_info_t* sha=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
   if(sha){
     mbedtls_md_context_t context;
     mbedtls_md_init(&context);
     const uint8_t dot='.';
     signedOK=mbedtls_md_setup(&context,sha,1)==0 &&
       mbedtls_md_hmac_starts(&context,
          (const unsigned char*)job->secret.c_str(),job->secret.length())==0 &&
       mbedtls_md_hmac_update(&context,(const unsigned char*)ts.c_str(),ts.length())==0 &&
       mbedtls_md_hmac_update(&context,&dot,1)==0 &&
       mbedtls_md_hmac_update(&context,
          (const unsigned char*)job->report.c_str(),job->report.length())==0 &&
       mbedtls_md_hmac_finish(&context,hmac)==0;
     mbedtls_md_free(&context);
   }
   if(signedOK){
     String bundle=String(CIELO95_CLOUD_CA)+"\n"+String(CIELO_GITHUB_ROOT_CA);
     WiFiClientSecure client;client.setCACert(bundle.c_str());client.setTimeout(10000);
     HTTPClient http;http.setTimeout(12000);http.setReuse(false);
     if(http.begin(client,job->endpoint)){
       http.addHeader("Content-Type","application/json");
       http.addHeader("X-Cielo-Timestamp",ts);
       http.addHeader("X-Cielo-Signature",cielo95Hex(hmac,32));
       status=http.POST(job->report);
       if(status==200){
         String reply=http.getString();
         // El Worker verifica HMAC y confirma persistencia en GitHub.
         // Aceptar espacios legales de JSON; no confundir HTTP 200 con éxito.
         reply.replace(" ","");reply.replace("\n","");reply.replace("\r","");reply.replace("\t","");
         success=reply.indexOf("\"saved\":true")>=0;
         reason=success?"Sincronizado con GitHub privado":
           "Relay respondió 200 sin confirmación saved=true";
       }else{
         reason=String("Relay HTTPS: ")+http.errorToString(status)+" ("+String(status)+")";
       }
       http.end();
     }
   }else reason="Error de firma HMAC";
 }else reason="Sin Wi-Fi o reloj sincronizado";
 // El loop principal registra resultado y libera el ciclo; nunca escribir en LittleFS desde esta tarea.
 strlcpy(cielo95CloudResult,reason.c_str(),sizeof(cielo95CloudResult));
 cielo95CloudOK=success;
 delete job;
 cielo95CloudDone=true;
 vTaskDelete(nullptr);
}
static bool cielo95CloudCanSend(){
 return !cielo95CloudRunning && !otaStarted && !stormActive &&
    !chLiveEnabled && !chEveningEnabled && !chRestorePending &&
    chPhase==CH_IDLE && !manualMode && !fullDemoRunning && !wifiAttempting &&
    WiFi.status()==WL_CONNECTED && clockValid() &&
    ESP.getFreeHeap()>115000 &&
    heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)>48000;
}
static bool cielo95CloudStart(){
 if(!cielo95CloudCanSend())return false;
 String endpoint=preferences.getString("c95url","");
 String key=preferences.getString("c95hmac","");
 if(!cielo95ValidEndpoint(endpoint)||key.length()<32||key.length()>128)return false;
 Cielo95CloudPayload* data=new(std::nothrow) Cielo95CloudPayload;
 if(!data)return false;
 data->endpoint=endpoint;
 data->secret=key;
 data->report=cielo95ReportJson();
 if(data->report.length()<100||data->report.length()>28000){
  delete data;strlcpy(cielo95CloudResult,"Informe supera límite seguro",sizeof(cielo95CloudResult));return false;
 }
 cielo95CloudRunning=true;cielo95CloudDone=false;
 cielo95LastAttempt=millis();
 cielo95StartedAt=millis();
 BaseType_t created=xTaskCreate(cielo95CloudTask,"CIELO95_cloud",
    16384,data,1,nullptr);
 if(created!=pdPASS){
   cielo95CloudRunning=false;delete data;
   strlcpy(cielo95CloudResult,"Sin memoria para tarea HTTPS",sizeof(cielo95CloudResult));
   return false;
 }
 strlcpy(cielo95CloudResult,"Enviando informe firmado por HMAC incremental...",sizeof(cielo95CloudResult));
 return true;
}
void cielo95CloudTick(){
 if(cielo95CloudDone){
   cielo95CloudDone=false;
   cielo95CloudRunning=false;
   if(cielo95CloudOK)cielo95LastSuccess=millis();
   srvEvent(cielo95CloudOK?"NUBE_OK":"NUBE_ERROR",String(cielo95CloudResult));
 }
 static uint32_t polledAt=0;
 if(millis()-polledAt<60000UL)return;
 polledAt=millis();
 if(preferences.getString("c95url","").length()==0)return;
 if(!cielo95CloudRunning && millis()-cielo95LastAttempt>3600000UL)
   cielo95CloudStart();
}
void cielo95CloudStatusRoute(){
 if(!authorized())return;
 bool config=cielo95ValidEndpoint(preferences.getString("c95url",""))&&
   preferences.getString("c95hmac","").length()>=32;
 String out="{\"configured\":"+boolStr(config)+
   ",\"sending\":"+boolStr(cielo95CloudRunning)+
   ",\"last_success_uptime_ms\":"+String(cielo95LastSuccess)+
   ",\"message\":\""+cloudJsonEscape(String(cielo95CloudResult))+"\"}";
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"application/json; charset=utf-8",out);
}
void cielo95CloudSetupRoute(){
 if(!authorized())return;
 if(cielo95CloudRunning){web.send(409,"text/plain","Sincronización en curso");return;}
 String url=web.arg("url"),secret=web.arg("secret");
 url.trim();
 if(!cielo95ValidEndpoint(url)||secret.length()<32||secret.length()>128){
  web.send(400,"text/plain","URL workers.dev/ingest o clave (32-128 caracteres) inválida");return;
 }
 preferences.putString("c95url",url);
 preferences.putString("c95hmac",secret);
 cielo95LastAttempt=millis();
 strlcpy(cielo95CloudResult,"Relay configurado, pendiente de sincronizar",sizeof(cielo95CloudResult));
 srvEvent("NUBE","Sincronización opt-in configurada (sin almacenar credenciales GitHub)");
 web.send(200,"text/plain","Configurado. Usa Sincronizar ahora cuando el relay esté listo.");
}
void cielo95CloudDisableRoute(){
 if(!authorized())return;
 if(cielo95CloudRunning){web.send(409,"text/plain","Espera a finalizar el envío");return;}
 preferences.remove("c95url");preferences.remove("c95hmac");
 strlcpy(cielo95CloudResult,"Sincronización desactivada",sizeof(cielo95CloudResult));
 srvEvent("NUBE","Sincronización desactivada y clave local descartada");
 web.send(200,"text/plain","Sincronización desactivada");
}
void cielo95CloudSyncRoute(){
 if(!authorized())return;
 if(!cielo95CloudStart()){
  web.send(409,"text/plain","No es posible ahora: comprueba configuración, Wi-Fi, RAM o modo AUTO");return;
 }
 web.send(202,"text/plain","Envío iniciado en segundo plano; consulta el estado en Servicio");
}
