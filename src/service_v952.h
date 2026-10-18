#pragma once
// CIELO 9.4 - Servicio persistente y actualización OTA local, sin credenciales GitHub.
// Debe incluirse DESPUES de las funciones de luminarias y ANTES de setup().
static bool srvFsOk=false,srvEnabled=false;
static const uint8_t CIELO94_BUTTON=41;
static uint32_t otaPairWindowUntil=0,otaPressStart=0;
static bool otaPressedPreviously=false;
static uint32_t srvSampleAt=0,srvLastPvFrames=0,srvLastChFrames=0,srvLastPvErrors=0,srvLastChErrors=0;
static uint32_t srvLastPvBatches=0,srvLastChWrites=0;
static uint32_t srvChiLastFrameAt=0,srvChiGapMax=0,srvBootMs=0;
static uint32_t srvEventsWritten=0,srvSamplesWritten=0,srvFsFailures=0;
static bool srvHadHomeWifi=false;
static uint32_t srvLowestHeap=0,srvWifiDropEvents=0;
static const size_t SRV_MAX_FILE=180000;
static const char *SRV_CURRENT="/servicio_actual.log",*SRV_PREVIOUS="/servicio_anterior.log";
static bool otaReady=false,otaFailed=false,otaComplete=false,otaStarted=false;
static uint32_t otaBytes=0,otaStartAt=0,otaRestartAt=0;
static String otaError="Sin actualizaciones",otaHashExpected="",otaHashComputed="";
static mbedtls_sha256_context otaSha;
static bool otaShaStarted=false;
static uint32_t otaExpectedBytes=0;
static char srvMsg[224];

String srvTime(){
 if(!clockValid())return String("uptime-")+String(millis()/1000);
 return clockString();
}
void srvWriteLine(const String &line){
 if(!srvFsOk)return;
 File current=LittleFS.open(SRV_CURRENT,"a");
 if(!current){srvFsFailures++;return;}
 current.println(srvTime()+" | "+line);
 size_t length=current.size();current.close();
 srvEventsWritten++;
 if(length>SRV_MAX_FILE){
   LittleFS.remove(SRV_PREVIOUS);
   if(!LittleFS.rename(SRV_CURRENT,SRV_PREVIOUS))srvFsFailures++;
 }
}
void srvEvent(const String &tag,const String &message){
 String line=tag+" | "+message;
 Serial.println("[SERVICIO] "+line);
 srvWriteLine(line);
}
void srvInit(){
 srvBootMs=millis();srvLowestHeap=ESP.getFreeHeap();
 // Montar sin formatear un historial ya existente; inicializar formato solo UNA vez.
 srvFsOk=LittleFS.begin(false);
 if(!srvFsOk && !preferences.getBool("srvFsFormatDone",false)){
    srvFsOk=LittleFS.begin(true);
    preferences.putBool("srvFsFormatDone",true);
 }
 pinMode(CIELO94_BUTTON,INPUT_PULLUP);
 srvEnabled=srvFsOk;
 if(srvFsOk){
   srvEvent("INICIO",String("Firmware 9.5.2; causa reset=")+String(int(esp_reset_reason()))+
      "; heap="+String(ESP.getFreeHeap())+"; version ATOMS3 ESP32-S3");
 }else Serial.println("[SERVICIO] LittleFS no disponible; diagnostico desde RAM");
 srvLastPvFrames=txFrames;srvLastChFrames=chWriteFrames;
 srvLastPvErrors=bleFailures;srvLastChErrors=chFailures;
 srvLastPvBatches=txBatches;srvLastChWrites=chLiveWrites;
 srvSampleAt=millis();
}
void srvTick(){
 uint32_t current=millis();
 if(ESP.getFreeHeap()<srvLowestHeap)srvLowestHeap=ESP.getFreeHeap();
 bool up=(WiFi.status()==WL_CONNECTED);
 if(srvHadHomeWifi&&!up){
   srvWifiDropEvents++;
   srvEvent("WIFI","Desconexion del router doméstico");
 }
 srvHadHomeWifi=up;
 bool pressed=(digitalRead(CIELO94_BUTTON)==LOW);
 if(pressed&&!otaPressedPreviously)otaPressStart=current;
 if(pressed && current-otaPressStart>=2000UL && (int32_t)(otaPairWindowUntil-current)<=0
   && !stormActive && !chLiveEnabled && !fullDemoRunning && !manualMode
   && chPhase==CH_IDLE && !chRestorePending){
      otaPairWindowUntil=current+120000UL;
      srvEvent("OTA","Boton fisico: ventana de emparejamiento 120 segundos");
 }
 otaPressedPreviously=pressed;
 if(otaRestartAt && (int32_t)(millis()-otaRestartAt)>=0){ESP.restart();return;}
 if(!srvEnabled)return;
 uint32_t now=millis();
 if(now-srvSampleAt<60000UL)return;
 uint32_t elapsed=now-srvSampleAt;srvSampleAt=now;
 uint32_t chiGap=(stormChiMaxGapMs>chEveningMaxGap?stormChiMaxGapMs:chEveningMaxGap);
 if(chiGap>srvChiGapMax)srvChiGapMax=chiGap;
 String line=String("MINUTO ms=")+elapsed
   +" pv_lotes="+String(txBatches-srvLastPvBatches)
   +" pv_tramas="+String(txFrames-srvLastPvFrames)
   +" chi_lotes="+String(chLiveWrites-srvLastChWrites)
   +" chi_tramas="+String(chWriteFrames-srvLastChFrames)
   +" fallos_pv="+String(bleFailures-srvLastPvErrors)
   +" fallos_ch="+String(chFailures-srvLastChErrors)
   +" max_gap_ch_ms="+String(srvChiGapMax)
   +" heap="+String(ESP.getFreeHeap())+" min_heap="+String(srvLowestHeap)
   +" wifi_drops="+String(srvWifiDropEvents)
   +" wifi="+String(WiFi.status()==WL_CONNECTED?1:0)
   +" storm="+String(stormActive?1:0)
   +" restauracion="+String(chRestorePending?1:0);
 srvWriteLine(line);srvSamplesWritten++;
 if(bleFailures>srvLastPvErrors||chFailures>srvLastChErrors)
   srvEvent("ERROR_ACUMULADO",String("PV=")+String(bleFailures-srvLastPvErrors)+
     " CH="+String(chFailures-srvLastChErrors));
 srvLastPvFrames=txFrames;srvLastChFrames=chWriteFrames;
 srvLastPvErrors=bleFailures;srvLastChErrors=chFailures;
 srvLastPvBatches=txBatches;srvLastChWrites=chLiveWrites;srvChiGapMax=0;
}
// El reporte no guarda ni publica contraseñas, identificadores WiFi ni tokens.
String srvReport(bool onlyErrors=false){
 String out;out.reserve(14000);
 out+="IWAGUMI CIELO 9.5.2 - SERVICIO TECNICO\n";
 out+="Fecha: "+srvTime()+"\nFirmware 9.5.2\n";
 out+="Uptime(s): "+String(millis()/1000UL)+"; Reset motivo: "+String(int(esp_reset_reason()))+"\n";
 out+="ESP32 heap="+String(ESP.getFreeHeap())+"; FS="+String(srvFsOk?"OK":"NO")+
   "; RAM_min="+String(srvLowestHeap)+"; wifi_caidas="+String(srvWifiDropEvents)+
   "; eventos desde arranque="+String(srvEventsWritten)+
   "; muestras="+String(srvSamplesWritten)+
   "; errores escritura FS="+String(srvFsFailures)+"\n";
 out+="Pez Verde lotes="+String(txBatches)+" tramas="+String(txFrames)+
   " fallos="+String(bleFailures)+"\n";
 out+="Chihiros tramas="+String(chWriteFrames)+" fallos="+String(chFailures)+
   " estado="+chStatus+"\n";
 out+="Wi-Fi conectado="+String(WiFi.status()==WL_CONNECTED?1:0)+
   " BLE Chihiros activo="+String(chClient&&chClient->isConnected()?1:0)+
   " AUTO pendiente="+String(chRestorePending?1:0)+"\n";
 out+="Tormenta activa="+String(stormActive?1:0)+
   " informe="+String(stormEndReason)+"; fecha="+stormEndDate+"\n";
 out+="OTA configurado="+String(preferences.getString("otaPinHash","").length()==64?1:0)+
   " ultima="+otaError+"\n";
 out+="Los envios se agregan por minuto para evitar desgaste flash; registros de error independientes.\n";
 out+="NO verifica efecto visual fisico ni sustituye supervision del acuario.\nEVENTOS RECIENTES:\n";
 if(!srvFsOk)return out+"LittleFS sin montar\n";
 auto readTail=[&](const char* path){
   File f=LittleFS.open(path,"r");if(!f)return;
   size_t n=f.size(),start=n>17500?n-17500:0;
   f.seek(start);
   if(start>0)f.readStringUntil('\n');
   while(f.available()&&out.length()<39000){
     String ln=f.readStringUntil('\n');
     if(!onlyErrors||ln.indexOf("ERROR")>=0||ln.indexOf("RESTORE")>=0||ln.indexOf("AUTO")>=0||
        ln.indexOf("TOR")>=0||ln.indexOf("OTA")>=0||ln.indexOf("INICIO")>=0)out+=ln+"\n";
   }
   f.close();
 };
 readTail(SRV_CURRENT);
 return out;
}
void srvReportRoute(){
 if(!authorized())return;
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"text/plain; charset=utf-8",srvReport(web.hasArg("errors")));
}
void srvDownloadRoute(){
 if(!authorized())return;
 if(!srvFsOk){web.send(503,"text/plain","LittleFS no montado");return;}
 File f=LittleFS.open(SRV_CURRENT,"r");
 if(!f){web.send(404,"text/plain","No hay historial");return;}
 web.sendHeader("Content-Disposition","attachment; filename=CIELO_94_servicio.log");
 web.streamFile(f,"text/plain; charset=utf-8");f.close();
}
void srvStatusRoute(){
 if(!authorized())return;
 String s="{\"version\":\"9.5.2\",\"filesystem\":"+boolStr(srvFsOk)
   +",\"uptime\":"+String(millis()/1000UL)
   +",\"samples\":"+String(srvSamplesWritten)
   +",\"events\":"+String(srvEventsWritten)
   +",\"fsErrors\":"+String(srvFsFailures)
   +",\"otaPaired\":"+boolStr(preferences.getString("otaPinHash","").length()==64)
   +",\"otaBusy\":"+boolStr(otaStarted)
   +",\"otaComplete\":"+boolStr(otaComplete)
   +",\"otaBytes\":"+String(otaBytes)
   +",\"otaError\":\""+otaError+"\""
   +",\"pvTx\":"+String(txFrames)
   +",\"chTx\":"+String(chWriteFrames)
   +",\"pvErrors\":"+String(bleFailures)
   +",\"chErrors\":"+String(chFailures)
   +",\"heap\":"+String(ESP.getFreeHeap())+"}";
 web.send(200,"application/json",s);
}
String srvSha256(const String &input){
 uint8_t digest[32];char out[65];
 mbedtls_sha256(reinterpret_cast<const unsigned char*>(input.c_str()),input.length(),digest,0);
 for(int i=0;i<32;i++)sprintf(out+2*i,"%02x",digest[i]);out[64]=0;
 return String(out);
}
bool otaOnAP(){
 IPAddress ip=web.client().remoteIP();
 return ip[0]==192&&ip[1]==168&&ip[2]==4;
}
void otaPairRoute(){
 if(!authorized())return;
 if(!otaOnAP()){web.send(403,"text/plain; charset=utf-8",
 "Configuracion inicial solo desde Wi-Fi Iwagumi-RGB (192.168.4.1)");return;}
 if(!otaPairWindowUntil || (int32_t)(otaPairWindowUntil-millis())<=0){
   web.send(403,"text/plain; charset=utf-8",
     "Mantén presionado el botón físico ATOMS3 Lite durante 2 segundos y configura la clave desde Iwagumi-RGB.");return;
 }
 if(preferences.getString("otaPinHash","").length()==64){
   web.send(409,"text/plain","OTA ya emparejado. No se sustituye PIN desde una ruta sin autenticar.");return;
 }
 String key=web.arg("key");
 if(key.length()<12||key.length()>64){
   web.send(400,"text/plain","Clave OTA: minimo 12 caracteres, maximo 64");return;
 }
 String hash=srvSha256(key);
 if(preferences.putString("otaPinHash",hash)==0){
   web.send(500,"text/plain","No se pudo guardar clave");return;
 }
 otaPairWindowUntil=0;
 srvEvent("OTA","Proteccion OTA activada desde AP y confirmación física");
 web.send(200,"text/plain","Actualizaciones OTA protegidas con clave. No la pierdas.");
}
bool otaHasKey(){
 String stored=preferences.getString("otaPinHash","");
 if(stored.length()!=64)return false;
 String provided=web.header("X-Cielo-Key");
 if(provided.length()<12||provided.length()>64)return false;
 String hash=srvSha256(provided);
 uint8_t cmp=0;
 for(int i=0;i<64;i++)cmp|=(uint8_t)(hash[i]^stored[i]);
 return cmp==0;
}
bool otaCanStart(){
 return !stormActive&&!chLiveEnabled&&!chRestorePending&&chPhase==CH_IDLE&&
   !manualMode&&!fullDemoRunning&&!wifiAttempting;
}
void otaUploadHandler(){
 HTTPUpload &upload=web.upload();
 if(upload.status==UPLOAD_FILE_START){
   otaReady=false;otaFailed=false;otaComplete=false;otaStarted=false;
   otaBytes=0;otaError="Inicio de recepcion";
   if(!otaHasKey()){otaFailed=true;otaError="Clave OTA invalida/no configurada";return;}
   if(!otaCanStart()){otaFailed=true;otaError="Hay una prueba o restauracion activa";return;}
   if(!Update.begin(UPDATE_SIZE_UNKNOWN,U_FLASH)){
     otaFailed=true;otaError="No hay particion OTA disponible";
     srvEvent("ERROR OTA",otaError);return;
   }
   otaReady=true;otaStarted=true;otaStartAt=millis();
   srvEvent("OTA","Inicio de carga por navegador, sin alterar curvas NVS");
 }
 else if(upload.status==UPLOAD_FILE_WRITE){
   cieloPulse();
   if(!otaReady||otaFailed)return;
   size_t written=Update.write(upload.buf,upload.currentSize);
   otaBytes+=written;
   if(written!=upload.currentSize){
     otaFailed=true;otaError="Escritura OTA incompleta";
     Update.abort();otaReady=false;
     srvEvent("ERROR OTA",otaError);
   }
 }
 else if(upload.status==UPLOAD_FILE_END){
   if(!otaReady||otaFailed)return;
   if(otaBytes<300000UL||!Update.end(true)){
     otaFailed=true;otaError="Firmware incompleto o no valido";
     Update.abort();srvEvent("ERROR OTA",otaError);return;
   }
   otaReady=false;otaStarted=false;otaComplete=true;otaError="BIN aceptado; reinicio pendiente";
   srvEvent("OTA","BIN escrito correctamente, bytes="+String(otaBytes));
 }
 else if(upload.status==UPLOAD_FILE_ABORTED){
   otaFailed=true;otaStarted=false;otaReady=false;otaError="Carga abortada";
   Update.abort();srvEvent("ERROR OTA",otaError);
 }
}
void otaUploadComplete(){
 if(!otaHasKey()){web.send(403,"text/plain","Acceso OTA denegado");return;}
 if(otaFailed||!otaComplete){
   web.send(422,"text/plain; charset=utf-8",otaError);
   otaStarted=false;return;
 }
 web.send(200,"text/plain; charset=utf-8","Firmware recibido y validado por ESP32. Reinicio en 3 segundos; vuelve a abrir CIELO.");
 otaRestartAt=millis()+3000UL;
}
