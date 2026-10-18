#pragma once
// CIELO 9.5.0. Instalación voluntaria directamente del GitHub público.
// HTTPS con validación CA y hostname + SHA-256 de contenido completo.
// No acepta rutas arbitrarias, servidores del usuario ni uploads por este canal.
// La clave anterior OTA sigue guardada para recuperación por navegador.
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <time.h>
#include "mbedtls/sha256.h"
#include "cielo942_tls_root.h"

static const char* CLOUD_CURRENT_VERSION="9.5.0";
static const char* CLOUD_MANIFEST_URL=
  "https://raw.githubusercontent.com/rmw9mw9s49-blip/iwagumi-cielo-updates-/main/latest.json";
static const char* CLOUD_RAW_BASE=
  "https://raw.githubusercontent.com/rmw9mw9s49-blip/iwagumi-cielo-updates-/main/firmware/";
static bool cloudAvailable=false,cloudInstalling=false,cloudVerified=false;
static String cloudLatestVersion="",cloudBinName="",cloudDigest="",cloudNotes="",cloudError="Aún no consultado";
static uint32_t cloudBinSize=0,cloudCheckedAt=0,cloudBytes=0;
static uint32_t cloudInstallAt=0;

static String cloudJsonField(const String &source,const String &key){
 String needle=String("\"")+key+"\"";int at=source.indexOf(needle);
 if(at<0)return "";
 at=source.indexOf(':',at+needle.length());if(at<0)return "";
 at++;while(at<int(source.length())&&(source[at]==' '||source[at]=='\r'||source[at]=='\n'))at++;
 if(at>=int(source.length()))return "";
 if(source[at]=='"'){
   at++;int end=source.indexOf('"',at);
   if(end<0)return "";return source.substring(at,end);
 }
 int end=at;
 while(end<int(source.length())&&source[end]!=','&&source[end]!='}'&&source[end]!='\r'&&source[end]!='\n')end++;
 String value=source.substring(at,end);value.trim();return value;
}
static bool cloudHexSha(const String &s){
 if(s.length()!=64)return false;
 for(size_t i=0;i<s.length();i++){
   char c=s[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
 }
 return true;
}
static bool cloudValidBinName(const String &name){
 if(name.length()<25||name.length()>100||!name.startsWith("IWAGUMI_CIELO_V")||
    !name.endsWith("_SOLO_APLICACION.bin"))return false;
 // El sufijo .bin es minúsculo por convención. Ya está validado por endsWith().
 // Aplicar la lista segura A-Z, 0-9, '_' y '.' SOLO al prefijo anterior a "bin".
 for(size_t i=0;i<name.length()-3;i++){
   char c=name[i];
   if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='.'))return false;
 }
 return true;
}
static int cloudCompareVersions(const String &a,const String &b){
 int av[3]={0},bv[3]={0};
 if(sscanf(a.c_str(),"%d.%d.%d",&av[0],&av[1],&av[2])!=3 ||
    sscanf(b.c_str(),"%d.%d.%d",&bv[0],&bv[1],&bv[2])!=3)return -2;
 for(int i=0;i<3;i++){if(av[i]>bv[i])return 1;if(av[i]<bv[i])return -1;}
 return 0;
}
static bool cloudTlsClock(){
 time_t current=time(nullptr);
 if(current>1700000000LL)return true;
 if(WiFi.status()!=WL_CONNECTED)return false;
 configTime(0,0,"pool.ntp.org","time.google.com");
 uint32_t started=millis();
 while(millis()-started<5500UL){
   if(time(nullptr)>1700000000LL)return true;
   delay(120);
 }
 return false;
}
static bool cloudReadManifest(){
 cloudAvailable=false;cloudVerified=false;cloudBytes=0;
 if(WiFi.status()!=WL_CONNECTED){cloudError="Conecta el Wi-Fi de casa";return false;}
 if(!cloudTlsClock()){cloudError="No se ha sincronizado el reloj para verificar HTTPS";return false;}
 WiFiClientSecure ssl;ssl.setCACert(CIELO_GITHUB_ROOT_CA);ssl.setTimeout(12000);
 HTTPClient http;http.setTimeout(12000);http.setReuse(false);
 if(!http.begin(ssl,CLOUD_MANIFEST_URL)){cloudError="No se pudo abrir HTTPS con GitHub";return false;}
 int code=http.GET();
 if(code!=HTTP_CODE_OK){
   cloudError=String("GitHub HTTPS: ")+http.errorToString(code)+" ("+String(code)+")";
   http.end();return false;
 }
 String raw=http.getString();http.end();
 if(raw.length()<90||raw.length()>10000){cloudError="Respuesta de GitHub fuera de tamaño";return false;}
 String schema=cloudJsonField(raw,"schema");
 String version=cloudJsonField(raw,"version");
 String fname=cloudJsonField(raw,"filename");
 String hash=cloudJsonField(raw,"sha256");
 String bytes=cloudJsonField(raw,"size_bytes");
 String device=cloudJsonField(raw,"device");
 if(schema!="iwagumi-cielo-update-v1" ||
    device.indexOf("ATOMS3 Lite C124")<0 ||
    cloudCompareVersions(version,"0.0.0")==-2||
    !cloudValidBinName(fname)||!cloudHexSha(hash)){
    cloudError="Manifiesto no válido para ATOMS3 Lite";return false;
 }
 uint32_t size=uint32_t(strtoul(bytes.c_str(),nullptr,10));
 if(size<500000UL||size>3300000UL){
   cloudError="Tamaño firmware no válido";return false;
 }
 cloudLatestVersion=version;cloudBinName=fname;cloudDigest=hash;
 cloudBinSize=size;cloudNotes=cloudJsonField(raw,"notes");
 cloudNotes.replace("\\","");cloudNotes.replace("\"","'");
 if(cloudNotes.length()>220)cloudNotes=cloudNotes.substring(0,220);
 cloudVerified=true;cloudCheckedAt=millis();
 cloudAvailable=cloudCompareVersions(version,CLOUD_CURRENT_VERSION)>0;
 cloudError=cloudAvailable?"Hay una versión nueva verificada en GitHub":"CIELO está actualizado";
 srvEvent("GITHUB",String("Comprobada versión pública ")+version+
   (cloudAvailable?" (disponible)":" (actual)"));
 return true;
}
static String cloudJsonEscape(String s){
 s.replace("\\","\\\\");s.replace("\"","\\\"");
 s.replace("\n"," ");s.replace("\r"," ");return s;
}
void cloudStatusRoute(){
 if(!authorized())return;
 String s="{\"installed\":\""+String(CLOUD_CURRENT_VERSION)+"\","
    "\"latest\":\""+cloudJsonEscape(cloudLatestVersion)+"\","
    "\"available\":"+boolStr(cloudAvailable)+","
    "\"verified\":"+boolStr(cloudVerified)+","
    "\"installing\":"+boolStr(cloudInstalling)+","
    "\"bytes\":"+String(cloudBytes)+","
    "\"size\":"+String(cloudBinSize)+","
    "\"note\":\""+cloudJsonEscape(cloudNotes)+"\","
    "\"message\":\""+cloudJsonEscape(cloudError)+"\"}";
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"application/json; charset=utf-8",s);
}
void cloudCheckRoute(){
 if(!authorized())return;
 if(cloudInstalling){web.send(409,"text/plain","Instalación en curso");return;}
 cloudReadManifest();cloudStatusRoute();
}
static bool cloudSafeToUpdate(){
 return !stormActive&&!chLiveEnabled&&!chRestorePending&&chPhase==CH_IDLE&&
  !manualMode&&!fullDemoRunning&&!wifiAttempting;
}
static void cloudFailure(const String &problem){
 cloudError=problem;cloudInstalling=false;
 srvEvent("ERROR OTA GITHUB",problem);
}
static bool cloudInstallFirmware(){
 if(!cloudVerified||!cloudAvailable||!cloudBinSize||!cloudValidBinName(cloudBinName)){
  cloudFailure("No existe una versión nueva comprobada");return false;
 }
 if(!cloudSafeToUpdate()){cloudFailure("Termina antes los ensayos y restaura Chihiros AUTO");return false;}
 if(WiFi.status()!=WL_CONNECTED||!cloudTlsClock()){cloudFailure("Falta Wi-Fi o reloj HTTPS");return false;}
 // No utilizar campos URL externos: solo origen público fijado dentro del firmware.
 String address=String(CLOUD_RAW_BASE)+cloudBinName;
 WiFiClientSecure ssl;ssl.setCACert(CIELO_GITHUB_ROOT_CA);ssl.setTimeout(12000);
 HTTPClient http;http.setTimeout(12000);http.setReuse(false);
 if(!http.begin(ssl,address)){cloudFailure("GitHub HTTPS: no se abrió el BIN");return false;}
 int code=http.GET();
 if(code!=HTTP_CODE_OK){String err=http.errorToString(code);http.end();cloudFailure("GitHub BIN: "+err+" ("+String(code)+")");return false;}
 int declared=http.getSize();
 if(declared<=0||uint32_t(declared)!=cloudBinSize){
  http.end();cloudFailure("BIN: Content-Length no coincide con manifiesto");return false;
 }
 if(!Update.begin(cloudBinSize,U_FLASH)){
  http.end();cloudFailure("No se pudo reservar partición OTA");return false;
 }
 cloudBytes=0;mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);
 mbedtls_sha256_starts_ret(&hash,0);
 WiFiClient* stream=http.getStreamPtr();
 uint8_t buffer[1536];bool good=true;uint32_t lastProgress=millis();
 while(cloudBytes<cloudBinSize){
  cieloPulse();
  size_t avail=stream->available();
  if(avail){
   size_t want=avail<sizeof(buffer)?avail:sizeof(buffer);
   uint32_t left=cloudBinSize-cloudBytes;if(want>left)want=left;
   size_t read=stream->readBytes(buffer,want);
   if(!read || Update.write(buffer,read)!=read){good=false;cloudError="Fallo al escribir OTA";break;}
   mbedtls_sha256_update_ret(&hash,buffer,read);cloudBytes+=read;lastProgress=millis();
  }else{
   if(millis()-lastProgress>14000UL){good=false;cloudError="Descarga interrumpida por timeout";break;}
   delay(5);
  }
 }
 uint8_t digest[32]={0};
 mbedtls_sha256_finish_ret(&hash,digest);mbedtls_sha256_free(&hash);
 http.end();
 if(!good || cloudBytes!=cloudBinSize){
  Update.abort();cloudFailure(cloudError.length()?cloudError:"Descarga incompleta");return false;
 }
 char hex[65]={0};const char* digits="0123456789abcdef";
 for(int i=0;i<32;i++){hex[2*i]=digits[(digest[i]>>4)&15];hex[2*i+1]=digits[digest[i]&15];}
 if(cloudDigest!=String(hex)){
  Update.abort();cloudFailure("SHA-256 incorrecto: abortada sin arrancar nueva versión");return false;
 }
 if(!Update.end(false)){
  Update.abort();cloudFailure("Imagen ESP32 inválida; no se activó");return false;
 }
 cloudError="Firmware oficial verificado, reiniciando...";
 cloudInstalling=false;cloudAvailable=false;
 srvEvent("OTA GITHUB",String("Firmware ")+cloudLatestVersion+" validado e instalado desde GitHub: "+
          String(cloudBytes)+" bytes");
 // La lógica original de 9.4 reinicia en el bucle, después de responder al navegador.
 otaRestartAt=millis()+3500UL;
 return true;
}
void cloudInstallRoute(){
 if(!authorized())return;
 if(web.arg("confirm")!="actualizar-cielo"){
  web.send(403,"text/plain","Confirmación explícita requerida");return;
 }
 if(cloudInstalling){web.send(409,"text/plain","Descarga anterior activa");return;}
 if(!cloudVerified||millis()-cloudCheckedAt>600000UL){
  web.send(409,"text/plain","Consulta GitHub de nuevo antes de actualizar");return;
 }
 cloudInstalling=true;cloudError="Descargando BIN oficial por HTTPS...";
 bool done=cloudInstallFirmware();
 web.sendHeader("Cache-Control","no-store");
 web.send(done?200:422,"text/plain; charset=utf-8",cloudError);
}
