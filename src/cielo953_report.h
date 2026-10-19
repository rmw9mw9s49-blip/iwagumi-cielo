#pragma once
// CIELO 9.5: fuente única del informe técnico. Sin MAC, SSID, contraseñas ni PIN.
// Incluye estado del equipo, última operación BLE, OTA, memoria y cola de eventos.
#include <esp_heap_caps.h>

static const char* CIELO95_REPORT_SCHEMA="iwagumi-cielo-diagnostico-v1";
static const char* CIELO95_FIRMWARE="9.5.3";
static const size_t CIELO95_HISTORY_LIMIT=15500UL;

String cielo95ReportJson(){
 String out;out.reserve(23500);
 out+="{\"schema\":\""+String(CIELO95_REPORT_SCHEMA)+"\",";
 out+="\"firmware\":\""+String(CIELO95_FIRMWARE)+"\",";
 out+="\"generated_at\":\""+cloudJsonEscape(srvTime())+"\",";
 out+="\"uptime_sec\":"+String(millis()/1000UL)+",";
 out+="\"status\":\""+String(!srvFsOk||!cieloWdtReady||WiFi.status()!=WL_CONNECTED||ESP.getMinFreeHeap()<24000?"atencion":"sin_errores_registrados")+"\",";
 out+="\"system\":{";
 out+="\"reset_reason\":"+String((int)esp_reset_reason())+",";
 out+="\"watchdog_active\":"+boolStr(cieloWdtReady)+",";
 out+="\"last_phase\":\""+String(cieloPhaseName(cieloRtc.phase))+"\",";
 out+="\"prior_phase\":\""+String(cieloPhaseName(cieloRtc.prevPhase))+"\",";
 out+="\"max_operation_ms\":"+String(cieloRtc.maxMs)+",";
 out+="\"slow_operations\":"+String(cieloTotalSlow)+",";
 out+="\"heap_free\":"+String(ESP.getFreeHeap())+",";
 out+="\"heap_minimum\":"+String(srvLowestHeap)+",";
 out+="\"heap_minimum_system\":"+String(ESP.getMinFreeHeap())+",";
 out+="\"largest_heap_block\":"+String(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT))+",";
 out+="\"filesystem_ok\":"+boolStr(srvFsOk)+",";
 out+="\"filesystem_used\":"+String(srvFsOk?LittleFS.usedBytes():0)+",";
 out+="\"filesystem_total\":"+String(srvFsOk?LittleFS.totalBytes():0)+",";
 out+="\"filesystem_errors\":"+String(srvFsFailures);
 out+="},";
 out+="\"network\":{";
 out+="\"home_wifi_connected\":"+boolStr(WiFi.status()==WL_CONNECTED)+",";
 out+="\"ap_enabled\":"+boolStr((WiFi.getMode()&WIFI_AP)!=0)+",";
 out+="\"wifi_disconnects\":"+String(srvWifiDropEvents)+",";
 out+="\"wifi_rssi_dbm\":"+String(WiFi.status()==WL_CONNECTED?WiFi.RSSI():0)+",";
 out+="\"wifi_saved\":"+boolStr(homeSaved)+",";
 out+="\"wifi_last_stage\":\""+cloudJsonEscape(wifiStage)+"\",";
 out+="\"wifi_last_result\":\""+cloudJsonEscape(wifiLastResult)+"\",";
 out+="\"wifi_error_reason\":"+String(wifiFailureReason?wifiFailureReason:wifiEventReason)+",";
 out+="\"wifi_retry_count\":"+String(wifiAttemptCounter)+",";
 out+="\"wifi_next_retry_seconds\":"+String(wifiAutoRetryAt&&WiFi.status()!=WL_CONNECTED?((int32_t)(wifiAutoRetryAt-millis())>0?(wifiAutoRetryAt-millis())/1000UL:0):0);
 out+="},";
 out+="\"lighting\":{";
 out+="\"pez_verde\":{";
 out+="\"mode\":\""+String(manualMode?"manual":"programa")+"\",";
 out+="\"tx_batches\":"+String(txBatches)+",";
 out+="\"tx_frames\":"+String(txFrames)+",";
 out+="\"errors\":"+String(bleFailures)+",";
 out+="\"failure_streak\":"+String(pvFailureStreak)+",";
 out+="\"last_error\":\""+cloudJsonEscape(bleError)+"\"},";
 out+="\"chihiros\":{";
 out+="\"cielo_night_enabled\":"+boolStr(chEveningEnabled)+",";
 out+="\"ble_active\":"+boolStr(chClient && chClient->isConnected())+",";
 out+="\"auto_restore_pending\":"+boolStr(chRestorePending)+",";
 out+="\"tx_frames\":"+String(chWriteFrames)+",";
 out+="\"errors\":"+String(chFailures)+",";
 out+="\"state\":\""+cloudJsonEscape(chStatus)+"\"},";
 out+="\"storm_active\":"+boolStr(stormActive);
 out+="},";
 out+="\"updates\":{";
 out+="\"ota_local_configured\":"+boolStr(preferences.getString("otaPinHash","").length()==64)+",";
 out+="\"ota_in_progress\":"+boolStr(otaStarted)+",";
 out+="\"last_ota_message\":\""+cloudJsonEscape(otaError)+"\",";
 out+="\"github_latest\":\""+cloudJsonEscape(cloudLatestVersion)+"\",";
 out+="\"github_check\":\""+cloudJsonEscape(cloudError)+"\"";
 out+="},";
 out+="\"log_statistics\":{";
 out+="\"minutes_this_boot\":"+String(srvSamplesWritten)+",";
 out+="\"events_this_boot\":"+String(srvEventsWritten)+",";
 out+="\"history_rotated\":"+boolStr(srvFsOk&&LittleFS.exists(SRV_PREVIOUS));
 out+="},";
 out+="\"limitations\":\"BLE enviado no equivale a efecto fisico confirmado; errores cero no descartan bloqueo\",";
 out+="\"events\":[";
 bool first=true;
 if(srvFsOk){
   File f=LittleFS.open(SRV_CURRENT,"r");
   if(f){
     size_t total=f.size(),start=total>CIELO95_HISTORY_LIMIT?total-CIELO95_HISTORY_LIMIT:0;
     f.seek(start);
     if(start)f.readStringUntil('\n'); // omitir línea parcial
     while(f.available()&&out.length()<25900){
       String line=f.readStringUntil('\n');
       line.trim();if(line.length()>460)line=line.substring(0,460);
       if(line.length()<8)continue;
       // No archivamos líneas que pudieran incluir accidentalmente credenciales.
       String safety=line;safety.toLowerCase();
       if(safety.indexOf("password")>=0||safety.indexOf("token=")>=0||
          safety.indexOf("pin=")>=0||safety.indexOf("secret")>=0||
          safety.indexOf("homepass")>=0||safety.indexOf("otapinhash")>=0)continue;
       if(!first)out+=",";
       first=false;
       out+="\""+cloudJsonEscape(line)+"\"";
     }
     f.close();
   }
 }
 out+="]}";
 return out;
}
void cielo95ReportRoute(){
 if(!authorized())return;
 String body=cielo95ReportJson();
 web.sendHeader("Cache-Control","no-store");
 if(web.hasArg("download"))web.sendHeader("Content-Disposition",
  "attachment; filename=CIELO_INFORME_MAESTRO.json");
 web.send(200,"application/json; charset=utf-8",body);
}
