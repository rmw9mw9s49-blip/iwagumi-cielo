/*
 * IWAGUMI CIELO - firmware estable 2026-10-17
 * Basado en el programa de control manual comprobado fisicamente.
 * ATOMS3 Lite C124 / ESP32-S3 8MB DIO80.
 * Arranque observable: LED rojo -> verde al levantar el AP -> azul con BLE.
 * NO activa ni apaga Pez Verde sin hora valida.
 * Bluetooth ELK-BLEDOB FFF0/FFF3. ON, COLOR, BRILLO, OFF separados.
 * Chihiros: pruebas opt-in, 8 s manual y curva CIELO limitada a 90 s; restaurar My Chihiros AUTO.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <esp_system.h>
#include <WebServer.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Update.h>
#include <mbedtls/sha256.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include <time.h>
#include <sys/time.h>
#include <esp32-hal-rgb-led.h>
#include "../src/schedule_v94.h"
#include "../chihiros_experimental/chihiros_protocol.h"
#include "../src/ui_v953.h"
#include "../src/ui_v9_icon.h"

static const char *AP_NAME="Iwagumi-RGB";
static const char *AP_PASS="AcuarioRGB26!";
static const char *MADRID_TZ="CET-1CEST,M3.5.0/2,M10.5.0/3";
static const BLEUUID SERVICE_ID("0000fff0-0000-1000-8000-00805f9b34fb");
static const BLEUUID CHARACTERISTIC_ID("0000fff3-0000-1000-8000-00805f9b34fb");
static const uint8_t POWER_ON[9]={0x7E,0x07,0x04,0xFF,0x00,0x01,0x02,0x01,0xEF};
static const uint8_t POWER_OFF[9]={0x7E,0x07,0x04,0x00,0x00,0x00,0x02,0x01,0xEF};
static const uint32_t RETRY_BLE_MS=30000;
static const uint32_t CH_LIVE_PERIOD_MS=4000UL; // Objetivo: evaluar cada cuatro segundos.
static const uint32_t CH_LIVE_HEARTBEAT_MS=60000UL; // Mantener enlace en mesetas.
static const uint32_t CH_EVENING_PERIOD_MS=2000UL; // Evaluacion objetivo 2s.
static const uint32_t CH_EVENING_STOP_SEC=23UL*3600UL+5UL*60UL; // Terminar 23:05.
bool chEveningEnabled=false; // Activacion opt-in hoy, NUNCA en NVS.
uint32_t chEveningChecks=0,chEveningSends=0,chEveningFrames=0,chEveningErrors=0,chEveningLastGap=0,chEveningMaxGap=0,chEveningLastStart=0;
uint8_t chFramePauseMs=90;
String chEveningStatus="Disponible. Requiere activar para la noche.";
// Tormenta opt-in, no guardada en NVS; Chihiros AUTO se recupera en reinicio.
bool stormActive=false;uint32_t stormStarted=0,stormPezLast=0,stormChiLast=0;
uint32_t stormChiWrites=0,stormPezWrites=0;
uint8_t stormLastLightning=0;bool stormWasFlash=false;
String stormStatus="Disponible. Inicio solo manual y retorno tras 10 minutos.";
static const uint32_t STORM_DURATION_MS=600000UL;
static const uint32_t STORM_PEZ_PERIOD_MS=20000UL;
static const uint32_t STORM_CHI_PERIOD_MS=2000UL;
// Registro limitado en RAM. Solo se escribe NVS al inicio y al terminar (NO cada 2s).
static const uint8_t STORM_EVENT_CAP=32;
String stormEvents[STORM_EVENT_CAP];
uint8_t stormEventCount=0;
String stormRunDate,stormEndDate,stormEndReason,stormLastReport;
uint32_t stormRunNumber=0,stormElapsedMs=0,stormMinHeap=0;
uint32_t stormPezAttempts=0,stormPezSkipped=0,stormPezFailures=0;
uint32_t stormChiReconnections=0,stormChiSkipped=0,stormChiFailures=0;
uint32_t stormChiLastGapMs=0,stormChiMaxGapMs=0,stormChiLastTxMs=0,stormChiMaxTxMs=0;
uint32_t stormLastChiStartMs=0,stormLastMinuteLogged=0;
bool stormPendingRestore=false,stormPezRestored=false,stormChiAutoSent=false;
bool stormHadError=false,stormReportSaved=false;
bool chLiveEnabled=false; // Nunca activar control continuo automaticamente tras reiniciar.
uint32_t chLiveLastCheck=0,chLiveLastSent=0,chLiveWrites=0,chLiveFailures=0;
uint8_t chLiveR=0,chLiveG=0,chLiveB=0;
bool chLiveHasSample=false;
static const uint32_t CH_LIVE_TRIAL_MS=90000UL; // Ensayo curva diaria 90s.
static const uint32_t CH_DIM_TEST_MS=120000UL; // Ensayo separado de intensidad 2min.
static const uint32_t CH_DIM_STEP_MS=2000UL; // Objetivo 2s, BLE puede tardar mas.
uint32_t chLiveStarted=0;
bool chRampTest=false; // SOLO prueba voluntaria; nunca se guarda en NVS.
uint8_t chRampBaseR=0,chRampBaseG=0,chRampBaseB=0;
uint32_t chRampWritesAtStart=0;
uint32_t chRampPreviousSendStart=0,chRampGapMs=0,chRampGapMaxMs=0;
enum ChTestKind:uint8_t{CT_NONE=0,CT_RECONNECT=1,CT_FIXED=2,CT_RED=3,CT_SMALL=4,CT_LARGE=5,CT_CURVE=6};
ChTestKind chTest=CT_NONE,chLastTest=CT_NONE;
uint32_t chTestStarted=0,chLastCheck=0,chLastStart=0;
uint32_t chTxCount=0,chConnectCount=0,chFrameCount=0,chTestErrorCount=0;
uint32_t chGapMs=0,chGapMaxMs=0,chTxMs=0,chTxMaxMs=0,chAutoAttempts=0;
String chLastSummary="Sin ensayos";
String chTestReports[7]; // Historial de seis pruebas en RAM; nunca modifica curvas NVS.

static const uint32_t SEND_INTERVAL_MS=4000;
static const uint32_t HEARTBEAT_MS=240000;
static const uint32_t WIFI_CONNECT_TIMEOUT_MS=12000;
static const uint32_t PREVIEW_DURATION_MS=20000;
static const uint32_t FULL_DEMO_MS=120000UL;

WebServer web(80);
Preferences preferences;
BLEScan *scanner=nullptr;
BLEClient *client=nullptr;
BLERemoteCharacteristic *tx=nullptr;
BLEAdvertisedDevice *cachedDevice=nullptr;
bool bleLastOK=false;
uint32_t txFrames=0,txBatches=0,lastTxAt=0,bleFailures=0;
String txStatus="Sin envios todavia";
LightPoint cieloSchedulePoints[MAX_POINTS];
size_t curveCount=DEFAULT_POINT_COUNT;
LightState lastState={0,0,0,0,false};
LightState manualState={0,0,0,0,false};
bool powerKnown=false, powerIsOn=false, manualMode=false, ntpStarted=false;
bool wifiApOk=false,wifiAttempting=false,wifiFailed=false;
// Conexiones de casa experimentales: no se reintentan tras reinicio.
bool fullDemoRunning=false;
uint32_t fullDemoStarted=0;
LightPoint fullDemoCurve[MAX_POINTS];
size_t fullDemoCount=0;
uint16_t fullDemoMinute=0;
String fullDemoMessage="Preparado";
uint32_t wifiAttemptStart=0;
String wifiStatus="Solo red local; router desactivado al reiniciar";
uint32_t lastBleAttempt=0,lastTick=0,lastSent=0,lastWifiAttempt=0,manualUntil=0;
String wifiSsid,wifiPass,bleError="Sin sincronizar hora",fwError="OK";
// 9.1: Provisioning Wi-Fi diferido: el AP arranca SIEMPRE antes de tocar el router.
bool wifiConnectPending=false,wifiTryingSaved=false,wifiMdnsUp=false;
uint32_t wifiPendingAt=0;
uint8_t homeFailCount=0;
bool homeSaved=false;
// 9.5.3: reintentos domésticos limitados y espaciados, AP siempre recuperable.
static uint32_t wifiRecoveryAfter=0;
static uint8_t wifiRecoveryAttempts=0;
static const uint8_t WIFI_AUTO_RECOVERY_LIMIT=3;
static const uint32_t WIFI_AUTO_RECOVERY_DELAY_MS=1800000UL;
volatile uint8_t wifiEventReason=0;
uint8_t wifiFailureReason=0;
uint16_t wifiAttemptCounter=0;
String wifiLastResult="Sin probar";
// Se graba ANTES de cambiar modo WiFi, sobrevive a un reset panic 4.
// No almacenamos las contrasenas de intentos fallidos.
String wifiStage="No probada";
uint32_t wifiAttemptSerial=0, wifiBootSerial=0;
void wifiMark(const char *stage,const char *result){
  wifiStage=String(stage);wifiLastResult=String(result);
  preferences.putString("wfStage",wifiStage);
  preferences.putString("wfResult",wifiLastResult);
}

void observeWifi(WiFiEvent_t event,WiFiEventInfo_t info){if(event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED)wifiEventReason=info.wifi_sta_disconnected.reason;}
// CHIHIROS EXPERIMENTAL: no automatizar horarios, solo ensayo diurno 7 pasos.
// Una marca persistente fuerza recuperar AUTO tras cualquier reinicio.
BLEClient *chClient=nullptr;
BLEAdvertisedDevice *chTarget=nullptr;
BLERemoteCharacteristic *chTx=nullptr;
enum ChPhase:uint8_t{CH_IDLE,CH_RAMP,CH_RESTORE,CH_PREVIEW};
ChPhase chPhase=CH_IDLE;
uint32_t chLastStep=0,chRetryAfter=0;
uint8_t chStep=0;
uint8_t chRed=1,chGreen=0,chBlue=0;
uint32_t chHoldUntil=0;
bool chPreviewSent=false;
static const uint32_t CH_PREVIEW_MS=8000UL;
uint16_t chMessageId=0x0030;
bool chRestorePending=false;
String chStatus="Prueba Chihiros aun no iniciada";
uint32_t chWriteFrames=0,chFailures=0;
void switchToLocalOnly();
void beginHomeWifi();
bool connectBackground();
void applyState(const LightState &desired);
void chihirosTick(uint32_t now);
void chLiveEnable();
void chRampDemoEnable();
void chDiagnosticStart();
void chEveningEnable();
void chEveningDisable();
void chEveningTick(uint32_t now);
void pez93Apply();
void pez93Restore();
void pez931Apply();
void pez931Restore();
void chi931Apply();
void chi931Restore();
void stormStart();
void stormStop();
void stormTick(uint32_t now);
void stormFinish(const char* why);
void stormLog(const String &message);
String stormReportText();
void stormReportEndpoint();
void stormReportSave();
void srvInit();
void srvTick();
void srvEvent(const String&,const String&);
void srvReportRoute();
void srvDownloadRoute();
void srvStatusRoute();
void otaPairRoute();
void otaUploadHandler();
void otaUploadComplete();
void cloudStatusRoute();
void cloudCheckRoute();
void cloudInstallRoute();
void cieloEnter(uint32_t phase);
void cieloLeave();
void cieloPulse();
void cieloStabilityBoot();
void cieloHealthRoute();
void cielo95ReportRoute();
void cielo95CloudStatusRoute();
void cielo95CloudSetupRoute();
void cielo95CloudDisableRoute();
void cielo95CloudSyncRoute();
void pez94Apply();
void pez94Restore();
void chLiveDisable();
void chLiveTick(uint32_t now);

void led(uint8_t r,uint8_t g,uint8_t b){neopixelWrite(35,r,g,b);}
struct ChiPoint{uint16_t minute;uint8_t r,g,b;};
static const uint8_t CH_MAX=32;
const ChiPoint CH_ORIGINAL[17]={{870,0,0,0},{880,4,3,1},{890,9,7,2},{900,18,14,5},{910,30,25,10},{920,51,45,29},{930,65,60,55},{940,70,65,60},{1310,70,65,60},{1320,65,60,55},{1330,61,50,29},{1340,56,41,15},{1350,48,27,8},{1360,37,15,2},{1370,22,5,0},{1380,1,1,2},{1440,0,0,0}};
// Curva original My Chihiros conservada para reversibilidad.
static const ChiPoint CH_AURORA_931[]={
  {870,0,0,0},
  {880,4,1,6},
  {890,9,3,12},
  {900,18,6,19},
  {910,30,13,25},
  {920,51,36,40},
  {930,65,56,55},
  {940,70,65,60},
  {1270,70,65,60},
  {1280,69,64,59},
  {1290,68,63,57},
  {1300,67,60,52},
  {1310,65,57,44},
  {1320,61,51,35},
  {1330,57,44,26},
  {1340,52,36,18},
  {1350,46,27,9},
  {1360,35,15,3},
  {1370,20,5,1},
  {1380,1,1,2},
  {1440,0,0,0}
};
static const size_t CH_AURORA_COUNT=sizeof(CH_AURORA_931)/sizeof(CH_AURORA_931[0]);
ChiPoint chiCurve[CH_MAX];size_t chiCurveCount=17;
bool clockValid(){return time(nullptr)>1780000000;}
bool bleConnected(){return client && client->isConnected() && tx && tx->canWriteNoResponse();}
bool authorized(){return true;} // Panel local sin inicio de sesion (LAN/AP con clave Wi-Fi)
String boolStr(bool v){return v?"true":"false";}
uint32_t secondOfDay(){
  time_t n=time(nullptr); struct tm t;localtime_r(&n,&t);
  return uint32_t(t.tm_hour)*3600+uint32_t(t.tm_min)*60+t.tm_sec;
}
String clockString(){
  if(!clockValid())return "SIN HORA";
  time_t n=time(nullptr);struct tm t;localtime_r(&n,&t);
  char buf[32];strftime(buf,sizeof(buf),"%d/%m/%Y %H:%M:%S",&t);return String(buf);
}
String serializeCurve(){
  String s;s.reserve(curveCount*22);
  for(size_t i=0;i<curveCount;i++){
    if(i)s+=';';
    s+=String(cieloSchedulePoints[i].minute)+","+String(cieloSchedulePoints[i].r)+","+String(cieloSchedulePoints[i].g)+","+String(cieloSchedulePoints[i].b)+","+String(cieloSchedulePoints[i].brightness);
  }
  return s;
}
bool parseCurve(const String &input,LightPoint *out,size_t &count){
  count=0;
  if(input.length()<14||input.length()>1024)return false;
  int pos=0;
  while(pos<input.length() && count<MAX_POINTS){
    int end=input.indexOf(';',pos);if(end<0)end=input.length();
    String token=input.substring(pos,end);
    int m,r,g,b,bright; char extra;
    if(sscanf(token.c_str(),"%d,%d,%d,%d,%d%c",&m,&r,&g,&b,&bright,&extra)!=5)return false;
    if(m<0||m>1440||r<0||r>255||g<0||g>255||b<0||b>255||bright<0||bright>100)return false;
    out[count++]={(uint16_t)m,(uint8_t)r,(uint8_t)g,(uint8_t)b,(uint8_t)bright};
    pos=end+1;
  }
  if(pos<input.length())return false;
  return scheduleValid(out,count);
}
// Migración única solicitada por usuario: el perfil intenso pasa a ser el predeterminado
// incluso si hay curva pre-9.5 en NVS. Guardar copia para recuperación manual,
// nunca repetir migración en arranques futuros (permite editar libremente).
void cielo95MigrateIntensePreset(){
 if(preferences.getBool("c95IntenseReady",false))return;
 const String prior=serializeCurve();
 if(prior.length()>0 && preferences.getString("c95PreviousCurve","").length()==0){
   if(preferences.putString("c95PreviousCurve",prior)==0){
     srvEvent("CURVA_ERROR","No se pudo respaldar la curva previa; migración cancelada");
     return;
   }
 }
 const size_t previousCount=curveCount;
 LightPoint previous[MAX_POINTS];
 for(size_t i=0;i<previousCount;i++)previous[i]=cieloSchedulePoints[i];
 curveCount=DEFAULT_POINT_COUNT;
 for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=DEFAULT_POINTS[i];
 if(preferences.putString("curve31",serializeCurve())==0){
   curveCount=previousCount;
   for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=previous[i];
   srvEvent("CURVA_ERROR","No se pudo guardar cielo intenso; se mantuvo curva anterior");
   return;
 }
 preferences.putBool("c95IntenseReady",true);
 preferences.putBool("pez94Active",true);
 lastTick=0;
 srvEvent("CURVA","CIELO 9.5: cielo intenso predeterminado; curva previa respaldada");
}
void loadCurve(){
  curveCount=DEFAULT_POINT_COUNT;
  for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=DEFAULT_POINTS[i];
  String stored=preferences.getString("curve31","");
  LightPoint loaded[MAX_POINTS];size_t n=0;
  if(parseCurve(stored,loaded,n)){
    curveCount=n;for(size_t i=0;i<n;i++)cieloSchedulePoints[i]=loaded[i];
  }
}
String serializeChiCurve(){
 String s;s.reserve(chiCurveCount*18);
 for(size_t i=0;i<chiCurveCount;i++){if(i)s+=';';s+=String(chiCurve[i].minute)+","+String(chiCurve[i].r)+","+String(chiCurve[i].g)+","+String(chiCurve[i].b);}return s;
}
bool parseChiCurve(const String &str,ChiPoint*out,size_t &n){
 n=0;if(str.length()<24||str.length()>1024)return false;
 int pos=0;while(pos<str.length()){
  if(n==CH_MAX)return false;
  int end=str.indexOf(';',pos);if(end<0)end=str.length();
  int m,r,g,b;char extra;
  if(sscanf(str.substring(pos,end).c_str(),"%d,%d,%d,%d%c",&m,&r,&g,&b,&extra)!=4)return false;
  if(m<0||m>1440||r<0||r>100||g<0||g>100||b<0||b>100)return false;
  if(n>0&&m<=out[n-1].minute)return false;
  out[n++]={(uint16_t)m,(uint8_t)r,(uint8_t)g,(uint8_t)b};pos=end+1;
 }
 return n>=2&&out[n-1].minute==1440&&out[n-1].r==0&&out[n-1].g==0&&out[n-1].b==0;
}
void loadChiCurve(){
 chiCurveCount=17;for(size_t i=0;i<17;i++)chiCurve[i]=CH_ORIGINAL[i];
 ChiPoint c[CH_MAX];size_t n=0;
 if(parseChiCurve(preferences.getString("chCurveDraft",""),c,n)){
  chiCurveCount=n;for(size_t i=0;i<n;i++)chiCurve[i]=c[i];
 }
}
void saveChiCurve(){
 if(!authorized())return;
 if(chLiveEnabled){web.send(409,"text/plain; charset=utf-8","Deten primero el control continuo de Chihiros antes de editar la curva activa.");return;}
 ChiPoint c[CH_MAX];size_t n=0;
 if(!web.hasArg("points")||!parseChiCurve(web.arg("points"),c,n)){
  web.send(400,"text/plain; charset=utf-8","Curva Chihiros invalida; ultimo punto 24:00 con RGB 0.");return;
 }
 if(preferences.putString("chCurveDraft",web.arg("points"))==0){
  web.send(500,"text/plain","No se pudo guardar en memoria.");return;
 }
 chiCurveCount=n;for(size_t i=0;i<n;i++)chiCurve[i]=c[i];
 web.send(200,"text/plain; charset=utf-8","Borrador Chihiros guardado en ATOM; NO cambia AUTO de My Chihiros.");
}
void resetChiCurve(){
 if(!authorized())return;
 if(chLiveEnabled){web.send(409,"text/plain; charset=utf-8","Deten primero el control continuo de Chihiros.");return;}
 preferences.remove("chCurveDraft");loadChiCurve();
 web.send(200,"text/plain; charset=utf-8","Curva original Chihiros restaurada como borrador.");
}
void status(){
  if(!authorized())return;
  bool sta=WiFi.status()==WL_CONNECTED;
  String s="{\"ble\":"+boolStr(bleLastOK);
  s+=",\"clockValid\":"+boolStr(clockValid())+",\"clock\":\""+clockString()+"\"";
  s+=",\"wifi\":"+boolStr(sta)+",\"ip\":\""+WiFi.softAPIP().toString()+"\"";
  s+=",\"wifiStatus\":\""+wifiStatus+"\",\"wifiConnecting\":"+boolStr(wifiAttempting || wifiConnectPending);
  s+=",\"wifiSaved\":"+boolStr(homeSaved);
  s+=",\"homeIp\":\""+(sta?WiFi.localIP().toString():String(""))+"\"";
  s+=",\"wifiRecovery\":\""+WiFi.softAPIP().toString()+"\"";
  s+=",\"wifiLastResult\":\""+wifiLastResult+"\"";
  s+=",\"wifiReason\":"+String(wifiFailureReason?wifiFailureReason:wifiEventReason);
  s+=",\"wifiAttempts\":"+String(wifiAttemptCounter);
  s+=",\"wifiStage\":\""+wifiStage+"\"";
  s+=",\"wifiAttemptSerial\":"+String(wifiAttemptSerial);
  s+=",\"wifiBootSerial\":"+String(wifiBootSerial);
  s+=",\"wifiHeap\":"+String(ESP.getFreeHeap());
  s+=",\"wifiUptime\":"+String(millis()/1000);
  s+=",\"wifiStoredReason\":"+String(preferences.getUChar("wfReason",0));
  s+=",\"bootReason\":"+String(int(esp_reset_reason()));
  s+=",\"manual\":"+boolStr(manualMode)+",\"power\":"+boolStr(powerIsOn);
  s+=",\"previewSeconds\":"+String(manualMode && manualUntil>millis()?(manualUntil-millis()+999)/1000:0);
  s+=",\"fullDemo\":"+boolStr(fullDemoRunning)+",\"fullDemoMinute\":"+String(fullDemoMinute);
  s+=",\"fullDemoSeconds\":"+String(fullDemoRunning?(FULL_DEMO_MS-(millis()-fullDemoStarted))/1000:0);
  s+=",\"fullDemoMessage\":\""+fullDemoMessage+"\"";
  s+=",\"bleError\":\""+bleError+"\"";
  s+=",\"bleLive\":"+boolStr(bleConnected());
  s+=",\"txFrames\":"+String(txFrames)+",\"txBatches\":"+String(txBatches);
  s+=",\"txAge\":"+String(lastTxAt?(millis()-lastTxAt)/1000:0)+",\"txStatus\":\""+txStatus+"\"";
  s+=",\"bleFailures\":"+String(bleFailures);
  s+=",\"chStatus\":\""+chStatus+"\"";
  s+=",\"chActive\":"+boolStr(chPhase!=CH_IDLE || chRestorePending);
  s+=",\"chContinuous\":"+boolStr(chLiveEnabled);
  s+=",\"chEvening\":"+boolStr(chEveningEnabled);
  s+=",\"storm\":"+boolStr(stormActive);
  s+=",\"stormStatus\":\""+stormStatus+"\"";
  s+=",\"stormSeconds\":"+String(stormActive?(millis()-stormStarted)/1000UL:0);
  s+=",\"stormLeft\":"+String(stormActive&&millis()-stormStarted<STORM_DURATION_MS?(STORM_DURATION_MS-(millis()-stormStarted)+999)/1000:0);
  s+=",\"stormPezWrites\":"+String(stormPezWrites);
  s+=",\"stormChiWrites\":"+String(stormChiWrites);
  s+=",\"stormPezFailures\":"+String(stormPezFailures);
  s+=",\"stormChiFailures\":"+String(stormChiFailures);
  s+=",\"stormChiReconnections\":"+String(stormChiReconnections);
  s+=",\"stormChiMaxGapMs\":"+String(stormChiMaxGapMs);
  s+=",\"stormChiMaxTxMs\":"+String(stormChiMaxTxMs);
  s+=",\"stormMinHeap\":"+String(stormMinHeap);
  s+=",\"stormPendingRestore\":"+boolStr(stormPendingRestore);
  s+=",\"stormPezRestored\":"+boolStr(stormPezRestored);
  s+=",\"stormChiAutoSent\":"+boolStr(stormChiAutoSent);
  s+=",\"stormLightning\":"+String(stormLastLightning);
  s+=",\"chEveningStatus\":\""+chEveningStatus+"\"";
  s+=",\"chEveningChecks\":"+String(chEveningChecks);
  s+=",\"chEveningSends\":"+String(chEveningSends);
  s+=",\"chEveningFrames\":"+String(chEveningFrames);
  s+=",\"chEveningErrors\":"+String(chEveningErrors);
  s+=",\"chEveningLastGap\":"+String(chEveningLastGap);
  s+=",\"chEveningMaxGap\":"+String(chEveningMaxGap);
  s+=",\"pez93Active\":"+boolStr(preferences.getBool("pez93Active",false));
  s+=",\"pez93Backup\":"+boolStr(preferences.getString("pez93Backup","").length()>0);
  s+=",\"pez931Active\":"+boolStr(preferences.getBool("pez931Active",false));
  s+=",\"pez931Backup\":"+boolStr(preferences.getString("pez931Backup","").length()>0);
  s+=",\"chi931Active\":"+boolStr(preferences.getBool("chi931Active",false));
  s+=",\"chi931Backup\":"+boolStr(preferences.getString("chi931Backup","").length()>0);
  s+=",\"chTest\":"+String(int(chTest))+",\"chLastTest\":"+String(int(chLastTest));
  s+=",\"chTxCount\":"+String(chTxCount)+",\"chConnectCount\":"+String(chConnectCount);
  s+=",\"chFrameCount\":"+String(chFrameCount)+",\"chTestErrorCount\":"+String(chTestErrorCount);
  s+=",\"chGapMs\":"+String(chGapMs)+",\"chGapMaxMs\":"+String(chGapMaxMs);
  s+=",\"chTxMs\":"+String(chTxMs)+",\"chTxMaxMs\":"+String(chTxMaxMs);
  s+=",\"chAutoAttempts\":"+String(chAutoAttempts);
  s+=",\"chLastSummary\":\""+chLastSummary+"\"";
  s+=",\"chReports\":[";
  for(int i=1;i<=6;i++){if(i>1)s+=",";s+="\""+chTestReports[i]+"\"";}
  s+="]";
  s+=",\"chLiveWrites\":"+String(chLiveWrites)+",\"chLiveFailures\":"+String(chLiveFailures);
  s+=",\"chLiveRgb\":["+String(chLiveR)+","+String(chLiveG)+","+String(chLiveB)+"]";
  s+=",\"chLiveAge\":"+String(chLiveLastSent?(millis()-chLiveLastSent)/1000:0);
  uint32_t dur=chTest==CT_RECONNECT||chTest==CT_FIXED?45000UL:chTest==CT_RED?65000UL:chTest==CT_SMALL?90000UL:chTest==CT_LARGE?120000UL:90000UL;
  s+=",\"chLiveSecondsLeft\":"+String(chLiveEnabled&&!chEveningEnabled&&millis()-chTestStarted<dur?(dur-(millis()-chTestStarted)+999)/1000:0);
  s+=",\"chFrames\":"+String(chWriteFrames)+",\"chFailures\":"+String(chFailures);
  s+=",\"rgb\":["+String(lastState.r)+","+String(lastState.g)+","+String(lastState.b)+"]";
  s+=",\"brightness\":"+String(lastState.brightness);
  s+=",\"points\":\""+serializeCurve()+"\"";
  s+=",\"chiPoints\":\""+serializeChiCurve()+"\"}";
  web.send(200,"application/json; charset=utf-8",s);
}
void saveCurve(){
  if(!authorized())return;
  LightPoint temp[MAX_POINTS];size_t n=0;
  if(stormActive){web.send(409,"text/plain","Termina tormenta antes de guardar.");return;}
  if(!web.hasArg("points") || !parseCurve(web.arg("points"),temp,n)){
    web.send(400,"text/plain; charset=utf-8","Curva invalida; comprueba orden, horas y apagado 24:00.");return;
  }
  for(size_t i=0;i<n;i++)cieloSchedulePoints[i]=temp[i];
  curveCount=n;
  preferences.putString("curve31",serializeCurve());
  lastTick=0;web.send(200,"text/plain; charset=utf-8","Curva guardada en IWAGUMI CIELO.");
}
void resetCurve(){
  if(!authorized())return;
  preferences.remove("curve31");
  loadCurve();
  lastTick=0;
  web.send(200,"text/plain","Restaurados los 28 puntos de la curva original.");
}
void setClock(){
  if(!authorized())return;
  if(!web.hasArg("epoch")){web.send(400,"text/plain","Hora ausente.");return;}
  unsigned long t=strtoul(web.arg("epoch").c_str(),nullptr,10);
  if(t<1780000000UL){web.send(400,"text/plain","Fecha no valida.");return;}
  struct timeval tv={(time_t)t,0};
  settimeofday(&tv,nullptr);
  lastTick=0;lastBleAttempt=millis()-RETRY_BLE_MS;
  web.send(200,"text/plain","Hora sincronizada desde el iPhone.");
  Serial.println("[CLOCK] "+clockString());
}

// Wi-Fi de casa 9.1: nunca bloquear el arranque ni la red de emergencia.
void switchToLocalOnly(){
  if(wifiMdnsUp){MDNS.end();wifiMdnsUp=false;}
  wifiAttempting=false;wifiConnectPending=false;wifiTryingSaved=false;ntpStarted=false;
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false,false);
  delay(40);
  WiFi.mode(WIFI_AP);WiFi.setSleep(true);
  wifiApOk=WiFi.softAP(AP_NAME,AP_PASS,1,0,2);
  wifiStatus=wifiApOk?"Red Iwagumi-RGB recuperada":"Error al restaurar red local";
  if(homeSaved && homeFailCount>0 && wifiRecoveryAttempts<WIFI_AUTO_RECOVERY_LIMIT)
    wifiRecoveryAfter=millis()+WIFI_AUTO_RECOVERY_DELAY_MS;
  Serial.println("[WIFI] Retroceso a modo AP (sin reintentos): "+wifiStatus);
}
void beginHomeWifi(){
  if(!wifiSsid.length()||wifiAttempting)return;
  // La peticion HTTP ya fue respondida; iOS puede perder temporalmente Iwagumi-RGB.
  wifiConnectPending=false;
  wifiAttempting=true;wifiAttemptStart=millis();
  wifiEventReason=0;wifiFailureReason=0;wifiAttemptCounter++;
  wifiAttemptSerial++;preferences.putUInt("wfSerial",wifiAttemptSerial);
  wifiMark("ANTES_AP_STA","En curso");
  wifiFailed=false;wifiStatus="Conectando al router (maximo 12 s)";
  WiFi.setAutoReconnect(false);
  // ESP-IDF Wi-Fi+Bluetooth coex aborta con WIFI_PS_NONE (setSleep(false)).
  // Establecer explicitamente WIFI_PS_MIN_MODEM ANTES de WIFI_AP_STA.
  wifiMark("ANTES_MODO_AHORRO_WIFI","En curso");
  bool powerSaveOk=WiFi.setSleep(true);
  wifiMark(powerSaveOk?"AHORRO_WIFI_ACTIVO":"AHORRO_WIFI_NO_CONFIRMADO","En curso");
  // Capturas 9.2.1: PANIC tras el modo AP_STA, antes de WiFi.begin.
  // IMPORTANTE: ahorro modem MIN_MODEM requerido al coexistir ESP32-S3 Wi-Fi + BLE.
  // mDNS permanece configurado de forma independiente tras conectar.
  wifiMark("ANTES_AP_STA_LLAMADA","En curso");
  bool modeOk=WiFi.mode(WIFI_AP_STA);
  wifiMark("DESPUES_AP_STA_LLAMADA","En curso");
  // Reafirmar ahorro MODEM despues del cambio de modo, antes de STA begin.
  bool sleepAfterMode=WiFi.setSleep(true);
  wifiMark(sleepAfterMode?"AHORRO_WIFI_AP_STA_OK":"AHORRO_WIFI_AP_STA_FALLO","En curso");
  if(!modeOk){
    wifiFailureReason=0;
    wifiMark("ERROR_MODO_AP_STA","Fallida");
    wifiFailed=true;switchToLocalOnly();return;
  }
  wifiMark("ANTES_WIFI_BEGIN","En curso");
  WiFi.begin(wifiSsid.c_str(),wifiPass.c_str());
  wifiMark("WIFI_BEGIN_TERMINADO","En curso");
  Serial.println("[WIFI] Intentando router con 12 s de seguridad (no se registra clave)");
}
void setWifi(){
  if(!authorized())return;
  if(wifiAttempting||wifiConnectPending){web.send(409,"text/plain","Ya hay una conexion Wi-Fi en curso.");return;}
  if(chPhase!=CH_IDLE||chRestorePending||chLiveEnabled||manualMode||fullDemoRunning){
    web.send(409,"text/plain; charset=utf-8","Termina primero la prueba de luces y recupera AUTO.");return;
  }
  String ssid=web.arg("ssid"),pw=web.arg("password");ssid.trim();
  if(ssid.length()<1||ssid.length()>32||pw.length()<8||pw.length()>63){
    web.send(400,"text/plain; charset=utf-8","Wi-Fi 2,4 GHz: nombre 1-32 y clave 8-63 caracteres.");return;
  }
  if(ssid==AP_NAME){web.send(400,"text/plain","Introduce la red de casa, no Iwagumi-RGB.");return;}
  wifiSsid=ssid;wifiPass=pw;wifiTryingSaved=false;wifiFailed=false;
  // Retrasar el cambio 2,5 s para cerrar la respuesta HTTP de Safari.
  wifiConnectPending=true;wifiPendingAt=millis()+2500UL;
  wifiStatus="Cambio de red programado en 2,5 segundos";
  wifiMark("SOLICITUD_HTTP_RECIBIDA","Pendiente");
  web.send(202,"text/plain; charset=utf-8","Prueba Wi-Fi iniciada: puede desconectarse Iwagumi-RGB durante 12 s. Si falla, reconecta a Iwagumi-RGB. Si conecta, usa http://iwagumi-cielo.local/ desde el Wi-Fi de casa.");
}
void forgetWifi(){
  if(!authorized())return;
  preferences.remove("homeSsid");preferences.remove("homePass");preferences.remove("homeFail");
  homeSaved=false;homeFailCount=0;wifiSsid="";wifiPass="";wifiLastResult="Red olvidada";wifiFailureReason=0;
  wifiMark("RED_OLVIDADA","Red olvidada");preferences.putUChar("wfReason",0);
  web.send(200,"text/plain; charset=utf-8","Red domestica olvidada. Volviendo a Iwagumi-RGB.");
  delay(100);switchToLocalOnly();
}
void setManual(){
  if(!authorized())return;
  if(web.arg("mode")=="auto"){
    manualMode=false;fullDemoRunning=false;lastTick=0;web.send(200,"text/plain","Modo automatico reanudado.");return;
  }
  if(stormActive || fullDemoRunning || chPhase!=CH_IDLE || chRestorePending){web.send(409,"text/plain","Deten antes la demostracion de 24h o prueba Chihiros.");return;}
  if(!clockValid() || web.arg("confirm")!="daytime"){
    web.send(403,"text/plain","Sincroniza la hora y confirma expresamente cada prueba real.");return;
  }
  if(!web.hasArg("r")||!web.hasArg("g")||!web.hasArg("b")||!web.hasArg("bright")){
    web.send(400,"text/plain","Faltan parametros.");return;
  }
  int r=web.arg("r").toInt(),g=web.arg("g").toInt(),b=web.arg("b").toInt(),bright=web.arg("bright").toInt();
  if(r<0||r>255||g<0||g>255||b<0||b>255||bright<0||bright>100){
    web.send(400,"text/plain","Valores fuera de rango.");return;
  }
  manualState={(uint8_t)r,(uint8_t)g,(uint8_t)b,(uint8_t)bright,bright>0&&(r+g+b)>0};
  bool fromSimulator=(web.arg("source")=="sim");
  manualMode=true;manualUntil=millis()+(fromSimulator?PREVIEW_DURATION_MS:30000);lastTick=0;
  web.send(200,"text/plain",fromSimulator?"Vista fisica de 20 segundos; despues AUTO.":"Prueba manual activada durante 30 segundos.");
}

void reapplyCurrent(){
  if(!authorized())return;
  if(!clockValid()){web.send(409,"text/plain","Primero sincroniza hora");return;}
  if(stormActive||fullDemoRunning||manualMode){web.send(409,"text/plain","Deten tormenta/simulacion y vuelve a AUTO");return;}
  lastSent=0;lastTick=0;
  txStatus="Reenvio solicitado; pendiente del siguiente ciclo";
  web.send(200,"text/plain; charset=utf-8","Reenvio del RGB y brillo actuales solicitado. Comprueba contador Tx.");
}
void startFullDemo(){
  if(!authorized())return;
  if(!clockValid() || web.arg("confirm")!="anyhour"){
    web.send(403,"text/plain; charset=utf-8","Sincroniza reloj y confirma una sola demostracion de 24h, tambien de noche.");return;
  }
  if(chPhase!=CH_IDLE || chRestorePending){web.send(409,"text/plain","Chihiros esta en prueba; recupera AUTO antes.");return;}
  if(!bleLastOK && !connectBackground()){web.send(503,"text/plain; charset=utf-8","No se puede conectar ahora con Pez Verde.");return;}
  if(bleConnected()){client->disconnect();tx=nullptr;}
  if(fullDemoRunning){web.send(409,"text/plain","Ya se esta reproduciendo la curva.");return;}
  if(!web.hasArg("points")){web.send(400,"text/plain","Falta la curva que quieres probar.");return;}
  size_t count=0;
  if(!parseCurve(web.arg("points"),fullDemoCurve,count)){
    web.send(400,"text/plain; charset=utf-8","Curva de simulacion invalida.");return;
  }
  fullDemoCount=count;
  manualMode=false;
  fullDemoRunning=true;
  fullDemoStarted=millis();
  fullDemoMinute=0;
  fullDemoMessage="Reproduciendo 24 h en 120 s (noche comprimida)";
  lastTick=0;
  Serial.println("[DEMO] Comienza recorrido fisico de 24 horas");
  web.send(200,"text/plain; charset=utf-8","Demostracion de toda la curva iniciada: 120 segundos. Puedes detenerla en cualquier momento.");
}
void stopFullDemo(){
  if(!authorized())return;
  fullDemoRunning=false;
  fullDemoMessage="Detenida; programacion normal";
  lastTick=0;
  web.send(200,"text/plain; charset=utf-8","Demostracion detenida. Restaurando AUTO.");
}
void tickFullDemo(uint32_t now){
  if(!fullDemoRunning)return;
  uint32_t elapsed=now-fullDemoStarted;
  if(elapsed>=FULL_DEMO_MS){
    fullDemoRunning=false;fullDemoMessage="Completada; programacion normal";
    lastTick=0;Serial.println("[DEMO] Fin. Volviendo a AUTO");return;
  }
  // El enlace BLE se abre y se cierra por cada lote enviado, como en el programa manual.
  // 00:00-14:30: 4 s de oscuridad; tramo iluminado 112 s; cierre: 4 s.
  if(elapsed<4000UL){fullDemoMinute=0;}
  else if(elapsed>=116000UL){fullDemoMinute=1440;}
  else {fullDemoMinute=870+(uint32_t)(elapsed-4000UL)*570UL/112000UL;}
  if(lastTick==0||now-lastTick>=750UL){
    lastTick=now;
    if(fullDemoMinute>=1440)applyState({0,0,0,0,false});
    else applyState(evaluateSchedule(fullDemoCurve,fullDemoCount,fullDemoMinute*60UL));
  }
}
// EXPLICIT opt-in and daylight gate. No Chihiros command may start from AUTO.
void chihirosStart(){
  if(!authorized())return;
  if(!clockValid() || web.arg("confirm")!="anyhour"){
    web.send(403,"text/plain; charset=utf-8","Sincroniza hora y confirma prueba Chihiros puntual, incluso de noche.");return;
  }
  if(chPhase!=CH_IDLE || chRestorePending || chLiveEnabled || fullDemoRunning || manualMode){
    web.send(409,"text/plain; charset=utf-8","Otra prueba activa; espera hasta que termine o restaura AUTO.");return;
  }
  chStep=0;chLastStep=0;chPhase=CH_RAMP;
  chStatus="Prueba de 7 pasos sin limite horario; recuperara AUTO";
  web.send(200,"text/plain; charset=utf-8","Prueba Chihiros iniciada a cualquier hora. Vuelve a AUTO en unos 12 segundos.");
}
void chihirosManualPreview(){
  if(!authorized())return;
  if(!clockValid() || web.arg("confirm")!="anyhour"){
    web.send(403,"text/plain; charset=utf-8","Sincroniza hora y confirma prueba RGB temporal (8 segundos).");return;
  }
  if(chPhase!=CH_IDLE || chRestorePending || chLiveEnabled || fullDemoRunning || manualMode){
    web.send(409,"text/plain; charset=utf-8","Ya hay una prueba activa. Detenla antes.");return;
  }
  if(!web.hasArg("r")||!web.hasArg("g")||!web.hasArg("b")){
    web.send(400,"text/plain","Faltan valores R G B.");return;
  }
  String rs=web.arg("r"),gs=web.arg("g"),bs=web.arg("b");
  String vals[3]={rs,gs,bs};
  for(const String &v:vals){
    if(!v.length()){web.send(400,"text/plain","Introduce un numero para cada canal.");return;}
    for(size_t i=0;i<v.length();i++){
      if(v[i]<'0'||v[i]>'9'){web.send(400,"text/plain","Valores enteros de 0 a 100.");return;}
    }
  }
  long r=rs.toInt(),g=gs.toInt(),b=bs.toInt();
  if(r>100 || g>100 || b>100){
    web.send(400,"text/plain","Chihiros utiliza valores RGB de 0 a 100.");return;
  }
  chRed=(uint8_t)r;chGreen=(uint8_t)g;chBlue=(uint8_t)b;
  chPreviewSent=false;chHoldUntil=0;chLastStep=0;chRetryAfter=0;
  chPhase=CH_PREVIEW;
  chStatus="Vista RGB Chihiros pendiente de transmitir";
  web.send(200,"text/plain; charset=utf-8","Vista Chihiros RGB solicitada; duracion maxima 8 s antes de AUTO.");
}
void chihirosStop(){
  if(!authorized())return;
  if(stormActive){stormFinish("Parada desde Chihiros");web.send(200,"text/plain","Tormenta detenida; restaurando.");return;}
  chLiveEnabled=false;chLiveHasSample=false;chRampTest=false;chTest=CT_NONE;chEveningEnabled=false;chFramePauseMs=90;
  if(!chRestorePending){
    preferences.putBool("chAutoRestore",true);
    chRestorePending=true;
  }
  chPhase=CH_RESTORE;chRetryAfter=0;
  chStatus="Regreso inmediato a AUTO solicitado";
  web.send(200,"text/plain; charset=utf-8","Recuperando programa AUTO de Chihiros.");
}
// Pantalla de diagnostico independiente, incluso cuando el iPhone pierde el AP.
void wifiDiagnosticPage(){
 if(!authorized())return;
 String d="IWAGUMI CIELO 9.5.3 - DIAGNOSTICO WIFI\n\n";
 d+="Ultima fase: "+wifiStage+"\n";
 d+="Ultimo resultado: "+wifiLastResult+"\n";
 d+="Motivo Wi-Fi: "+String(wifiFailureReason?wifiFailureReason:wifiEventReason)+"\n";
 d+="Arranques: "+String(wifiBootSerial)+"\n";
 d+="Intentos acumulados: "+String(wifiAttemptSerial)+"\n";
 d+="Ultimo reinicio: "+String(int(esp_reset_reason()))+" (4 = PANIC)\n";
 d+="Segundos encendido: "+String(millis()/1000)+"\n";
 d+="RAM libre: "+String(ESP.getFreeHeap())+" bytes\n";
 d+="AP activo: "+boolStr(wifiApOk)+"\n";
 d+="Router conectado: "+boolStr(WiFi.status()==WL_CONNECTED)+"\n";
 d+="Estado: "+wifiStatus+"\n";
 d+="\nNo muestra SSID ni contrasena. Guarda una captura para diagnosticar.\n";
 web.send(200,"text/plain; charset=utf-8",d);
}
void startWeb(){
  web.on("/",HTTP_GET,[](){if(!authorized())return;web.send_P(200,"text/html; charset=utf-8",UI_HTML);});
  web.on("/api/status",HTTP_GET,status);
  web.on("/diag-wifi",HTTP_GET,wifiDiagnosticPage);
  web.on("/api/save",HTTP_POST,saveCurve);
  web.on("/api/reset",HTTP_POST,resetCurve);
  web.on("/api/chihiros/curve",HTTP_POST,saveChiCurve);
  web.on("/api/chihiros/curve/reset",HTTP_POST,resetChiCurve);
  web.on("/api/manual",HTTP_POST,setManual);
  web.on("/api/clock",HTTP_POST,setClock);
  web.on("/api/wifi",HTTP_POST,setWifi);
  web.on("/api/wifi/forget",HTTP_POST,forgetWifi);
  web.on("/api/demo/start",HTTP_POST,startFullDemo);
  web.on("/api/demo/stop",HTTP_POST,stopFullDemo);
  web.on("/api/reapply",HTTP_POST,reapplyCurrent);
  web.on("/api/chihiros/start",HTTP_POST,chihirosStart);
  web.on("/api/chihiros/manual",HTTP_POST,chihirosManualPreview);
  web.on("/api/chihiros/stop",HTTP_POST,chihirosStop);
  web.on("/api/chihiros/live",HTTP_POST,chLiveEnable);
  web.on("/api/chihiros/ramp-test",HTTP_POST,chRampDemoEnable);
  web.on("/api/chihiros/test",HTTP_POST,chDiagnosticStart);
  web.on("/api/chihiros/evening/on",HTTP_POST,chEveningEnable);
  web.on("/api/chihiros/evening/off",HTTP_POST,chEveningDisable);
  web.on("/api/pez/cielo93/apply",HTTP_POST,pez93Apply);
  web.on("/api/pez/cielo93/restore",HTTP_POST,pez93Restore);
  web.on("/api/pez/cielo931/apply",HTTP_POST,pez931Apply);
  web.on("/api/pez/cielo931/restore",HTTP_POST,pez931Restore);
  web.on("/api/chihiros/aurora931/apply",HTTP_POST,chi931Apply);
  web.on("/api/chihiros/aurora931/restore",HTTP_POST,chi931Restore);
  web.on("/api/storm/start",HTTP_POST,stormStart);
  web.on("/api/storm/stop",HTTP_POST,stormStop);
  web.on("/api/storm/report",HTTP_GET,stormReportEndpoint);
  web.on("/api/service/report",HTTP_GET,srvReportRoute);
  web.on("/api/service/history",HTTP_GET,srvDownloadRoute);
  web.on("/api/service/status",HTTP_GET,srvStatusRoute);
  web.on("/api/ota/pair",HTTP_POST,otaPairRoute);
  web.on("/api/ota/upload",HTTP_POST,otaUploadComplete,otaUploadHandler);
  web.on("/api/updates/status",HTTP_GET,cloudStatusRoute);
  web.on("/api/updates/check",HTTP_GET,cloudCheckRoute);
  web.on("/api/updates/install",HTTP_POST,cloudInstallRoute);
  web.on("/api/health",HTTP_GET,cieloHealthRoute);
  web.on("/api/diagnostico/maestro",HTTP_GET,cielo95ReportRoute);
  web.on("/api/diagnostico/nube/estado",HTTP_GET,cielo95CloudStatusRoute);
  web.on("/api/diagnostico/nube/configurar",HTTP_POST,cielo95CloudSetupRoute);
  web.on("/api/diagnostico/nube/desactivar",HTTP_POST,cielo95CloudDisableRoute);
  web.on("/api/diagnostico/nube/sincronizar",HTTP_POST,cielo95CloudSyncRoute);
  web.on("/api/pez/cielo94/apply",HTTP_POST,pez94Apply);
  web.on("/api/pez/cielo94/restore",HTTP_POST,pez94Restore);
  web.on("/api/chihiros/live/stop",HTTP_POST,chLiveDisable);
  web.on("/icon-180.png",HTTP_GET,[](){
    if(!authorized())return;
    web.send_P(200,"image/png",(PGM_P)CIELO_ICON_180,sizeof(CIELO_ICON_180));
  });
  web.on("/icon-512.png",HTTP_GET,[](){
    if(!authorized())return;
    web.send_P(200,"image/png",(PGM_P)CIELO_ICON_180,sizeof(CIELO_ICON_180));
  });
  web.on("/manifest.webmanifest",HTTP_GET,[](){
    if(!authorized())return;
    web.send(200,"application/manifest+json; charset=utf-8",
      "{\"name\":\"IWAGUMI CIELO\",\"short_name\":\"Cielo\",\"start_url\":\"/\",\"scope\":\"/\",\"display\":\"standalone\",\"background_color\":\"#0c0d0e\",\"theme_color\":\"#101213\",\"icons\":[{\"src\":\"/icon-180.png\",\"sizes\":\"180x180\",\"type\":\"image/png\"}]}"
    );
  });

  web.onNotFound([](){if(!authorized())return;web.send(404,"text/plain","No encontrado");});
  const char* headers94[]={"X-Cielo-Key"};
  web.collectHeaders(headers94,1);
  web.begin();
}


bool connectBackground(){
  if(!scanner)return false;
  if(bleConnected())return true;
  tx=nullptr;
  if(!client)client=BLEDevice::createClient();
  if(!client){bleError="Sin cliente Bluetooth";bleLastOK=false;return false;}
  bool linked=false;
  if(cachedDevice){
    linked=client->connect(cachedDevice);
    if(!linked){
      delete cachedDevice;cachedDevice=nullptr;
      Serial.println("[BLE] Direccion guardada no responde; buscando de nuevo");
    }
  }
  if(!linked){
    bleError="Buscando ELK-BLEDOB";
    BLEScanResults results=scanner->start(4,false);
    for(int i=0;i<results.getCount();i++){
      BLEAdvertisedDevice d=results.getDevice(i);
      if(!d.haveName())continue;
      String name=String(d.getName().c_str());name.toUpperCase();
      if(name.indexOf("BLEDOB")<0)continue;
      cachedDevice=new BLEAdvertisedDevice(d);
      break;
    }
    scanner->clearResults();
    if(!cachedDevice){
      bleError="Pez Verde no detectada; cierra DuoCo Strip";
      bleLastOK=false;return false;
    }
    linked=client->connect(cachedDevice);
  }
  if(!linked){
    bleError="No pudo abrir enlace BLE; nuevo intento mas tarde";
    bleLastOK=false;return false;
  }
  BLERemoteService *service=client->getService(SERVICE_ID);
  tx=service?service->getCharacteristic(CHARACTERISTIC_ID):nullptr;
  if(!tx || !tx->canWriteNoResponse()){
    bleError="FFF3 no permite Write Without Response";
    tx=nullptr;client->disconnect();bleLastOK=false;return false;
  }
  bleLastOK=true;
  bleError="Enlace GATT listo; control por lotes";
  return true;
}
bool writeFrame(const uint8_t *data){
  if(!bleConnected())return false;
  // Misma cadencia de escritura que funciono en el programa manual: 150 ms.
  tx->writeValue(const_cast<uint8_t*>(data),9,false);
  delay(150);
  txFrames++;lastTxAt=millis();
  return true;
}
bool writeColor(const LightState &x){
  uint8_t frame[9]={0x7E,0x07,0x05,0x03,x.r,x.g,x.b,0x10,0xEF};
  return writeFrame(frame);
}
bool writeBrightness(uint8_t bright){
  uint8_t frame[9];fillBrightnessFrame(bright,frame);
  return writeFrame(frame);
}
void applyState(const LightState &desired){
  uint32_t now=millis();
  bool heartbeat=(lastSent==0 || now-lastSent>HEARTBEAT_MS);
  bool starting=desired.on && (!powerKnown || !powerIsOn);
  bool needsOff=!desired.on && (!powerKnown || powerIsOn || heartbeat);
  bool colorChanged=desired.on && (starting || heartbeat || desired.r!=lastState.r || desired.g!=lastState.g || desired.b!=lastState.b);
  bool brightChanged=desired.on && (starting || heartbeat || desired.brightness!=lastState.brightness);
  if(!needsOff && !starting && !colorChanged && !brightChanged)return;
  cieloEnter(10);
  bool pvConnected=connectBackground();
  cieloLeave();
  if(!pvConnected){
    bleFailures++;
    srvEvent("ERROR_BLE_PEZ",bleError);
    txStatus="FALLO: "+bleError;
    led(18,7,0);
    return;
  }
  cieloEnter(11);
  bool sent=true;
  if(!desired.on){
    sent=writeFrame(POWER_OFF);
  }else{
    if(starting){
      sent=writeFrame(POWER_ON);
      delay(150);
    }
    if(sent && colorChanged)sent=writeColor(desired);
    if(sent && brightChanged)sent=writeBrightness(desired.brightness);
  }
  // Cerramos el enlace como el firmware manual: una conexion por actualizacion.
  delay(150);
  if(client && client->isConnected())client->disconnect();
  tx=nullptr;
  cieloLeave();
  if(!sent){
    bleFailures++;bleLastOK=false;
    srvEvent("ERROR_BLE_PEZ","Escritura BLE fallida");
    txStatus="FALLO durante envio BLE; reintentara";
    led(18,7,0);return;
  }
  powerKnown=true;powerIsOn=desired.on;
  lastState=desired.on?desired:LightState{0,0,0,0,false};
  lastSent=millis();txBatches++;
  txStatus="Trama transmitida; controlador no confirma recepcion";
  led(0,0,16);
  Serial.printf("[BLE] Lote %lu; %02u:%02u RGB=%u,%u,%u, brillo=%u, frames=%lu\n",
    (unsigned long)txBatches,(unsigned)(secondOfDay()/3600),(unsigned)((secondOfDay()%3600)/60),
    desired.r,desired.g,desired.b,desired.brightness,(unsigned long)txFrames);
}


void chDisconnect(){
 if(chClient && chClient->isConnected())chClient->disconnect();
 chTx=nullptr;
}
bool chConnect(){
 if(!scanner)return false;
 if(chClient && chClient->isConnected() && chTx)return true;
 if(!chClient)chClient=BLEDevice::createClient();
 if(!chClient){chStatus="Fallo: sin cliente BLE para Chihiros";return false;}
 bool linked=false;
 if(chTarget)linked=chClient->connect(chTarget);
 if(!linked){
  if(chTarget){delete chTarget;chTarget=nullptr;}
  BLEScanResults results=scanner->start(4,false);
  for(int i=0;i<results.getCount();i++){
    BLEAdvertisedDevice dev=results.getDevice(i);
    if(!dev.haveName())continue;
    String name=String(dev.getName().c_str());
    // Evita manejar accidentalmente luminarias de vecinos.
    if(name!="DYSL60D1B0E18A7253")continue;
    chTarget=new BLEAdvertisedDevice(dev);break;
  }
  scanner->clearResults();
  if(!chTarget){chStatus="No se encuentra Chihiros DYSL60; cierra My Chihiros y nRF Connect";return false;}
  linked=chClient->connect(chTarget);
 }
 if(!linked){chStatus="Chihiros visible pero no acepta conexion BLE";return false;}
 BLERemoteService *service=chClient->getService(BLEUUID(iwagumi_chihiros::SERVICE_UUID));
 chTx=service?service->getCharacteristic(BLEUUID(iwagumi_chihiros::WRITE_UUID)):nullptr;
 if(!chTx || !chTx->canWrite()){chStatus="Chihiros RX no admite Write Request";chDisconnect();return false;}
 return true;
}
bool chFrame(uint8_t *bytes,size_t len){
 if(!chClient || !chClient->isConnected() || !chTx)return false;
 chTx->writeValue(bytes,len,true); // Igual que nRF Connect: Write With Response.
 delay(chFramePauseMs); // 35 ms sesion continua (cola oficial ~30 ms); 90 ms ensayos manuales.
 chWriteFrames++;return true;
}
bool chManual(uint8_t channel,uint8_t percent){
 uint8_t frame[iwagumi_chihiros::FRAME_SIZE];
 if(!iwagumi_chihiros::encodeManualChannel(channel,percent,chMessageId,frame))return false;
 return chFrame(frame,sizeof(frame));
}
bool chAuto(){
 uint8_t frame[iwagumi_chihiros::MODE_FRAME_SIZE];
 if(!iwagumi_chihiros::encodeMode(0x03,chMessageId,frame))return false;
 return chFrame(frame,sizeof(frame));
}
// 9.3: INTERPOLACION CHIHIROS en segundos, usando puntos guardados en NVS.
// 4 s es cadencia de evaluacion, NO la duracion garantizada de BLE.
void chLiveTarget(uint32_t seconds,uint8_t &r,uint8_t &g,uint8_t &b){
 if(!chiCurveCount){r=g=b=0;return;}
 if(seconds < uint32_t(chiCurve[0].minute)*60UL){r=g=b=0;return;}
 size_t next=0;
 while(next<chiCurveCount && uint32_t(chiCurve[next].minute)*60UL<seconds)next++;
 if(next>=chiCurveCount){r=g=b=0;return;}
 const ChiPoint &hi=chiCurve[next];
 if(next==0){r=hi.r;g=hi.g;b=hi.b;return;}
 const ChiPoint &lo=chiCurve[next-1];
 uint32_t span=uint32_t(hi.minute-lo.minute)*60UL;
 uint32_t elapsed=seconds-uint32_t(lo.minute)*60UL;
 if(!span){r=hi.r;g=hi.g;b=hi.b;return;}
 auto mix=[&](uint8_t a,uint8_t z)->uint8_t {
   return (uint8_t)constrain(lroundf(float(a)+(float(int(z)-int(a))*float(elapsed)/float(span))),0L,100L);
 };
 r=mix(lo.r,hi.r);g=mix(lo.g,hi.g);b=mix(lo.b,hi.b);
}

/*
 * Prueba 120s: descenso y subida suaves con identica proporcion RGB.
 * Solamente cambia el nivel de los canales, NUNCA color relativo.
 * 55s hacia 40% de la intensidad, 10s de pausa, 55s de regreso.
 * El suavizado smoothstep evita aceleraciones bruscas en extremos.
 * No toca la curva guardada en NVS y no se ejecuta al reiniciar.
 */

const char* chTestLabel(ChTestKind k){
 switch(k){
 case CT_RECONNECT:return "A Fija reconectando";case CT_FIXED:return "B Fija BLE persistente";
 case CT_RED:return "C Solo canal rojo";case CT_SMALL:return "D Fundido suave 15 por ciento";
 case CT_LARGE:return "E Fundido completo 60 por ciento";case CT_CURVE:return "F Curva real";
 default:return "Ninguna";
 }
}
uint32_t chTestDuration(ChTestKind k){
 if(k==CT_RECONNECT||k==CT_FIXED)return 45000UL;
 if(k==CT_RED)return 65000UL;
 if(k==CT_SMALL||k==CT_CURVE)return 90000UL;
 if(k==CT_LARGE)return 120000UL;
 return 0;
}
uint32_t chTestInterval(ChTestKind k){
 return (k==CT_RECONNECT||k==CT_CURVE)?4000UL:2000UL;
}
void chTestValues(ChTestKind k,uint32_t elapsed,uint8_t &r,uint8_t &g,uint8_t &b){
 if(k==CT_CURVE){chLiveTarget(secondOfDay(),r,g,b);return;}
 r=chRampBaseR;g=chRampBaseG;b=chRampBaseB;
 if(k==CT_RECONNECT||k==CT_FIXED)return;
 float x=float(elapsed)/float(chTestDuration(k));if(x>1.f)x=1.f;
 float p=x<=0.5f?x*2.0f:(1.0f-x)*2.0f;
 float smooth=p*p*(3.f-2.f*p);
 float factor=1.f-(k==CT_LARGE?0.60f:0.15f)*smooth;
 auto level=[&](uint8_t v)->uint8_t{return uint8_t(constrain(lroundf(float(v)*factor),0L,100L));};
 r=level(chRampBaseR);
 if(k!=CT_RED){g=level(chRampBaseG);b=level(chRampBaseB);}
}
void chTestFinish(bool ok,const char* why){
 chLiveEnabled=false;chLiveHasSample=false;chRampTest=false;
 chLastTest=chTest;chTest=CT_NONE;
 chLastSummary=String(ok?"Fin":"Error")+": "+why;
 if(chLastTest!=CT_NONE){
   chTestReports[int(chLastTest)]=String(chTestLabel(chLastTest))+" | "+(ok?"FIN":"INTERRUMPIDA")
     +" | envios "+String(chTxCount)+" | conexiones "+String(chConnectCount)
     +" | frames "+String(chFrameCount)+" | fallos "+String(chTestErrorCount)
     +" | intervalo max "+String(chGapMaxMs)+" ms | envio max "+String(chTxMaxMs)+" ms";
 }
 if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
 chPhase=CH_RESTORE;chRetryAfter=0;
 chStatus="Retorno AUTO pendiente";
 Serial.printf("[CHI 928] %s; envios=%lu conn=%lu fallos=%lu gapMax=%lums txMax=%lums; AUTO pendiente\n",
   chLastSummary.c_str(),(unsigned long)chTxCount,(unsigned long)chConnectCount,
   (unsigned long)chTestErrorCount,(unsigned long)chGapMaxMs,(unsigned long)chTxMaxMs);
}
void chLiveTick(uint32_t now){
 if(!chLiveEnabled||chTest==CT_NONE||chPhase!=CH_IDLE)return;
 uint32_t elapsed=millis()-chTestStarted;
 if(elapsed>=chTestDuration(chTest)){chTestFinish(true,"tiempo completo");return;}
 if(!clockValid()){chTestFinish(false,"reloj invalido");return;}
 if(chLastCheck && now-chLastCheck<chTestInterval(chTest))return;
 chLastCheck=now;
 uint8_t r,g,b;chTestValues(chTest,elapsed,r,g,b);
 if(chTest==CT_CURVE && chLiveHasSample && r==chLiveR&&g==chLiveG&&b==chLiveB
    && now-chLiveLastSent<CH_LIVE_HEARTBEAT_MS)return;
 uint32_t started=millis();
 if(!(chClient&&chClient->isConnected()&&chTx))chConnectCount++;
 if(!chConnect()){chTestErrorCount++;chLiveFailures++;chDisconnect();chTestFinish(false,"conexion BLE");return;}
 // Persistir solicitud de restauracion ANTES de la primera orden manual.
 if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
 uint32_t f0=chWriteFrames;
 bool sent=(chTest==CT_RED&&chLiveHasSample)?chManual(0,r):
      chManual(1,g)&&chManual(2,b)&&chManual(0,r);
 if(chTest==CT_RECONNECT)chDisconnect();
 if(!sent){chTestErrorCount++;chLiveFailures++;chDisconnect();chTestFinish(false,"escritura BLE");return;}
 chFrameCount+=chWriteFrames-f0;
 chTxMs=millis()-started;if(chTxMs>chTxMaxMs)chTxMaxMs=chTxMs;
 chGapMs=chLastStart?started-chLastStart:0;if(chGapMs>chGapMaxMs)chGapMaxMs=chGapMs;
 chLastStart=started;chTxCount++;chLiveWrites++;chLiveLastSent=millis();
 chLiveR=r;chLiveG=g;chLiveB=b;chLiveHasSample=true;
 chStatus=String(chTestLabel(chTest))+" "+String(r)+"/"+String(g)+"/"+String(b);
 Serial.printf("[CHI 928] test=%u n=%lu RGB=%u,%u,%u tx=%lums gap=%lums conn=%lu\n",
   unsigned(chTest),(unsigned long)chTxCount,r,g,b,(unsigned long)chTxMs,
   (unsigned long)chGapMs,(unsigned long)chConnectCount);
}
void chDiagnosticStart(){
 if(!authorized())return;
 if(web.arg("confirm")!="suite"){web.send(403,"text/plain","Se requiere confirmacion");return;}
 if(!clockValid()||wifiAttempting||wifiConnectPending||chPhase!=CH_IDLE
    ||chRestorePending||chLiveEnabled||manualMode||fullDemoRunning){
   web.send(409,"text/plain; charset=utf-8","Otra prueba activa o Wi-Fi en cambio. Espera AUTO.");return;
 }
 String v=web.arg("test");
 if(v.length()!=1||v[0]<'1'||v[0]>'6'){web.send(400,"text/plain","Prueba 1-6");return;}
 ChTestKind k=ChTestKind(v[0]-'0');
 chLiveTarget(secondOfDay(),chRampBaseR,chRampBaseG,chRampBaseB);
 chTest=k;chLastTest=k;chTestStarted=millis();chLastCheck=0;chLastStart=0;
 chTxCount=0;chConnectCount=0;chFrameCount=0;chTestErrorCount=0;
 chGapMs=0;chGapMaxMs=0;chTxMs=0;chTxMaxMs=0;chAutoAttempts=0;
 chLiveHasSample=false;chLiveLastSent=0;chLiveEnabled=true;chRampTest=true;
 chLastSummary=String("Ejecutando ")+chTestLabel(k);chStatus=chLastSummary;
 web.send(200,"text/plain; charset=utf-8",chLastSummary+". AUTO al acabar.");
}
void chLiveEnable(){
 if(!authorized())return;
 web.send(410,"text/plain; charset=utf-8","Usa Banco de pruebas en Curvas.");
}
void chRampDemoEnable(){
 web.send(410,"text/plain; charset=utf-8","Usa Banco de pruebas en Curvas.");
}
void chLiveDisable(){
 if(!authorized())return;
 if(stormActive){stormFinish("Parada desde control AUTO");web.send(200,"text/plain","Tormenta detenida; restaurando ambas luces.");return;}
 if(chEveningEnabled){chEveningDisable();return;}
 if(chTest!=CT_NONE)chTestFinish(false,"detenida por usuario");
 else{
   chLiveEnabled=false;chLiveHasSample=false;chRampTest=false;
   if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
   chPhase=CH_RESTORE;chRetryAfter=0;
 }
 chStatus="Parada solicitada; AUTO pendiente";
 web.send(200,"text/plain; charset=utf-8","Parada solicitada: recuperar AUTO por BLE.");
}

/*
 * Control CIELO de la curva Chihiros existente, SOLO durante esta noche.
 * BLE persistente como prueba B/E 9.2.8, evaluacion cada dos segundos.
 * Evitar destello rojo transitorio: al BAJAR, rojo primero; al SUBIR,
 * verde/azul primero y rojo al final. Omitir canales sin cambio.
 */
bool chSendGradual(uint8_t r,uint8_t g,uint8_t b,bool force){
 const bool cr=force||!chLiveHasSample||r!=chLiveR;
 const bool cg=force||!chLiveHasSample||g!=chLiveG;
 const bool cb=force||!chLiveHasSample||b!=chLiveB;
 if(!cr&&!cg&&!cb)return true;
 bool sent=true;
 if(chLiveHasSample && r<=chLiveR){
   if(cr)sent=sent&&chManual(0,r);
   if(cg)sent=sent&&chManual(1,g);
   if(cb)sent=sent&&chManual(2,b);
 }else{
   if(cg)sent=sent&&chManual(1,g);
   if(cb)sent=sent&&chManual(2,b);
   if(cr)sent=sent&&chManual(0,r);
 }
 return sent;
}
void chEndEvening(const char* why){
 chEveningEnabled=false;chLiveEnabled=false;chLiveHasSample=false;
 chFramePauseMs=90;
 chEveningStatus=String("Sesión terminada: ")+why+". Recuperando AUTO.";
 if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
 chPhase=CH_RESTORE;chRetryAfter=0;
 chStatus=chEveningStatus;
 Serial.println("[NOCHE] "+chEveningStatus);
}
void chEveningTick(uint32_t now){
 if(!chEveningEnabled||chPhase!=CH_IDLE)return;
 if(!clockValid()){chEndEvening("sin reloj");return;}
 uint32_t sec=secondOfDay();
 if(sec>=CH_EVENING_STOP_SEC){chEndEvening("23:05 alcanzadas");return;}
 if(chLiveLastCheck && now-chLiveLastCheck<CH_EVENING_PERIOD_MS)return;
 chLiveLastCheck=now;chEveningChecks++;
 uint8_t r,g,b;chLiveTarget(sec,r,g,b);
 bool force=!chLiveHasSample || millis()-chLiveLastSent>=CH_LIVE_HEARTBEAT_MS;
 if(!force && r==chLiveR && g==chLiveG && b==chLiveB)return;
 uint32_t started=millis();
 cieloEnter(20);
 bool chConnected=chConnect();
 cieloLeave();
 if(!chConnected){
   chEveningErrors++;chLiveFailures++;chDisconnect();chEndEvening("conexión BLE");return;
 }
 // Restauracion post-reinicio antes de modificar la Chihiros.
 if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
 uint32_t frames0=chWriteFrames;
 chFramePauseMs=35;
 cieloEnter(21);
 bool sent=chSendGradual(r,g,b,force);
 cieloLeave();
 if(!sent){
   chEveningErrors++;chLiveFailures++;chDisconnect();chEndEvening("envío BLE");return;
 }
 chEveningFrames+=chWriteFrames-frames0;
 chEveningSends++;chLiveWrites++;
 chEveningLastGap=chEveningLastStart?started-chEveningLastStart:0;
 if(chEveningLastGap>chEveningMaxGap)chEveningMaxGap=chEveningLastGap;
 chEveningLastStart=started;
 chLiveR=r;chLiveG=g;chLiveB=b;chLiveHasSample=true;chLiveLastSent=millis();
 chEveningStatus="CIELO controlando Chihiros - RGB "+String(r)+"/"+String(g)+"/"+String(b);
 chStatus=chEveningStatus;
 Serial.printf("[NOCHE] %lu:%02lu RGB %u %u %u, lotes %lu, frames %lu, intervalo %lums\n",
 (unsigned long)(sec/3600UL),(unsigned long)((sec%3600UL)/60UL),r,g,b,
 (unsigned long)chEveningSends,(unsigned long)chEveningFrames,(unsigned long)chEveningLastGap);
}
void chEveningEnable(){
 if(!authorized())return;
 if(web.arg("confirm")!="tonight"){
   web.send(403,"text/plain; charset=utf-8","Confirmacion necesaria");return;
 }
 if(!clockValid()||!homeSaved||WiFi.status()!=WL_CONNECTED){
   web.send(409,"text/plain; charset=utf-8","Conecta Wi-Fi de casa y sincroniza el reloj antes de activar.");return;
 }
 // Puede usarse cualquier curva Chihiros valida: preset 9.3.1 o perfil JSON importado.
 uint32_t sec=secondOfDay();
 if(sec<14UL*3600UL || sec>=23UL*3600UL){
   web.send(409,"text/plain; charset=utf-8","La sesion solo puede empezar entre las 14:00 y las 23:00.");return;
 }
 if(chLiveEnabled||chRestorePending||chPhase!=CH_IDLE||wifiAttempting||wifiConnectPending||manualMode||fullDemoRunning){
   web.send(409,"text/plain; charset=utf-8","Termina cualquier prueba o restauracion AUTO antes de activar.");return;
 }
 chEveningEnabled=true;chLiveEnabled=true;chLiveHasSample=false;
 chLiveLastCheck=0;chLiveLastSent=0;chEveningChecks=0;chEveningSends=0;
 chEveningFrames=0;chEveningErrors=0;chEveningLastGap=0;chEveningMaxGap=0;chEveningLastStart=0;
 chEveningStatus="Sesión activa hasta 23:05; curva guardada Chihiros";
 chStatus=chEveningStatus;
 web.send(200,"text/plain; charset=utf-8","Chihiros bajo CIELO hasta 23:05; volvera a My Chihiros AUTO.");
}
void chEveningDisable(){
 if(!authorized())return;
 if(chEveningEnabled){chEndEvening("parada manual");}
 else if(chRestorePending||chPhase==CH_RESTORE){chPhase=CH_RESTORE;chRetryAfter=0;}
 else{
   web.send(200,"text/plain; charset=utf-8","Chihiros no estaba bajo CIELO.");return;
 }
 web.send(200,"text/plain; charset=utf-8","Restauración AUTO solicitada; comprueba físicamente.");
}
void pez93Apply(){
 if(!authorized())return;
 if(web.arg("confirm")!="warm93"){web.send(403,"text/plain","Confirmar Cielo calido 9.3");return;}
 if(manualMode||fullDemoRunning){web.send(409,"text/plain","Finaliza pruebas Pez Verde antes de cambiar");return;}
 if(preferences.getBool("pez93Active",false)){
   web.send(200,"text/plain","Cielo calido 9.3 ya esta activo.");return;
 }
 // Guardar copia de la curva REAL que estaba en ATOM, no solo factory.
 String backup=serializeCurve();
 if(preferences.putString("pez93Backup",backup)==0){
   web.send(500,"text/plain","No se pudo guardar la curva anterior. Sin cambios.");return;
 }
 curveCount=DEFAULT_POINT_COUNT;
 for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=DEFAULT_POINTS[i];
 if(preferences.putString("curve31",serializeCurve())==0){
   loadCurve();web.send(500,"text/plain","No se pudo aplicar 9.3.");return;
 }
 preferences.putBool("pez93Active",true);
 lastTick=0;
 web.send(200,"text/plain; charset=utf-8","Cielo calido 9.3 aplicado; curva anterior respaldada.");
}
void pez93Restore(){
 if(!authorized())return;
 if(manualMode||fullDemoRunning){web.send(409,"text/plain","Finaliza pruebas antes.");return;}
 String backup=preferences.getString("pez93Backup","");
 LightPoint original[MAX_POINTS];size_t n=0;
 if(!parseCurve(backup,original,n)){
   web.send(409,"text/plain","No existe copia valida de Pez Verde.");return;
 }
 if(preferences.putString("curve31",backup)==0){web.send(500,"text/plain","Fallo de escritura");return;}
 preferences.putBool("pez93Active",false);
 curveCount=n;for(size_t i=0;i<n;i++)cieloSchedulePoints[i]=original[i];
 lastTick=0;
 web.send(200,"text/plain; charset=utf-8","Curva anterior de Pez Verde restaurada.");
}


/*
 * Aplicacion reversible: por defecto no se sobreescriben preferencias NVS.
 * El usuario confirma por separado las DOS curvas 9.3.1 en la web.
 * Copias de seguridad conservadas hasta una nueva aplicacion deliberada.
 */
void chi931Apply(){
 if(!authorized())return;
 if(web.arg("confirm")!="aurora931"){web.send(403,"text/plain","Confirmar aurora Chihiros");return;}
 if(stormActive||chLiveEnabled||chRestorePending||chPhase!=CH_IDLE){
   web.send(409,"text/plain","Espera a AUTO de My Chihiros antes de aplicar.");return;
 }
 if(preferences.getBool("chi931Active",false)){
   web.send(200,"text/plain","Aurora Chihiros 9.3.1 ya aplicada.");return;
 }
 const String backup=serializeChiCurve();
 if(preferences.putString("chi931Backup",backup)==0){
   web.send(500,"text/plain","No pudo respaldarse la curva Chihiros.");return;
 }
 chiCurveCount=CH_AURORA_COUNT;
 for(size_t i=0;i<chiCurveCount;i++)chiCurve[i]=CH_AURORA_931[i];
 if(preferences.putString("chCurveDraft",serializeChiCurve())==0){
   loadChiCurve();web.send(500,"text/plain","Error guardando aurora.");return;
 }
 preferences.putBool("chi931Active",true);
 web.send(200,"text/plain; charset=utf-8","Aurora Chihiros 9.3.1 guardada en ATOM, curva anterior respaldada. Activa CIELO para transmitirla.");
}
void chi931Restore(){
 if(!authorized())return;
 if(stormActive||chLiveEnabled||chRestorePending||chPhase!=CH_IDLE){
   web.send(409,"text/plain","Deten el control y espera AUTO.");return;
 }
 const String backup=preferences.getString("chi931Backup","");
 ChiPoint old[CH_MAX];size_t count=0;
 if(!parseChiCurve(backup,old,count)){
   web.send(409,"text/plain","No se encontro copia Chihiros valida.");return;
 }
 if(preferences.putString("chCurveDraft",backup)==0){web.send(500,"text/plain","Fallo de guardado");return;}
 chiCurveCount=count;for(size_t i=0;i<count;i++)chiCurve[i]=old[i];
 preferences.putBool("chi931Active",false);
 web.send(200,"text/plain; charset=utf-8","Curva Chihiros anterior restaurada en el ATOM.");
}
void pez931Apply(){
 if(!authorized())return;
 if(web.arg("confirm")!="pink931"){web.send(403,"text/plain","Confirmar cielo rosa Pez Verde");return;}
 if(stormActive||manualMode||fullDemoRunning){web.send(409,"text/plain","Termina las pruebas Pez Verde.");return;}
 if(preferences.getBool("pez931Active",false)){
   web.send(200,"text/plain","Pez Verde 9.3.1 ya aplicado.");return;
 }
 const String backup=serializeCurve();
 if(preferences.putString("pez931Backup",backup)==0){
   web.send(500,"text/plain","No se pudo respaldar Pez Verde.");return;
 }
 curveCount=DEFAULT_POINT_COUNT;
 for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=DEFAULT_POINTS[i];
 if(preferences.putString("curve31",serializeCurve())==0){
   loadCurve();web.send(500,"text/plain","Error guardando el cielo rosado.");return;
 }
 preferences.putBool("pez931Active",true);
 lastTick=0;
 web.send(200,"text/plain; charset=utf-8","Pez Verde 9.3.1 aplicado: magenta-rosa, dorado-ambar y final nocturno intacto.");
}
void pez931Restore(){
 if(!authorized())return;
 if(manualMode||fullDemoRunning){web.send(409,"text/plain","Termina pruebas Pez Verde.");return;}
 const String backup=preferences.getString("pez931Backup","");
 LightPoint old[MAX_POINTS];size_t count=0;
 if(!parseCurve(backup,old,count)){
   web.send(409,"text/plain","No se encontro copia Pez Verde valida.");return;
 }
 if(preferences.putString("curve31",backup)==0){web.send(500,"text/plain","Error restaurando");return;}
 curveCount=count;for(size_t i=0;i<count;i++)cieloSchedulePoints[i]=old[i];
 preferences.putBool("pez931Active",false);
 lastTick=0;
 web.send(200,"text/plain; charset=utf-8","Curva Pez Verde anterior restaurada.");
}


/* Tormenta suave de 10 minutos. No es estroboscópica.
 * Periodos: nubes 0-60s, grises 60-180s, lluvia 180-420s,
 * despejando 420-540s y recuperando 540-600s.
 * Dos iluminaciones suaves de 2.5 s a los 3 y 6 minutos.
 * Usa las CURVAS REALES como referencia; no escribe los puntos en NVS.
 */
float stormBlend(uint32_t t){
 float f;
 if(t<60000UL)f=.65f*float(t)/60000.0f;
 else if(t<180000UL)f=.65f+.18f*float(t-60000UL)/120000.0f;
 else if(t<420000UL)f=.83f+.05f*float(t-180000UL)/240000.0f;
 else if(t<540000UL)f=.88f-.48f*float(t-420000UL)/120000.0f;
 else f=.40f*(1.0f-float(t-540000UL)/60000.0f);
 return constrain(f,0.f,.88f);
}
uint8_t stormMix(uint8_t from,uint8_t to,float amount){
 return (uint8_t)constrain(lroundf(float(from)+(float(to)-float(from))*amount),0L,255L);
}
void stormTargets(uint32_t elapsed,LightState &pv,uint8_t &r,uint8_t &g,uint8_t &b,bool &lightning){
 float k=stormBlend(elapsed);
 uint32_t sec=secondOfDay();
 LightState natural=evaluateSchedule(cieloSchedulePoints,curveCount,sec);
 uint8_t cr,cg,cb;chLiveTarget(sec,cr,cg,cb);
 pv=natural;
 pv.r=stormMix(natural.r,20,k);pv.g=stormMix(natural.g,0,k);pv.b=stormMix(natural.b,85,k);
 pv.brightness=stormMix(natural.brightness,4,k);
 pv.on=pv.brightness>0;
 r=stormMix(cr,20,k);g=stormMix(cg,24,k);b=stormMix(cb,37,k);
 uint32_t tSec=elapsed/1000UL;
 lightning=(tSec>=180&&tSec<183)||(tSec>=360&&tSec<363);
 if(lightning){
   // Dos relampagos visibles de 3 s, sin estroboscopia ni flashes subsegundo.
   pv.r=232;pv.g=220;pv.b=255;pv.brightness=43;pv.on=true;
   r=75;g=78;b=86;
 }}

// Incluir detalles suficientes para diagnosticar ritmo BLE y resultado de recuperación.
// No guarda credenciales, puntos de color privados ni datos de red doméstica.
void stormLog(const String &message){
 String line=String((millis()-stormStarted)/1000UL)+"s | "+message;
 if(stormEventCount<STORM_EVENT_CAP)stormEvents[stormEventCount++]=line;
 else {
   for(uint8_t i=1;i<STORM_EVENT_CAP;i++)stormEvents[i-1]=stormEvents[i];
   stormEvents[STORM_EVENT_CAP-1]=line;
 }
 Serial.println("[TORMENTA LOG] "+line);
}
String stormReportText(){
 if(!stormActive && !stormPendingRestore && stormLastReport.length()>0){
   return stormLastReport;
 }
 String report;report.reserve(3200);
 report+="IWAGUMI CIELO 9.3.3 - INFORME TORMENTA\n";
 report+="Ensayo #"+String(stormRunNumber)+"\n";
 report+="Inicio: "+stormRunDate+"\n";
 report+="Fin: "+(stormEndDate.length()?stormEndDate:String("en curso"))+"\n";
 report+="Motivo: "+(stormEndReason.length()?stormEndReason:String("en curso"))+"\n";
 report+="Duracion observada: "+String(stormElapsedMs/1000UL)+" segundos de 600\n";
 report+="Estado: "+String(stormActive?"EN CURSO":stormPendingRestore?"RESTAURACION PENDIENTE":"FINALIZADO")+"\n";
 report+="Pez Verde: intentos "+String(stormPezAttempts)+", lotes transmitidos "+String(stormPezWrites)
    +", sin cambios "+String(stormPezSkipped)+", fallos "+String(stormPezFailures)+"\n";
 report+="Chihiros: tramas/lotes "+String(stormChiWrites)+", sin cambio "+String(stormChiSkipped)
    +", reconexiones "+String(stormChiReconnections)+", fallos "+String(stormChiFailures)+"\n";
 report+="Chihiros BLE: intervalo ultimo "+String(stormChiLastGapMs)+"ms, maximo "+String(stormChiMaxGapMs)
    +"ms, escritura ultima "+String(stormChiLastTxMs)+"ms, maxima "+String(stormChiMaxTxMs)+"ms\n";
 report+="Relampagos disparados: "+String(stormLastLightning)+"/2\n";
 report+="Memoria RAM minima: "+String(stormMinHeap)+" bytes\n";
 report+="AUTO Chihiros enviado por BLE: "+String(stormChiAutoSent?"SI":"NO/pendiente")+"\n";
 report+="Pez Verde retorno a curva: "+String(stormPezRestored?"ORDEN ENVIADA":"NO/pendiente")+"\n";
 report+="AVISO: escritura BLE aceptada no prueba cambio visual ni estado fisico de la pantalla.\n";
 report+="EVENTOS\n";
 for(uint8_t i=0;i<stormEventCount;i++)report+=stormEvents[i]+"\n";
 return report;
}
void stormReportSave(){
 stormLastReport=""; // Volver a componer el informe con los dos retornos AUTO actualizados.
 stormLastReport=stormReportText();
 stormReportSaved=preferences.putString("stormReport",stormLastReport)>0;
 Serial.println(String("[TORMENTA] Informe guardado NVS: ")+(stormReportSaved?"SI":"NO"));
}
void pez94Apply(){
 if(!authorized())return;
 if(web.arg("confirm")!="impact94"){web.send(403,"text/plain","Confirma perfil Impacto 9.4");return;}
 if(stormActive||manualMode||fullDemoRunning){web.send(409,"text/plain","Deten pruebas antes de aplicar");return;}
 if(preferences.getBool("pez94Active",false)){web.send(200,"text/plain","Impacto 9.4 ya activo");return;}
 String copy=serializeCurve();
 if(preferences.putString("pez94Backup",copy)==0){web.send(500,"text/plain","Copia no guardada");return;}
 curveCount=DEFAULT_POINT_COUNT;
 for(size_t i=0;i<curveCount;i++)cieloSchedulePoints[i]=DEFAULT_POINTS[i];
 if(preferences.putString("curve31",serializeCurve())==0){
   loadCurve();web.send(500,"text/plain","Error guardando Impacto 9.4");return;
 }
 preferences.putBool("pez94Active",true);lastTick=0;
 srvEvent("CURVA","Impacto Pez Verde 9.4 activada con copia de seguridad");
 web.send(200,"text/plain; charset=utf-8","Impacto 9.4 aplicado: magenta fuerte y dorado/cobre");
}
void pez94Restore(){
 if(!authorized())return;
 if(stormActive||manualMode||fullDemoRunning){web.send(409,"text/plain","Termina pruebas");return;}
 String copy=preferences.getString("pez94Backup","");
 LightPoint p[MAX_POINTS];size_t n=0;
 if(!parseCurve(copy,p,n)){web.send(409,"text/plain","No hay copia valida");return;}
 if(preferences.putString("curve31",copy)==0){web.send(500,"text/plain","Fallo NVS");return;}
 curveCount=n;for(size_t i=0;i<n;i++)cieloSchedulePoints[i]=p[i];
 preferences.putBool("pez94Active",false);lastTick=0;
 srvEvent("CURVA","Pez Verde restaurado a curva pre-9.4");
 web.send(200,"text/plain; charset=utf-8","Curva Pez Verde anterior restaurada");
}

void stormReportEndpoint(){
 if(!authorized())return;
 web.sendHeader("Content-Disposition","attachment; filename=iwagumi-tormenta-informe.txt");
 web.sendHeader("Cache-Control","no-store");
 web.send(200,"text/plain; charset=utf-8",stormReportText());
}

void stormFinish(const char* why){
 if(!stormActive)return;
 stormElapsedMs=millis()-stormStarted;
 stormEndDate=clockString();stormEndReason=String(why);
 stormHadError=stormEndReason!="10 minutos completados" && stormEndReason!="detenida desde la aplicacion";
 stormActive=false;stormWasFlash=false;chLiveEnabled=false;chLiveHasSample=false;
 chFramePauseMs=90;lastTick=0;stormPendingRestore=true;
 stormStatus=String("Finalizada: ")+String(why)+". Restaurando AUTO y curva Pez Verde.";
 srvEvent("TORMENTA",String("Terminada: ")+why+"; 2 relampagos planificados");
 stormLog(String("Finaliza: ")+why+"; recuperación de ambas luces pendiente");
 stormReportSave();
 if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
 chPhase=CH_RESTORE;chRetryAfter=0;
 chStatus=stormStatus;
 Serial.println("[TORMENTA] "+stormStatus);
}
void stormTick(uint32_t now){
 if(!stormActive)return;
 uint32_t elapsed=now-stormStarted;
 stormElapsedMs=elapsed;
 if(elapsed>=STORM_DURATION_MS){stormFinish("10 minutos completados");return;}
 if(!clockValid()){stormFinish("reloj no disponible");return;}
 uint32_t heapNow=ESP.getFreeHeap();
 if(!stormMinHeap||heapNow<stormMinHeap)stormMinHeap=heapNow;
 uint32_t minute=elapsed/60000UL;
 if(minute>stormLastMinuteLogged){
   stormLastMinuteLogged=minute;
   stormLog(String("Minuto ")+minute+": PV="+stormPezWrites+" CH="+stormChiWrites
         +" latenciaMax="+stormChiMaxGapMs+"ms, heap="+stormMinHeap);
 }
 bool flash=false;LightState pv;uint8_t r,g,b;
 stormTargets(elapsed,pv,r,g,b,flash);
 uint8_t lightning=(elapsed>=180000UL?1:0)+(elapsed>=360000UL?1:0);
 if(lightning>stormLastLightning){
   stormLastLightning=lightning;
   stormLog(String("Relámpago suave ")+lightning+" / 2");
 }
 // La pantalla de fondo actualiza cada ~20s salvo cuando empieza/termina el destello.
 bool pvDue=stormPezLast==0||now-stormPezLast>=STORM_PEZ_PERIOD_MS||flash!=stormWasFlash;
 if(pvDue){
   // Solo una luminaria BLE activa durante esta actualizacion.
   chDisconnect();chLiveHasSample=false;
   uint32_t beforePez=txBatches,beforeFail=bleFailures;
   stormPezAttempts++;
   applyState(pv);
   stormPezLast=millis();
   stormWasFlash=flash;
   if(txBatches>beforePez)stormPezWrites++;
   else stormPezSkipped++;
   if(bleFailures>beforeFail||!bleLastOK){
     stormPezFailures++;
     stormLog("ERROR Pez Verde: "+bleError);
     stormFinish("sin enlace Pez Verde");return;
   }
 }
 now=millis();
 if(stormChiLast==0||now-stormChiLast>=STORM_CHI_PERIOD_MS||pvDue){
   stormChiLast=now;
   uint32_t started=millis();
   if(stormLastChiStartMs){
      stormChiLastGapMs=started-stormLastChiStartMs;
      if(stormChiLastGapMs>stormChiMaxGapMs)stormChiMaxGapMs=stormChiLastGapMs;
   }
   stormLastChiStartMs=started;
   if(!(chClient&&chClient->isConnected()&&chTx))stormChiReconnections++;
   if(!chConnect()){
     stormChiFailures++;stormLog("ERROR Chihiros: conexión BLE");
     stormFinish("conexion Chihiros fallida");return;
   }
   // Seguir la proteccion al reinicio verificada en 9.2.8.
   if(!chRestorePending){preferences.putBool("chAutoRestore",true);chRestorePending=true;}
   chFramePauseMs=35;
   uint32_t framesBefore=chWriteFrames;
   if(!chSendGradual(r,g,b,!chLiveHasSample)){
     stormChiFailures++;stormLog("ERROR Chihiros: escritura GATT");
     chDisconnect();stormFinish("escritura Chihiros fallida");return;
   }
   stormChiLastTxMs=millis()-started;
   if(stormChiLastTxMs>stormChiMaxTxMs)stormChiMaxTxMs=stormChiLastTxMs;
   chLiveR=r;chLiveG=g;chLiveB=b;chLiveHasSample=true;chLiveLastSent=millis();
   if(chWriteFrames>framesBefore)stormChiWrites++;
   else stormChiSkipped++;
 }
 stormStatus=String("Tormenta ") + String(elapsed/1000UL) + " / 600 s. Coordinación BLE en marcha.";
}
void stormStart(){
 if(!authorized())return;
 if(web.arg("confirm")!="storm600"){web.send(403,"text/plain","Confirmar expresamente la tormenta");return;}
 if(!clockValid()||wifiAttempting||wifiConnectPending||chLiveEnabled||chRestorePending||chPhase!=CH_IDLE||manualMode||fullDemoRunning){
   web.send(409,"text/plain; charset=utf-8","Requiere hora valida, AUTO libre y ninguna otra prueba activa.");return;
 }
 uint32_t t=secondOfDay();
 if(t<15UL*3600UL+40UL*60UL||t>=21UL*3600UL){
   web.send(409,"text/plain; charset=utf-8","Tormenta solo entre 15:40 y 21:00 para no interrumpir amaneceres/atardeceres ni a los peces de noche.");return;
 }
 stormActive=true;chLiveEnabled=true;chLiveHasSample=false;
 stormStarted=millis();stormPezLast=0;stormChiLast=0;stormChiWrites=0;stormPezWrites=0;
 stormLastLightning=0;stormWasFlash=false;stormStatus="Nubes entrando. Ensayo 10 minutos.";
 stormRunNumber=preferences.getUInt("stormRun",0)+1;preferences.putUInt("stormRun",stormRunNumber);
 stormRunDate=clockString();stormEndDate="";stormEndReason="";stormElapsedMs=0;
 stormPezAttempts=0;stormPezSkipped=0;stormPezFailures=0;
 stormChiReconnections=0;stormChiSkipped=0;stormChiFailures=0;
 stormChiLastGapMs=0;stormChiMaxGapMs=0;stormChiLastTxMs=0;stormChiMaxTxMs=0;
 stormLastChiStartMs=0;stormLastMinuteLogged=0;stormMinHeap=ESP.getFreeHeap();
 stormPendingRestore=false;stormPezRestored=false;stormChiAutoSent=false;
 stormHadError=false;stormReportSaved=false;stormEventCount=0;stormLastReport="";
 preferences.putBool("stormInProgress",true);
 stormLog("Inicio manual. Aurora/Pez Verde no se modifican en NVS.");
 srvEvent("TORMENTA","Iniciada por usuario, maximo 600 s");
 stormLog("Plan: 10min, relámpagos suaves a 180s y 360s; AUTO al final.");
 web.send(200,"text/plain; charset=utf-8","Tormenta suave iniciada; 2 relampagos, recuperacion AUTO al terminar.");
}
void stormStop(){
 if(!authorized())return;
 if(stormActive){stormFinish("detenida desde la aplicacion");}
 web.send(200,"text/plain; charset=utf-8","Tormenta detenida. Recuperando curvas y AUTO.");
}

void chihirosTick(uint32_t now){
// Durante pruebas activas la bandera chAutoRestore marca seguridad tras reboot,
 // NO autoriza enviar AUTO entre cada lote BLE.
 if(chPhase==CH_IDLE && chRestorePending && !chLiveEnabled)chPhase=CH_RESTORE;
 if(chPhase==CH_IDLE && chEveningEnabled){chEveningTick(now);return;}
 if(chPhase==CH_IDLE && chLiveEnabled){chLiveTick(now);return;}
 if(chPhase==CH_IDLE)return;
 // Restaurar AUTO incluso si ATOM reinicia y aun no tiene hora valida.
 if(chPhase==CH_RESTORE){
  if(chRetryAfter && (int32_t)(now-chRetryAfter)<0)return;
  chRetryAfter=now+15000UL;
  chAutoAttempts++;
  cieloEnter(22);
  bool chAutoReady=chConnect() && chAuto();
  cieloLeave();
  if(!chAutoReady){
   chFailures++;chDisconnect();
   srvEvent("ERROR_AUTO","AUTO Chihiros pendiente; retry 15 s");
   chStatus="ERROR: AUTO no confirmado; reintentando cada 15 segundos";return;
  }
  chDisconnect();chFramePauseMs=90;
  if(stormPendingRestore&&!stormChiAutoSent){
    stormChiAutoSent=true;stormLog("Chihiros: comando AUTO transmitido por BLE (no confirmado visualmente)");
  }
  chRestorePending=false;
  preferences.remove("chAutoRestore");
  chPhase=CH_IDLE;chStep=0;
  chStatus="AUTO enviado por BLE; comprobar fisicamente My Chihiros";
  if(chLastTest!=CT_NONE && chTestReports[int(chLastTest)].length()>0
     && chTestReports[int(chLastTest)].indexOf("AUTO enviado")<0){
    chTestReports[int(chLastTest)] += " | AUTO enviado BLE";
  }
  Serial.println("[CHIHIROS] AUTO enviado por BLE");
  return;
 }
 // La rampa solo existe cuando el usuario pulsa el boton en horario seguro.
 if(chPhase==CH_PREVIEW){
    if(chPreviewSent){
      if((int32_t)(now-chHoldUntil)>=0){
        chPhase=CH_RESTORE;chRetryAfter=0;
        chStatus="Vista de 8 segundos finalizada; restaurando AUTO";
      }
      return;
    }
    if(!chConnect()){
      chFailures++;chDisconnect();chPhase=CH_IDLE;
      chStatus="No conecta Chihiros; no se han enviado colores";return;
    }
    if(!chRestorePending){
      preferences.putBool("chAutoRestore",true);
      chRestorePending=true;
    }
    bool sent=chManual(1,chGreen) && chManual(2,chBlue) && chManual(0,chRed);
    chDisconnect();
    if(!sent){
      chFailures++;chPhase=CH_RESTORE;chRetryAfter=0;
      chStatus="Error al enviar RGB; restaurando AUTO";return;
    }
    chHoldUntil=millis()+CH_PREVIEW_MS;
    chPreviewSent=true;
    chStatus="Chihiros RGB "+String(chRed)+"/"+String(chGreen)+"/"+String(chBlue)+" por 8 s; despues AUTO";
    return;
  }
 if(chPhase!=CH_RAMP)return;
 if(!clockValid()){
  chPhase=CH_RESTORE;chRetryAfter=0;return;
 }
 if(chLastStep && now-chLastStep<1200UL)return;
 static const uint8_t levels[]={1,2,3,4,3,2,1};
 if(chStep>=sizeof(levels)){
  chPhase=CH_RESTORE;chRetryAfter=0;
  chStatus="Fin de prueba; restaurando AUTO";return;
 }
 if(!chConnect()){
  chFailures++;chPhase=chRestorePending?CH_RESTORE:CH_IDLE;chRetryAfter=0;
  chStatus="No se puede conectar; Chihiros no modificada si era primera orden";
  return;
 }
 // Marcar PERSISTENTEMENTE antes de la primera orden manual.
 if(!chRestorePending){
  preferences.putBool("chAutoRestore",true);chRestorePending=true;
 }
 bool sent=true;
 if(chStep==0){
  sent=chManual(1,0) && chManual(2,0); // Verde y azul apagados para probar rojo.
 }
 if(sent)sent=chManual(0,levels[chStep]);
 chDisconnect(); // Un solo cliente activo: igual que Pez Verde V7.
 if(!sent){
  chFailures++;chStatus="Escritura BLE fallida; recuperando AUTO";
  chPhase=CH_RESTORE;chRetryAfter=0;return;
 }
 chStatus="Probando rojo "+String(levels[chStep])+" %; "+String(chStep+1)+"/7";
 chStep++;chLastStep=millis();
 if(chStep>=sizeof(levels)){chPhase=CH_RESTORE;chRetryAfter=0;}
}
#include "../src/service_v953.h"
#include "../src/cielo943_stability.h"
#include "../src/cielo953_cloud_ota.h"
#include "../src/cielo953_report.h"
#include "../src/cielo953_cloud.h"

void setup(){
  Serial.begin(115200);delay(250);
  led(18,0,0);
  Serial.println("IWAGUMI CIELO V9.5.3: inicio");
  // Iniciar en AP estable. Mantener modem sleep ACTIVADO para coexistencia BLE.
  // Captura USB 18/10: "Should enable WiFi modem sleep when both WiFi and Bluetooth are enabled".
  WiFi.persistent(false);WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP);WiFi.setSleep(true);
  wifiApOk=WiFi.softAP(AP_NAME,AP_PASS,1,0,2);
  WiFi.onEvent(observeWifi);
  if(!wifiApOk){fwError="Error Wi-Fi AP";led(16,10,0);}
  else {led(0,15,0);Serial.println("Wi-Fi Iwagumi-RGB activo");}
  startWeb();
  // La interfaz esta lista ANTES de inicializar BLE. Router deshabilitado al arrancar.
  preferences.begin("iwagumi-rgb",false);
  wifiBootSerial=preferences.getUInt("wfBoots",0)+1;
  preferences.putUInt("wfBoots",wifiBootSerial);
  wifiAttemptSerial=preferences.getUInt("wfSerial",0);
  wifiStage=preferences.getString("wfStage","No probada");
  wifiLastResult=preferences.getString("wfResult","Sin probar");
  wifiFailureReason=preferences.getUChar("wfReason",0);
  // En 9.2 anterior estos campos no existian. Solo podremos diagnosticar
  // persistentemente a partir de esta version, sin inventar fallos pasados.
  if((wifiLastResult=="En curso"||wifiLastResult=="Pendiente")
      && esp_reset_reason()==ESP_RST_PANIC){
    wifiLastResult="INTERRUMPIDA POR PANIC";
    preferences.putString("wfResult",wifiLastResult);
  }
  loadCurve();loadChiCurve();
  srvInit();cieloStabilityBoot();
  cielo95MigrateIntensePreset();
  stormLastReport=preferences.getString("stormReport","");
  stormRunNumber=preferences.getUInt("stormRun",0);
  if(preferences.getBool("stormInProgress",false)){
    stormLastReport+="\nINTERRUMPIDA: reinicio durante la tormenta o antes de terminar recuperación; causa de reinicio "+
      String(int(esp_reset_reason()))+". AUTO Chihiros se reintentará si estaba pendiente.\n";
    preferences.putString("stormReport",stormLastReport);
    preferences.putBool("stormInProgress",false);
  }
  // Si una prueba Chihiros se interrumpio por reinicio, AUTO tiene prioridad absoluta.
  chRestorePending=preferences.getBool("chAutoRestore",false);
  if(chRestorePending){chPhase=CH_RESTORE;chRetryAfter=0;chStatus="Reinicio: recuperar AUTO Chihiros";}
  // Nunca confiar en credenciales heredadas de versiones anteriores.
  preferences.remove("wifiSsid");preferences.remove("wifiPass");
  wifiSsid=preferences.getString("homeSsid","");
  wifiPass=preferences.getString("homePass","");
  homeFailCount=preferences.getUChar("homeFail",0);
  wifiRecoveryAttempts=preferences.getUChar("wfAutoBudget",0);
  homeSaved=wifiSsid.length()>0 && wifiPass.length()>=8;
  // Red local siempre disponible AL ARRANQUE. Un unico reintento diferido,
  // y el siguiente inicio sera solamente AP si hubo un fallo guardado.
  if(homeSaved && homeFailCount==0){
    wifiConnectPending=true;wifiTryingSaved=true;wifiPendingAt=millis()+6500UL;
    wifiStatus="Red local lista; probaremos Wi-Fi de casa en 6 segundos";
  }else if(homeSaved){
    wifiRecoveryAfter=wifiRecoveryAttempts<WIFI_AUTO_RECOVERY_LIMIT?millis()+600000UL:0;
    wifiStatus=wifiRecoveryAfter?"Wi-Fi doméstica: recuperación segura programada":"Wi-Fi doméstica en pausa tras agotar tres reintentos; prueba manualmente";
  }else{
    wifiSsid="";wifiPass="";
    wifiStatus="Iwagumi-RGB lista; Wi-Fi de casa sin configurar";
  }
  setenv("TZ",MADRID_TZ,1);tzset();
  // El equipo siempre arranca en modo local seguro: nunca se conecta al router solo.
  BLEDevice::init("IWAGUMI-CIELO");
  scanner=BLEDevice::getScan();
  scanner->setActiveScan(true);
  scanner->setInterval(100);scanner->setWindow(75);
  lastBleAttempt=millis();
  Serial.println("Panel: http://192.168.4.1 (no hay ordenes hasta sincronizar hora)");
}
void loop(){
  cieloPulse();
  web.handleClient();
  srvTick();
  cielo95CloudTick();
  uint32_t now=millis();
  if(wifiConnectPending && (int32_t)(now-wifiPendingAt)>=0){
    // La recuperacion AUTO de Chihiros tiene prioridad sobre Wi-Fi.
    if(chPhase==CH_IDLE && !chRestorePending && !chLiveEnabled && !manualMode && !fullDemoRunning)beginHomeWifi();
    else wifiPendingAt=now+2000UL;
  }
  if(wifiAttempting){
    if(WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0)){
      wifiAttempting=false;wifiFailed=false;homeFailCount=0;
      preferences.putUChar("homeFail",0);
      wifiRecoveryAttempts=0;wifiRecoveryAfter=0;preferences.putUChar("wfAutoBudget",0);
      if(!wifiTryingSaved){
        preferences.putString("homeSsid",wifiSsid);
        preferences.putString("homePass",wifiPass);
      }
      homeSaved=true;wifiTryingSaved=false;
      wifiStatus="Router conectado";wifiFailureReason=0;
      wifiMark("CONECTADA","Conectada");preferences.putUChar("wfReason",0);
      wifiMdnsUp=MDNS.begin("iwagumi-cielo");
      if(!ntpStarted){
        configTzTime(MADRID_TZ,"pool.ntp.org","time.google.com","es.pool.ntp.org");
        ntpStarted=true;
      }
      Serial.println("[WIFI] Casa OK, IP="+WiFi.localIP().toString()+", mDNS="+boolStr(wifiMdnsUp));
    }else if(now-wifiAttemptStart>=WIFI_CONNECT_TIMEOUT_MS){
      if(wifiTryingSaved){
        homeFailCount=1;preferences.putUChar("homeFail",homeFailCount);
      }
      wifiFailureReason=wifiEventReason;
      preferences.putUChar("wfReason",wifiFailureReason);
      wifiMark("TIMEOUT_12S","Fallida");
      wifiFailed=true;switchToLocalOnly();
      wifiStatus="Fallo al conectar (motivo "+String(wifiFailureReason)+"); Iwagumi-RGB recuperada";
    }else{
      // Suspende busquedas BLE durante la asociacion; no bloquear el servidor web.
      delay(8);
      return;
    }
  }
  if(!wifiAttempting && !wifiFailed && homeSaved && WiFi.status()!=WL_CONNECTED && WiFi.getMode()==WIFI_AP_STA){
    // No entrar en un bucle Wi-Fi / BLE: restaurar AP sin reintentar.
    homeFailCount=1;preferences.putUChar("homeFail",1);
    wifiFailureReason=wifiEventReason;
    preferences.putUChar("wfReason",wifiFailureReason);
    wifiMark("ROUTER_DESCONECTADO","Desconectada");
    wifiFailed=true;switchToLocalOnly();
    wifiStatus="Router desconectado; red local recuperada";
  }
  // 9.5.3: una reconexión periódica SOLO con credenciales previamente válidas.
  // Nunca durante ensayos de luces o control Chihiros, y máximo tres veces
  // hasta un éxito/manual, para evitar bucles de reinicios BLE/Wi-Fi.
  if(homeSaved && homeFailCount>0 && WiFi.getMode()==WIFI_AP &&
     !wifiAttempting && !wifiConnectPending && wifiRecoveryAfter &&
     (int32_t)(now-wifiRecoveryAfter)>=0 &&
     wifiRecoveryAttempts<WIFI_AUTO_RECOVERY_LIMIT &&
     chPhase==CH_IDLE && !chRestorePending && !chLiveEnabled &&
     !chEveningEnabled && !stormActive && !manualMode && !fullDemoRunning){
       wifiSsid=preferences.getString("homeSsid","");
       wifiPass=preferences.getString("homePass","");
       if(wifiSsid.length() && wifiPass.length()>=8){
         ++wifiRecoveryAttempts;
         preferences.putUChar("wfAutoBudget",wifiRecoveryAttempts);
         wifiTryingSaved=true;wifiConnectPending=true;
         wifiPendingAt=now+2500UL;
         wifiRecoveryAfter=0;
         wifiStatus="Reintento Wi-Fi limitado "+String(wifiRecoveryAttempts)+"/3";
         srvEvent("WIFI_RECUPERACION","Prueba espaciada de router con retorno a Iwagumi-RGB");
       } else wifiRecoveryAfter=0;
  }
  // Tormenta temporal opt-in: no ejecutar programacion normal mientras esta activa.
  if(stormActive){
    stormTick(now);
    if(stormActive){delay(10);return;}
  }
  // Recuperar AUTO aun tras reinicio sin reloj.
  chihirosTick(now);
  // Seguridad: sin reloj NO se envian ordenes ni se busca conectar al fondo.
  if(!clockValid()){delay(10);return;}
  // No mantener un enlace BLE abierto y ocioso; conectar justo antes de enviar.
  if(fullDemoRunning){tickFullDemo(now);delay(7);return;}
  if(manualMode && (int32_t)(millis()-manualUntil)>=0){manualMode=false;lastTick=0;}
  // Evitar tormentas de reconexiones BLE de Pez Verde cuando CIELO controla Chihiros.
  // Durante los dos bloqueos 9.4 hubo hasta 12 conexiones PV/min; limitar a <=5/min.
  const uint32_t pvCadence=chEveningEnabled?12000UL:SEND_INTERVAL_MS;
  if(now-lastTick>=pvCadence || lastTick==0){
    lastTick=now;
    if(manualMode)applyState(manualState);
    else {
      LightState desired=evaluateSchedule(cieloSchedulePoints,curveCount,secondOfDay());
      applyState(desired);
      if(stormPendingRestore&&!stormPezRestored&&bleLastOK
         &&lastState.r==desired.r&&lastState.g==desired.g&&lastState.b==desired.b
         &&lastState.brightness==desired.brightness&&powerIsOn==desired.on){
        stormPezRestored=true;
        stormLog("Pez Verde: valores de curva normal reenviados/confirmados por software");
      }
    }
    if(stormPendingRestore&&stormChiAutoSent&&stormPezRestored){
      stormPendingRestore=false;
      stormLog("Restauración software completada. Verificar físicamente las DOS luces.");
      srvEvent("AUTO","Restauracion de dos luces por software; verificacion visual imprescindible");
      stormReportSave();
      preferences.putBool("stormInProgress",false);
    }
  }
  delay(10);
}
