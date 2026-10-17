#pragma once
#include <Arduino.h>
static const char UI_HTML[] PROGMEM = R"IWAGUMI_UI(<!doctype html><html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#090b0f"><title>IWAGUMI CIELO · Control</title><style>:root{color-scheme:dark;--bg:#090b0f;--card:#1d1f24;--card2:#25272d;--line:#34363e;--text:#f6f6f8;--sub:#a3a5af;--red:#fa4850;--green:#63ce51;--blue:#4488fa;--teal:#4ce2ca}
*{box-sizing:border-box}html{scroll-behavior:smooth}body{margin:0;background:var(--bg);color:var(--text);font:15px -apple-system,BlinkMacSystemFont,"Segoe UI",Arial,sans-serif;padding:env(safe-area-inset-top) max(15px,env(safe-area-inset-right)) 50px max(15px,env(safe-area-inset-left))}button,input,select{font:inherit}button{cursor:pointer;touch-action:manipulation}button:disabled{opacity:.4;cursor:default}.app{max-width:800px;margin:auto}.header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:26px 2px 24px}.brand{display:flex;align-items:center;gap:13px}.logo{width:41px;height:41px;border-radius:13px;background:linear-gradient(125deg,#b22b31,#f96367);display:grid;place-items:center;font-weight:900;font-size:17px;color:#fff}.brand h1{font-size:21px;margin:0;letter-spacing:-.4px;font-weight:730}.brand small{display:block;font-size:11px;color:var(--sub);margin-top:3px}.state{display:flex;gap:7px;flex-direction:column;align-items:end;font-size:11px;color:var(--sub)}.pill{background:#20252b;border:1px solid #3f4948;border-radius:20px;padding:6px 9px}.dot{display:inline-block;width:8px;height:8px;border-radius:50%;background:#f0a75b;margin-right:5px}.dot.ok{background:#55d59c}.tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:11px;margin:0 0 20px}.tab{border:1px solid transparent;background:#242529;border-radius:24px;color:#e5e5e8;padding:15px 4px;font-size:16px}.tab.active{border:1.5px solid var(--red);background:#492329;color:#fff}.panel{display:none}.panel.active{display:block}.card{border-radius:23px;background:var(--card);padding:19px 17px;margin:0 0 17px;border:1px solid #24272b}.section{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:13px}.section h2{font-size:16px;font-weight:650;margin:0}.muted{color:var(--sub);font-size:12px;line-height:1.5}.chartbox{background:#202225;border-radius:18px;padding:12px 8px 6px;touch-action:pan-y}.legend{display:flex;gap:14px;align-items:center;flex-wrap:wrap;margin:0 8px 9px;font-size:11px;color:var(--sub)}.legend span:before{content:"";width:9px;height:3px;display:inline-block;background:var(--lc);vertical-align:middle;border-radius:3px;margin-right:5px}#graph{display:block;width:100%;height:270px;touch-action:pan-y}#graph:focus{outline:2px solid #7a848f;border-radius:8px}.timechip{position:absolute;top:19px;left:50%;transform:translateX(-50%);background:#26685dba;color:#9cf9e9;padding:4px 7px;border-radius:3px;font-size:12px;pointer-events:none}.graphwrap{position:relative}.graphcaption{display:flex;justify-content:space-between;margin:5px 8px 2px;font-size:11px;color:var(--sub)}.sectionline{border-top:1px solid var(--line);margin:18px 0}.selector{display:flex;gap:9px;align-items:center;margin-bottom:13px}.selector select,.field{border:1px solid #52535b;background:#131518;color:#f5f5f6;border-radius:10px;padding:11px 12px;width:100%;min-width:0}.selector select{flex:1}.selector label{font-size:12px;color:var(--sub)}.selector input{width:122px}.helper{font-size:12px;color:#c1c1ca;margin:7px 0 12px}.sliderrow{display:grid;grid-template-columns:54px 42px minmax(50px,1fr) 42px 62px;gap:10px;align-items:center;margin:13px 0}.sliderrow .name{font-size:16px}.sliderrow .number{text-align:right;font-variant-numeric:tabular-nums;font-size:17px}.adjust{border:1px solid #9a9ba8;background:transparent;color:white;border-radius:50%;height:36px;width:36px;font-size:22px;display:flex;align-items:center;justify-content:center}.sliderrow input{width:100%;accent-color:var(--c);cursor:pointer;height:22px}.brightness{display:flex;justify-content:space-between;align-items:center;margin:15px 0 8px;font-weight:600}.brightness input{width:100%;accent-color:#e6e6ed}.btnrow{display:grid;grid-template-columns:repeat(2,1fr);gap:11px;margin:18px 0 4px}.btn{background:#2a2b30;border:1px solid #4b4c53;border-radius:12px;color:white;padding:13px 9px;font-weight:550}.btn.primary{background:#f04c52;border-color:#f04c52;color:white}.btn.ghost{background:#24262b}.btn.tiny{padding:8px 9px;font-size:12px}.btn.warning{color:#f9b5a7}.btn:focus-visible,select:focus-visible,input:focus-visible{outline:2px solid var(--teal);outline-offset:2px}.swatch{border:1px solid #656a76;border-radius:15px;min-height:86px;background:#c8dce6;box-shadow:inset 0 0 36px #0003}.twocol{display:grid;grid-template-columns:1fr 1fr;gap:11px}.row{display:flex;align-items:center;justify-content:space-between;gap:12px}.colorbar{height:16px;border-radius:20px;background:linear-gradient(90deg,#0000,#c8dce6 20%,#c8dce6 70%,#e6b068 88%,#000);margin-top:14px}.clock{font-size:27px;font-weight:700;letter-spacing:-.7px;font-variant-numeric:tabular-nums}.statusrow{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}.stat{padding:14px 10px;background:#292c31;border-radius:13px;min-width:0}.stat strong{display:block;font-size:15px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;margin-top:7px}.summary{padding:14px 15px;border:1px solid #42454e;border-radius:13px;background:#16191e;margin-top:12px}.summary strong{display:block;margin-bottom:4px}.timeline{width:100%;accent-color:var(--teal);margin:15px 0}.modal-overlay{display:none;position:fixed;inset:0;background:#000b;z-index:10;align-items:center;justify-content:center;padding:16px}.modal-overlay.on{display:flex}.modal{max-width:480px;width:100%;background:#23252b;border:1px solid #555760;border-radius:21px;padding:22px;max-height:85vh;overflow:auto}.modal h2{margin-top:0}.stack{display:grid;gap:11px}.stack label{font-size:12px;color:var(--sub);display:grid;gap:7px}.stack input,.stack select{padding:11px;border-radius:10px;background:#15181d;border:1px solid #565861;color:white;width:100%}.inline{display:flex;align-items:center;gap:10px;flex-wrap:wrap}.notice{min-height:24px;margin:15px 2px;font-size:12px;color:#ecbd88}.warningtext{font-size:12px;color:#f1bd9e}.preset{display:flex;align-items:center;justify-content:space-between;padding:10px 0;border-bottom:1px solid #41444b}.footer{text-align:center;color:#81838c;font-size:11px;margin:17px auto;line-height:1.6}.hide{display:none!important}#pointmeta{font-size:12px;color:#a4a4ad;margin:5px 0 10px}.badge{display:inline-flex;padding:4px 8px;border-radius:12px;background:#304843;color:#a5e9d8;font-size:10px}.iconbtn{border:none;background:transparent;color:var(--sub);font-size:22px}#previewdot{height:19px;width:19px;background:#c8dce6;display:inline-block;border-radius:50%;box-shadow:0 0 12px #bbc}.range-label{font-variant-numeric:tabular-nums}.peek{display:flex;align-items:center;gap:10px;padding:9px 0;color:#b7bac3;font-size:12px}@media(max-width:550px){.header{margin-top:17px}.brand h1{font-size:18px}.brand small{font-size:10px}.card{padding:14px 12px;border-radius:19px}.tab{padding:12px 4px;font-size:14px}.sliderrow{grid-template-columns:40px 33px minmax(35px,1fr) 33px 51px;gap:7px}.adjust{width:32px;height:32px;font-size:20px}.sliderrow .number{font-size:15px}.statusrow{gap:6px}.stat{padding:12px 7px}.stat strong{font-size:12px}#graph{height:240px}.graphcaption{font-size:10px}}
.time-entry{display:flex;align-items:center;gap:7px;flex-wrap:wrap;margin:12px 0}.time-entry input[type=time]{width:132px;padding:10px 8px;border-radius:10px;border:1px solid #5b6471;background:#15181d;color:white;font-weight:650}.time-entry input:disabled{opacity:.5}.moments{display:flex;overflow-x:auto;scroll-snap-type:x proximity;gap:6px;padding:8px 0 13px;-webkit-overflow-scrolling:touch}.moments button{flex:0 0 auto;scroll-snap-align:start;padding:8px 10px;border:1px solid #4a4c57;border-radius:11px;color:#e7e7ea;background:#292a31;font:600 12px -apple-system,Arial}.moments button.active{background:#543239;border-color:#e36b64}.color-preview{display:grid;grid-template-columns:1fr 1fr;gap:11px;margin:8px 0 14px}.color-tile{height:62px;border:1px solid #525866;border-radius:13px;background:#aab}.color-preview small{color:#b8bac4;font-size:11px;display:block;margin:6px 0}.wifi-note{padding:10px 12px;background:#26292f;border-radius:12px;font-size:12px;color:#d8dae0}.wifi-failure{color:#f7b49a}.new-editor-info{color:#c7bcb0;font-size:12px;margin:6px 0 10px}
.sim-live{background:#252730;padding:11px 12px;border-radius:13px;margin:12px 0;line-height:1.5;font-size:12px;color:#e0e3e9}.sim-gradient{width:100%;height:23px;border-radius:12px;background:#141518;border:1px solid #454650;margin-top:10px;position:relative;overflow:hidden}.sim-marker{position:absolute;top:0;bottom:0;width:2px;background:#fff;box-shadow:0 0 6px #fff;left:0;pointer-events:none}.sim-graph{display:block;width:100%;height:158px;margin:11px 0 5px;background:#222429;border-radius:10px}.sim-clock-row{display:flex;justify-content:space-between;color:#aeb0bc;font-size:11px;margin:6px 0}.btn.sim-stop{border-color:#bf7b74;color:#ffd4c6}.sim-small{font-size:12px;color:#bebfc9;line-height:1.5}.sim-actions{display:grid;grid-template-columns:1fr 1fr;gap:9px}@media(max-width:550px){.tabs{gap:6px}.tab{font-size:12px;padding:12px 3px}}
.manual-numbers{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px;margin:10px 0}.manual-numbers label{min-width:0;color:#b8bcc7;font-size:12px;font-weight:600}.manual-numbers input{box-sizing:border-box;width:100%;height:44px;margin-top:5px;border-radius:9px;padding:8px 6px;font-size:17px;background:#262933;color:#fff;border:1px solid #535763;text-align:center}.manual-numbers input:focus{outline:2px solid #d5a1a3}@media(max-width:380px){.manual-numbers{gap:4px}.manual-numbers input{font-size:15px;padding:4px}}
</style></head><body><main class="app">
<header class="header"><div class="brand"><div class="logo">I</div><div><h1>IWAGUMI CIELO</h1><small>Retroiluminación · ELK-BLEDOB</small></div></div><div class="state"><span class="pill" id="blePill"><span class="dot"></span>Bluetooth</span><span id="clockSmall">Esperando hora…</span></div></header>
<nav class="tabs" aria-label="Modo de control"><button class="tab active" data-tab="custom">Personalizar</button><button class="tab" data-tab="manual">Manual</button><button class="tab" data-tab="auto">Auto</button><button class="tab" data-tab="simulator">Simular</button></nav>
<section id="custom" class="panel active"><div class="card"><div class="section"><h2>Curva de iluminación</h2><button class="btn tiny" id="helpBtn">Ayuda</button></div><div class="chartbox"><div class="legend"><span style="--lc:var(--red)">Rojo</span><span style="--lc:var(--green)">Verde</span><span style="--lc:var(--blue)">Azul</span><span style="--lc:#f4e5be">Brillo real (---)</span></div><div class="graphwrap"><canvas id="graph" role="img" tabindex="0" aria-label="Gráfico RGB de 24 horas. Toca un punto para editarlo."></canvas><span class="timechip" id="timeChip">15:40</span></div><div class="graphcaption"><span>14:00</span><span>16:00</span><span>18:00</span><span>20:00</span><span>22:00</span><span>00:00</span></div></div><div class="helper">Gráfica ampliada de 14:00 a 00:00 para editar con precisión. Selecciona un momento debajo, escribe la hora directamente y modifica color o brillo. La línea crema representa el brillo físico.</div><div class="moments" id="momentChips" aria-label="Momentos de la curva"></div><div class="selector"><label for="pointSelect">Momento</label><select id="pointSelect" aria-label="Selecciona un momento horario"></select></div><div class="time-entry"><label for="pointTimeDirect">Hora exacta</label><input id="pointTimeDirect" type="time" step="60"><button class="btn tiny" id="editTime">Cambiar hora</button></div><p class="new-editor-info">Para añadir un momento, pulsa «+ Añadir hora» e introduce directamente a qué hora quieres que cambie la curva.</p><div class="row" style="margin:9px 0 6px"><div id="pointmeta"></div><label class="muted" style="white-space:nowrap"><input type="checkbox" id="percentMode" checked> RGB en %</label></div><div id="sliders"></div><div class="brightness"><span>Brillo físico del fondo</span><strong id="brightnessText">35 %</strong></div><input type="range" min="0" max="100" id="brightness" aria-label="Brillo físico del fondo"><div class="btnrow"><button class="btn" id="addPoint">+ Añadir hora</button><button class="btn warning" id="deletePoint">Eliminar punto</button><button class="btn" id="saveAs">Guardar como…</button><button class="btn" id="loadPreset">Cargar</button><button class="btn" id="previewBtn">Previsualizar</button><button class="btn" id="resetBtn">Restaurar</button></div><button class="btn primary" id="saveCurve" style="width:100%;margin-top:12px">Guardar en el ATOM</button><div class="muted" style="margin-top:10px">Los cambios de los deslizadores no llegan a la pantalla hasta que los guardas. Previsualizar simula la curva sin encender los LED.</div></div></section>
<section id="manual" class="panel"><div class="card"><div class="section"><h2>Control manual</h2><span class="badge">Prueba controlada</span></div><div class="color-preview"><div><div class="color-tile" id="manualSwatch"></div><small>Color RGB sin atenuar</small></div><div><div class="color-tile" id="manualDim"></div><small>Intensidad aproximada</small></div></div><div class="helper">Elige un color RGB y un brillo físico independientes. Puedes ensayar sin enviar señales; la prueba física dura 30 segundos a cualquier hora y después vuelve a AUTO. Para valores exactos, escribe los números RGB y brillo.</div><div class="inline"><input type="color" id="manualColor" value="#c8dce6" style="width:62px;height:45px;background:transparent;border:0"><strong id="manualRGB">200 / 220 / 230</strong></div><div class="manual-numbers"><label>R · 0–255<input type="number" id="manualR" min="0" max="255" step="1" inputmode="numeric" value="200"></label><label>G · 0–255<input type="number" id="manualG" min="0" max="255" step="1" inputmode="numeric" value="220"></label><label>B · 0–255<input type="number" id="manualB" min="0" max="255" step="1" inputmode="numeric" value="230"></label><label>Brillo %<input type="number" id="manualBrightNumber" min="0" max="100" step="1" inputmode="numeric" value="20"></label></div><div class="brightness"><span>Brillo</span><strong id="manualBrightText">20 %</strong></div><input type="range" id="manualBright" min="0" max="100" value="20" style="width:100%;accent-color:var(--teal)"><div class="btnrow"><button class="btn primary" id="manualApply">Enviar durante 30 s</button><button class="btn" id="manualStop">Volver a Auto</button></div><p class="warningtext">Prueba también disponible de noche. Puede alterar el descanso de los peces incluso con luz roja: utiliza pocos segundos y un brillo muy bajo.</p></div></section>
<section id="auto" class="panel"><div class="card"><div class="section"><h2>Estado automático</h2><span class="badge" id="modeBadge">AUTO</span></div><div class="clock" id="liveClock">--:--:--</div><p class="muted">Hora de Madrid · sincronizada desde el iPhone o Wi-Fi 2,4 GHz</p><div class="statusrow"><div class="stat"><span class="muted">Bluetooth</span><strong id="bleStat">…</strong></div><div class="stat"><span class="muted">Reloj</span><strong id="ntpStat">…</strong></div><div class="stat"><span class="muted">Wi-Fi</span><strong id="wifiStat">…</strong></div></div><div class="summary"><strong>Color RGB y brillo físico actuales</strong><span id="currentRGB">0 / 0 / 0</span> <span id="previewdot"></span><div class="muted" id="ipLabel" style="margin-top:8px">IP local pendiente</div></div><div class="btnrow"><button class="btn" id="goAuto">Reanudar Auto</button><button class="btn" id="wifiBtn">Configurar Wi-Fi</button></div><div class="summary"><strong>Transmisiones reales del ATOM</strong><p class="muted" id="txInfo">Esperando datos de Bluetooth...</p><p class="muted" id="txNote">Se muestra cuándo el ATOM escribe una orden. No confirma que el controlador LED la aplique físicamente.</p><button class="btn" id="reapplyBtn" style="width:100%">Reenviar ahora el color y brillo del horario</button></div><div class="summary" id="chihirosExperiment"><strong>Chihiros WRGB II Slim 60 · Prueba experimental</strong><p class="muted">Ensayo de 7 niveles rojos, entre 1 y 4 %, durante unos 10 segundos. El ATOM debe volver a enviar AUTO inmediatamente. Disponible también de noche con confirmación; evita iluminar a los peces más de lo necesario. Pez Verde mantiene su curva.</p><p id="chTestStatus" class="muted">Pendiente. No se ha enviado nada a Chihiros.</p><p id="chTestStats" class="muted">Tramas: 0 · fallos: 0</p><p class="muted">Prueba manual Chihiros (0–100 % por canal). Por defecto, rojo al 1 % y verde/azul apagados:</p><div class="manual-numbers"><label>Rojo %<input id="chManualR" type="number" min="0" max="100" step="1" inputmode="numeric" value="1"></label><label>Verde %<input id="chManualG" type="number" min="0" max="100" step="1" inputmode="numeric" value="0"></label><label>Azul %<input id="chManualB" type="number" min="0" max="100" step="1" inputmode="numeric" value="0"></label></div><button id="chTestManual" class="btn" style="width:100%;margin-bottom:9px">Enviar RGB Chihiros · 8 s y AUTO</button><div class="btnrow"><button id="chTestStart" class="btn primary">Probar Chihiros (10 s)</button><button id="chTestStop" class="btn">Recuperar AUTO</button></div><p class="muted">Cierra My Chihiros y nRF Connect antes de probar. Se guarda una marca de recuperación AUTO si el ATOM se reinicia durante la prueba.</p></div><button class="btn primary" id="quickSync" style="width:100%;margin:5px 0 12px">Sincronizar hora con este iPhone</button><p class="muted">Modo local prioritario: si reinicias, vuelve a conectar Iwagumi-RGB y sincroniza desde el iPhone. La conexión de casa queda en prueba, sin guardar credenciales.</p><p class="wifi-note" id="wifiMessage">Red local activa</p><div class="peek"><span class="dot ok"></span>El ATOM calcula la rampa sin depender del iPhone. La Chihiros conserva su programación independiente.</div><p class="muted">Bluetooth: si no conecta, cierra DuoCo Strip y nRF Connect; la controladora acepta una conexión a la vez.</p></div></section>
<section id="simulator" class="panel"><div class="card"><div class="section"><h2>Simulador de 24 horas</h2><button class="btn tiny" id="closeSim">Volver a curva</button></div><p class="muted">La reproducción en el iPhone no modifica el acuario. Puedes seleccionar cualquier hora y enviar <strong>solo ese instante</strong> durante 20 segundos; después vuelve automáticamente a AUTO. El color en el móvil es aproximado.</p><p class="sim-small">Esta es la curva completa de 00:00 a 24:00. El tramo negro es cuando el fondo esta apagado. Puedes reproducirla en el móvil o enviarla completa al acuario en 2 minutos.</p><canvas id="sim24Chart" class="sim-graph" aria-label="Curva de brillo y colores de 24 horas" role="img"></canvas><div id="simColorTimeline" class="sim-gradient"><span id="simMarker" class="sim-marker"></span></div><div class="sim-clock-row"><span>00:00</span><span>06:00</span><span>12:00</span><span>18:00</span><span>24:00</span></div><div class="color-preview"><div><div class="color-tile" id="simSwatch"></div><small>Color RGB sin atenuar</small></div><div><div class="color-tile" id="simDim"></div><small>Intensidad aproximada</small></div></div><div class="row" style="margin-top:12px"><strong id="simClock">15:40</strong><span class="muted" id="simInfo">RGB + brillo</span></div><div class="time-entry"><label for="simTimeInput">Hora simulada</label><input id="simTimeInput" type="time" value="15:40"></div><input id="simRange" class="timeline" type="range" min="0" max="1439" value="940"><div class="btnrow"><button class="btn primary" id="simPlay">▶ Reproducir día en 30 s</button><button class="btn" id="simPause">Pausar</button></div><button class="btn" id="simPhysical" style="width:100%;margin-top:12px">Mostrar solo esta hora en el acuario · 20 s</button><div class="sim-live"><strong>Reproducción completa en Pez Verde</strong><p class="sim-small">En 120 segundos recorrerá la noche, amanecer, luz del día, atardecer y luna. La noche se comprime para dedicar más tiempo a las transiciones. No modifica tu curva guardada. Disponible de día o de noche, con reloj sincronizado, Bluetooth y confirmación expresa.</p><div class="sim-actions"><button class="btn primary" id="simRealStart">▶ Reproducir toda la curva · 2 min</button><button class="btn sim-stop" id="simRealStop">■ Detener y volver a Auto</button></div><p id="simRealStatus" class="sim-small">Listo para reproducir cuando Bluetooth esté conectado.</p></div><button class="btn" id="simToAuto" style="width:100%;margin-top:9px">Volver ahora al automático</button><p id="simLiveStatus" class="muted">Vista física voluntaria a cualquier hora: reloj y Bluetooth activos. Limitada a 20 s.</p></div></section>
<div class="notice" id="message" role="status" aria-live="polite"></div><footer class="footer">IWAGUMI CIELO v8.1 EXPERIMENTAL · RGB numerico · pruebas a cualquier hora · ATOMS3 Lite C124<br>Luz lunar propuesta 23:00–00:00 al 1 %; apagado completo de 00:00 a 14:30.</footer></main>
<div class="modal-overlay" id="modal"><div class="modal" role="dialog" aria-modal="true"><div class="row"><h2 id="modalTitle">Opciones</h2><button class="iconbtn" id="modalClose" aria-label="Cerrar">×</button></div><div id="modalBody"></div></div></div>
<script>/* IWAGUMI CIELO v3.1 — GUI original inspirada en controles multicanal de acuarios. Sin dependencias. */
'use strict';
const $=id=>document.getElementById(id);
const DEFAULT=[
[870,255,180,156,0],
[875,255,175,155,2],
[885,255,180,150,4],
[895,255,188,160,7],
[905,255,198,175,10],
[915,250,218,202,14],
[925,246,230,218,18],
[935,240,238,230,20],
[945,240,238,230,20],
[1270,240,238,230,20],
[1290,246,232,214,21],
[1305,252,220,182,23],
[1310,255,209,155,24],
[1320,255,190,115,26],
[1330,255,160,40,30],
[1340,255,160,40,27],
[1350,255,148,38,23],
[1360,255,130,38,17],
[1365,255,115,36,13],
[1370,255,94,36,9],
[1375,255,72,36,5],
[1377,218,112,80,4],
[1379,155,142,160,2],
[1380,130,156,187,1],
[1390,130,156,187,1],
[1430,130,156,187,1],
[1439,130,156,187,1],
[1440,130,156,187,0]];
const MAX_POINTS=40;
const DEMO=['file:','about:'].includes(location.protocol)||location.search.includes('demo');
let points=fromArrays(DEFAULT), selected=7, workingDirty=false, statusData=null, simTimer=null;
let percentMode=true;
const clamp=(v,a,b)=>Math.min(b,Math.max(a,v));
const num=v=>Number(v)||0;
const timeString=m=>`${String(Math.floor(m/60)).padStart(2,'0')}:${String(m%60).padStart(2,'0')}`;
const timeToMinute=s=>{const x=s.split(':').map(Number);return x.length===2&&x[0]>=0&&x[0]<=23&&x[1]>=0&&x[1]<=59?x[0]*60+x[1]:NaN};
const hex2=x=>clamp(Math.round(x),0,255).toString(16).padStart(2,'0');
const rgbHex=(r,g,b)=>`#${hex2(r)}${hex2(g)}${hex2(b)}`;
const hexRGB=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16));
const estimatedHex=(r,g,b,br)=>{const factor=Math.pow(clamp(br,0,100)/100,.6);return rgbHex(r*factor,g*factor,b*factor)};
function fromArrays(a){return a.map(x=>({minute:x[0],r:x[1],g:x[2],b:x[3],brightness:x[4]}));}
function parseCurve(s){return s.split(';').filter(Boolean).map(v=>v.split(',').map(Number)).map(([minute,r,g,b,brightness])=>({minute,r,g,b,brightness}));}
function encodeCurve(){return points.map(p=>[p.minute,p.r,p.g,p.b,p.brightness].join(',')).join(';')}
function validate(ps){if(!Array.isArray(ps)||ps.length<2||ps.length>MAX_POINTS)return 'Entre 2 y 40 puntos.';
 let prev=-1;for(const p of ps){if(!Number.isInteger(p.minute)||p.minute<0||p.minute>1440||p.minute<=prev)return 'Horas repetidas, desordenadas o inválidas.';
 for(const k of ['r','g','b','brightness'])if(!Number.isInteger(p[k])||p[k]<0||p[k]>(k==='brightness'?100:255))return 'Valores de color o brillo incorrectos.';
 prev=p.minute;}if(ps.some((p,i)=>i<ps.length-1&&p.minute===1440))return 'Solo el punto final puede estar a las 24:00.';if(ps[0].brightness!==0||ps.at(-1).brightness!==0||ps.at(-1).minute!==1440)return 'La curva debe comenzar a brillo 0 y acabar a las 24:00 con brillo 0.';return null;}
function mix(a,b,t){return a+(b-a)*t}
function evaluate(minute){if(points.length<2||minute<points[0].minute||minute>=points.at(-1).minute)return {r:0,g:0,b:0,on:false,brightness:0};
 for(let i=0;i<points.length-1;i++){const a=points[i],b=points[i+1];if(minute<=b.minute){if(b.minute===1440&&b.brightness===0)return {r:a.r,g:a.g,b:a.b,on:a.brightness>0,brightness:a.brightness};const t=clamp((minute-a.minute)/(b.minute-a.minute),0,1),br=mix(a.brightness,b.brightness,t)/100;
 const r=Math.round(mix(a.r,b.r,t)),g=Math.round(mix(a.g,b.g,t)),bl=Math.round(mix(a.b,b.b,t));
 return {r,g,b:bl,on:br>0&&(r+g+bl)>0,brightness:br*100};}}return {r:0,g:0,b:0,on:false,brightness:0};}
function showMessage(s){$('message').textContent=s;}
function markChanged(){workingDirty=true;$('saveCurve').textContent='● Guardar cambios en el ATOM';if(document.querySelector('#simulator.active'))requestAnimationFrame(draw24Preview);}
function setClean(){workingDirty=false;$('saveCurve').textContent='Guardar en el ATOM'}
function toastError(e){showMessage('Aviso: '+(e&&e.message||e))}
function fillSliders(){const p=points[selected];$('pointSelect').innerHTML='';points.forEach((v,i)=>{const o=document.createElement('option');o.value=i;o.textContent=timeString(v.minute)+(i===0?' · Inicio':i===points.length-1?' · Fin':'');$('pointSelect').appendChild(o)});$('pointSelect').value=selected;
 $('pointmeta').textContent=`Punto ${selected+1} de ${points.length} · ${timeString(p.minute)} · RGB ${p.r}/${p.g}/${p.b}`;
 const colors=[['r','Rojo','#fa4850'],['g','Verde','#63ce51'],['b','Azul','#4488fa']];$('sliders').innerHTML='';
 for(const [k,label,c] of colors){const row=document.createElement('div');row.className='sliderrow';
 const lbl=document.createElement('span');lbl.className='name';lbl.textContent=label;row.append(lbl);
 const min=button('−','adjust',()=>changeChannel(k,-1));row.append(min);
 const range=document.createElement('input');range.type='range';range.min=0;range.max=percentMode?100:255;range.step=1;range.value=percentMode?Math.round(p[k]*100/255):p[k];range.style.setProperty('--c',c);range.style.accentColor=c;range.setAttribute('aria-label',label);
 range.addEventListener('input',e=>{const v=num(e.target.value);points[selected][k]=percentMode?Math.round(v*255/100):v;number.textContent=e.target.value+(percentMode?'%':'');updateGraphAndMeta();markChanged()});row.append(range);
 row.append(button('+','adjust',()=>changeChannel(k,1)));
 const number=document.createElement('span');number.className='number';number.style.color=c;number.textContent=percentMode?Math.round(p[k]*100/255)+'%':p[k];row.append(number);$('sliders').append(row)}
 $('pointTimeDirect').value=timeString(p.minute);$('pointTimeDirect').disabled=(selected===points.length-1);
 renderMomentChips();
 $('brightness').value=p.brightness;$('brightness').disabled=(selected===0||selected===points.length-1);$('brightnessText').textContent=p.brightness+' %';$('deletePoint').disabled=selected===0||selected===points.length-1;drawChart()}
function updateGraphAndMeta(){$('pointmeta').textContent=`Punto ${selected+1} de ${points.length} · ${timeString(points[selected].minute)} · RGB ${points[selected].r}/${points[selected].g}/${points[selected].b}`;drawChart()}
function button(t,cl,cb){const b=document.createElement('button');b.className=cl;b.textContent=t;b.type='button';b.addEventListener('click',cb);return b}
function changeChannel(k,delta){const current=percentMode?Math.round(points[selected][k]*100/255):points[selected][k];const val=clamp(current+delta,0,percentMode?100:255);points[selected][k]=percentMode?Math.round(val*255/100):val;fillSliders();markChanged()}

function selectedTime(t){
 const p=points[selected];
 if(selected===points.length-1)return showMessage('El final 24:00 no se modifica.');
 const prev=selected?points[selected-1].minute+1:0;
 const next=points[selected+1].minute-1;
 if(!Number.isInteger(t)||t<prev||t>next){
   showMessage('Hora fuera del intervalo permitido: '+timeString(prev)+' — '+timeString(next));
   fillSliders();return false;
 }
 p.minute=t;fillSliders();markChanged();return true;
}
function renderMomentChips(){
 const strip=$('momentChips');if(!strip)return;
 strip.innerHTML='';
 points.forEach((p,i)=>{
   const btn=document.createElement('button');btn.type='button';
   btn.textContent=timeString(p.minute);btn.className=i===selected?'active':'';
   btn.setAttribute('aria-label','Editar momento '+timeString(p.minute));
   btn.onclick=()=>{selected=i;fillSliders()};
   strip.appendChild(btn);
 });
}
function showModal(title,inner,onOpen){
 $('modalTitle').textContent=title;
 $('modalBody').innerHTML=inner;
 $('modal').classList.add('on');
 onOpen?.();
}
function hideModal(){$('modal').classList.remove('on')}
function openTimeModal(){
 if(selected===points.length-1){showMessage('El apagado de 24:00 es fijo.');return;}
 showModal('Cambiar hora del momento',`<div class="stack"><p class="muted">El momento debe quedar entre los anteriores y los siguientes.</p><label>Hora exacta<input id="modalTime" type="time" value="${timeString(points[selected].minute)}"></label><button class="btn primary" id="modalApply">Guardar hora</button></div>`,()=>{
  $('modalApply').onclick=()=>{
    const m=timeToMinute($('modalTime').value);
    if(Number.isNaN(m))return showMessage('Hora inválida');
    if(selectedTime(m))hideModal();
  };
 });
}
function addPoint(){
 if(points.length>=MAX_POINTS)return showMessage('Máximo de 40 momentos.');
 const desired=points[selected].minute<1439 ? Math.min(1439,points[selected].minute+5) : Math.max(points[0].minute+1,1435);
 showModal('Añadir momento a la curva',`<div class="stack"><p class="muted">Elige la hora concreta. Calcularemos el color y brillo intermedios entre los momentos vecinos para que no haya saltos.</p><label>Hora nueva<input id="newTime" type="time" value="${timeString(desired)}"></label><button class="btn primary" id="createMoment">Añadir esta hora</button></div>`,()=>{
  $('createMoment').onclick=()=>{
    const minute=timeToMinute($('newTime').value);
    if(!Number.isInteger(minute)||minute<=points[0].minute||minute>=1440||points.some(p=>p.minute===minute)){
      showMessage('Elige una hora distinta, posterior al inicio y anterior a las 24:00.');return;
    }
    const interpolated=evaluate(minute);
    const prev=points.filter(p=>p.minute<minute).at(-1);
    const p={minute,r:interpolated.r,g:interpolated.g,b:interpolated.b,brightness:Math.max(1,Math.round(interpolated.brightness))};
    points.push(p);points.sort((a,b)=>a.minute-b.minute);
    selected=points.indexOf(p);fillSliders();markChanged();hideModal();
    showMessage('Momento añadido a las '+timeString(minute)+'. Ajusta sus valores y pulsa Guardar en ATOM.');
  };
 });
}
function deletePoint(){
 if(selected===0||selected===points.length-1)return;
 if(!confirm('¿Eliminar el momento '+timeString(points[selected].minute)+'?'))return;
 points.splice(selected,1);selected=Math.min(selected,points.length-2);fillSliders();markChanged();
}
function tab(id){document.querySelectorAll('.tab').forEach(x=>x.classList.toggle('active',x.dataset.tab===id));document.querySelectorAll('.panel').forEach(x=>x.classList.toggle('active',x.id===id));if(id==='custom')requestAnimationFrame(drawChart);if(id==='simulator')requestAnimationFrame(draw24Preview);if(id==='auto')pollStatus();}

function drawChart(){
 const can=$('graph');if(!can)return;
 const rect=can.getBoundingClientRect();if(rect.width<20)return;
 const dpr=Math.min(window.devicePixelRatio||1,2);can.width=Math.round(rect.width*dpr);can.height=Math.round(rect.height*dpr);
 const ctx=can.getContext('2d');ctx.scale(dpr,dpr);
 const w=rect.width,h=rect.height,ml=36,mr=10,mt=9,mb=20,W=w-ml-mr,H=h-mt-mb;
 const t0=Math.floor(Math.min(840,points[0].minute)/60)*60,T=1440-t0;
 const hourLabels=[];for(let minute=t0;minute<=1440;minute+=120)hourLabels.push(timeString(minute));
 if(hourLabels.at(-1)!=='24:00')hourLabels.push('24:00');
 $('graph').parentElement.parentElement.querySelector('.graphcaption').innerHTML=hourLabels.map(x=>'<span>'+x+'</span>').join('');
 ctx.lineWidth=1;ctx.font='10px -apple-system,Arial';ctx.textBaseline='middle';
 for(let value=0;value<=100;value+=20){
  const y=mt+H*(1-value/100);ctx.strokeStyle='#3e4046';ctx.beginPath();ctx.moveTo(ml,y);ctx.lineTo(w-mr,y);ctx.stroke();
  ctx.fillStyle='#989aa3';ctx.textAlign='right';ctx.fillText(value,ml-7,y);
 }
 for(let hour=Math.ceil(t0/60);hour<=24;hour++){
   const x=ml+W*((hour*60-t0)/T);ctx.strokeStyle=hour%2===0?'#4b4c52':'#34363a';ctx.beginPath();ctx.moveTo(x,mt);ctx.lineTo(x,mt+H);ctx.stroke();
 }
 const channels=[['r','#ff474e'],['g','#63ce51'],['b','#4289ff']];
 for(const [key,col] of channels){
  ctx.strokeStyle=col;ctx.lineWidth=2.35;ctx.beginPath();
  for(let i=0;i<=300;i++){
   const minute=t0+T*i/300,state=evaluate(minute),value=(state.on?state[key]:0)/255*100;
   const x=ml+W*i/300,y=mt+H*(1-value/100);
   if(i===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);
  }
  ctx.stroke();
 }
 ctx.save();ctx.strokeStyle='#f4e5be';ctx.lineWidth=2.7;ctx.setLineDash([5,4]);ctx.beginPath();
 for(let i=0;i<=300;i++){
  const minute=t0+T*i/300,val=evaluate(minute).brightness;
  const x=ml+W*i/300,y=mt+H*(1-val/100);
  if(i===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);
 }
 ctx.stroke();ctx.restore();
 const p=points[selected];
 if(p){
  const x=ml+W*(p.minute-t0)/T;
  ctx.strokeStyle='#b9dfd2';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(x,mt);ctx.lineTo(x,mt+H);ctx.stroke();
  for(const [key,col] of channels){
   const value=(p.brightness>0?p[key]:0)/255*100;
   ctx.beginPath();ctx.arc(x,mt+H*(1-value/100),4.5,0,Math.PI*2);
   ctx.fillStyle=col;ctx.fill();ctx.strokeStyle='#fff';ctx.lineWidth=1;ctx.stroke();
  }
  ctx.beginPath();ctx.arc(x,mt+H*(1-p.brightness/100),4.5,0,Math.PI*2);ctx.fillStyle='#f4e5be';ctx.fill();ctx.strokeStyle='#fff';ctx.stroke();
  const chip=$('timeChip');chip.textContent=timeString(p.minute);chip.style.left=clamp(x/w*100,15,85)+'%';
 }
 can.dataset.layout=JSON.stringify({ml,W,t0,T});
}
function graphClick(e){
 const cvs=$('graph'),lay=JSON.parse(cvs.dataset.layout||'{}');if(!lay.W)return;
 const x=e.clientX-cvs.getBoundingClientRect().left;
 const minute=clamp(Math.round(lay.t0+(x-lay.ml)/lay.W*lay.T),0,1440);
 let i=0,dist=1e9;points.forEach((p,j)=>{const d=Math.abs(p.minute-minute);if(d<dist){dist=d;i=j}});
 selected=i;fillSliders();
}
async function post(path,obj){if(DEMO)return 'Vista de demostración: los cambios solo afectan a esta vista.';const res=await fetch(path,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(obj)});const s=await res.text();if(!res.ok)throw Error(s);return s}
async function saveCurve(){const err=validate(points);if(err)return showMessage(err);try{showMessage(await post('/api/save',{points:encodeCurve()}));setClean();}catch(e){toastError(e)}}
async function resetCurve(){showModal('Restaurar propuesta','<p class="muted">Se recupera la curva inicial del fondo (no modifica la Chihiros). Para aplicarla al ATOM tendrás que pulsar Guardar.</p><div class="btnrow"><button id="cancelR" class="btn">Cancelar</button><button id="acceptR" class="btn primary">Restaurar</button></div>',()=>{$('cancelR').onclick=hideModal;$('acceptR').onclick=()=>{points=fromArrays(DEFAULT);selected=7;fillSliders();markChanged();hideModal()}})}
function localPresets(){try{return JSON.parse(localStorage.getItem('iwagumi-presets-v31')||'{}')}catch{return {}}}
function saveAs(){showModal('Guardar como…','<div class="stack"><label>Nombre del perfil<input id="profileName" value="Mi atardecer" maxlength="35"></label><button class="btn primary" id="saveProfile">Guardar en este navegador</button><button class="btn" id="exportProfile">Exportar archivo JSON</button><p class="muted">Los perfiles de navegador son locales a este dispositivo. La curva activa solo queda guardada en ATOM al pulsar «Guardar en el ATOM».</p></div>',()=>{
 $('saveProfile').onclick=()=>{const n=$('profileName').value.trim();if(!n)return showMessage('Escribe un nombre.');const ps=localPresets();ps[n]=points;localStorage.setItem('iwagumi-presets-v31',JSON.stringify(ps));hideModal();showMessage(`Perfil «${n}» guardado en Safari.`)};
 $('exportProfile').onclick=()=>{const blob=new Blob([JSON.stringify({name:$('profileName').value,version:3.1,points},null,2)],{type:'application/json'});const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='iwagumi-perfil.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);hideModal();showMessage('Perfil exportado.')};});}
function loadProfile(){const all=localPresets();showModal('Cargar perfil',`<div class="stack"><label>Perfiles guardados<select id="savedProfiles"></select></label><button class="btn primary" id="loadStored">Cargar perfil del navegador</button><label>O importa un archivo .json<input type="file" id="importFile" accept=".json,application/json"></label><p class="muted">Se carga para editar; no se envía al ATOM hasta guardar.</p></div>`,()=>{const sel=$('savedProfiles');Object.keys(all).forEach(n=>{let o=document.createElement('option');o.textContent=n;o.value=n;sel.append(o)});$('loadStored').disabled=!Object.keys(all).length;$('loadStored').onclick=()=>{const p=structuredClone(all[sel.value]);const err=validate(p);if(err)return showMessage(err);points=p;selected=clamp(selected,0,points.length-1);fillSliders();markChanged();hideModal()};$('importFile').onchange=async e=>{try{const f=e.target.files[0];if(!f)return;const val=JSON.parse(await f.text());const p=val.points;const err=validate(p);if(err)throw Error(err);points=p;selected=0;fillSliders();markChanged();hideModal();showMessage('Perfil importado, pendiente de guardar en ATOM.')}catch(e){toastError(e)}}})}

function simView(minute){
 const t=clamp(Math.round(minute),0,1439),v=evaluate(t);
 $('simSwatch').style.background=rgbHex(v.r,v.g,v.b);
 $('simDim').style.background=estimatedHex(v.r,v.g,v.b,v.brightness);
 $('simClock').textContent=timeString(t);
 $('simMarker').style.left=(100*t/1440)+'%';
 $('simTimeInput').value=timeString(t);
 $('simInfo').textContent=v.on
  ? 'RGB '+v.r+' / '+v.g+' / '+v.b+' · Brillo real '+Math.round(v.brightness)+' %'
  : 'Luz apagada según la curva';
}

function draw24Preview(){
 const strip=$('simColorTimeline');
 if(!strip)return;
 const stops=[];
 for(let minute=0;minute<=1440;minute+=10){
   const state=evaluate(Math.min(1439,minute));
   const color=state.on?estimatedHex(state.r,state.g,state.b,Math.max(1,state.brightness)):'#101114';
   stops.push(color+' '+(minute/1440*100).toFixed(2)+'%');
 }
 strip.style.background='linear-gradient(to right,'+stops.join(',')+')';
 const canvas=$('sim24Chart'),rect=canvas.getBoundingClientRect();if(rect.width<15)return;
 const scale=Math.min(window.devicePixelRatio||1,2);
 canvas.width=Math.round(rect.width*scale);canvas.height=Math.round(rect.height*scale);
 const ctx=canvas.getContext('2d');ctx.scale(scale,scale);
 const w=rect.width,h=rect.height,left=30,right=10,top=9,bottom=22,W=w-left-right,H=h-top-bottom;
 ctx.clearRect(0,0,w,h);
 for(let hour=0;hour<=24;hour+=3){
   const x=left+W*hour/24;ctx.beginPath();ctx.moveTo(x,top);ctx.lineTo(x,top+H);ctx.strokeStyle='#343943';ctx.lineWidth=1;ctx.stroke();
   ctx.font='10px -apple-system,Arial';ctx.fillStyle='#a9adb9';ctx.textAlign='center';ctx.fillText(hour+'h',x,h-7);
 }
 for(let v=0;v<=100;v+=25){
   const y=top+H*(1-v/100);ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(w-right,y);ctx.strokeStyle='#363a42';ctx.stroke();
   ctx.fillStyle='#aaaeb9';ctx.textAlign='right';ctx.fillText(v,left-5,y+3);
 }
 const channels=[['r','#fb5863'],['g','#7dd682'],['b','#679eff']];
 for(const [key,color] of channels){
   ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=1.7;
   for(let minute=0;minute<=1440;minute+=5){
     const state=evaluate(Math.min(1439,minute));
     const v=state.on?state[key]/255*100:0;
     const x=left+W*minute/1440,y=top+H*(1-v/100);
     if(minute===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);
   }
   ctx.stroke();
 }
 ctx.strokeStyle='#f4dbb6';ctx.lineWidth=2;ctx.setLineDash([4,3]);ctx.beginPath();
 for(let minute=0;minute<=1440;minute+=5){
   const v=evaluate(Math.min(1439,minute)).brightness;
   const x=left+W*minute/1440,y=top+H*(1-v/100);
   if(minute===0)ctx.moveTo(x,y);else ctx.lineTo(x,y);
 }
 ctx.stroke();ctx.setLineDash([]);
}

function pauseSim(){if(simTimer)clearInterval(simTimer);simTimer=null;}
function openSim(){
 tab('simulator');
 const initial=Math.max(points[0].minute+10,900);
 $('simRange').value=Math.min(initial,1439);
 simView(Number($('simRange').value));
}
function playSim(){
 pauseSim();const start=Date.now();
 simTimer=setInterval(()=>{
  const elapsed=(Date.now()-start)/30000;
  if(elapsed>=1){pauseSim();return;}
  const t=Math.min(1439,Math.floor(elapsed*1440));
  $('simRange').value=t;simView(t);
 },100);
}
function manualUpdate(){
 const [r,g,b]=hexRGB($('manualColor').value),bright=num($('manualBright').value);
 $('manualRGB').textContent=r+' / '+g+' / '+b;
 $('manualBrightText').textContent=bright+' %';
 $('manualR').value=r;$('manualG').value=g;$('manualB').value=b;$('manualBrightNumber').value=bright;
 $('manualSwatch').style.background=rgbHex(r,g,b);
 $('manualDim').style.background=estimatedHex(r,g,b,bright);
}
function manualNumbersChanged(){
 const rgb=['manualR','manualG','manualB'].map(id=>{const v=Number($(id).value);return Number.isFinite(v)?Math.round(clamp(v,0,255)):0});
 $('manualColor').value=rgbHex(...rgb);
 const v=Number($('manualBrightNumber').value);
 $('manualBright').value=Number.isFinite(v)?Math.round(clamp(v,0,100)):0;
 manualUpdate();
}
async function physicalPreview(){
 if(!confirm('Pez Verde mostrará este color durante 30 segundos y volverá a AUTO. Puede alterar el descanso de los peces si es de noche. ¿Enviar?'))return;
 try{
  const [r,g,b]=hexRGB($('manualColor').value);
  showMessage(await post('/api/manual',{r,g,b,bright:$('manualBright').value,confirm:'daytime'}));
 }catch(e){toastError(e);}
}
async function sendSimulatorToAquarium(){
 pauseSim();
 const t=Number($('simRange').value),v=evaluate(t);
 if(!v.on || !v.brightness)return showMessage('En esta hora la luz esta apagada. Elige una hora con iluminación.');
 if(DEMO)return showMessage('Sin ATOMS3 conectado: vista de demostracion.');
 if(!statusData?.clockValid || !statusData?.ble)
   return showMessage('Para la vista fisica necesitas la hora sincronizada y Bluetooth OK.');
 if(!confirm('¿Mostrar las '+timeString(t)+' en Pez Verde durante 20 segundos? Regresará a AUTO. Si es de noche puede interrumpir el descanso de los peces.'))return;
 try{
  const answer=await post('/api/manual',{r:v.r,g:v.g,b:v.b,bright:Math.round(v.brightness),confirm:'daytime',source:'sim'});
  $('simLiveStatus').textContent=answer;
  showMessage(answer);
 }catch(e){toastError(e)}
}

async function playWholeCurveOnAquarium(){
 pauseSim();
 if(DEMO)return showMessage('La demostracion del navegador no controla los LED.');
 if(!statusData?.clockValid||!statusData?.ble){
   showMessage('Sin hora sincronizada o sin Bluetooth. Comprueba la pestaña AUTO.');
   return;
 }
 if(!confirm('Pez Verde recorrerá 24 horas de luz en 2 minutos reales, también si es de noche. Esto puede perturbar el descanso de los peces. Se apagará o volverá a AUTO al terminar. ¿Empezar?'))return;
 try{
   const response=await post('/api/demo/start',{points:encodeCurve(),confirm:'anyhour'});
   $('simRealStatus').textContent=response;
   showMessage(response);
   await pollStatus();
 }catch(e){toastError(e)}
}
async function stopWholeCurveOnAquarium(){
 if(DEMO)return showMessage('No hay una pantalla fisica conectada.');
 try{
   pauseSim();
   const answer=await post('/api/demo/stop',{});
   $('simRealStatus').textContent=answer;
   showMessage(answer);
   await pollStatus();
 }catch(e){toastError(e)}
}

async function backAuto(){try{showMessage(await post('/api/manual',{mode:'auto'}));await pollStatus()}catch(e){toastError(e)}}
async function quickSync(){
 try{
   const result=await post('/api/clock',{epoch:Math.floor(Date.now()/1000)});
   showMessage(result+' Hora de Madrid lista; se aplicara la curva automaticamente.');
   await pollStatus();
 }catch(e){toastError(e)}
}

function wifiModal(){
 showModal('Wi-Fi de casa (opcional)',`<div class="stack">
  <p class="wifi-note">Modo local recomendado: Iwagumi-RGB funciona sin router. Por los problemas que hemos observado, la conexión a casa queda EN PRUEBAS y nunca se guardará ni reintentará automáticamente al encender. Si falla, intentará recuperar Iwagumi-RGB.</p>
  <p class="muted">El ATOMS3 solo utiliza 2,4 GHz. Un mismo nombre para 2,4 y 5 GHz puede funcionar; comprueba la contraseña exacta y que haya una red 2,4 GHz compatible.</p>
  <label>Nombre (SSID) del router<input id="ssid" autocomplete="off" placeholder="Red de casa, 2,4 GHz"></label>
  <label>Contraseña del router<input id="password" type="password" autocomplete="new-password" placeholder="8 a 63 caracteres"></label>
  <button id="sendWifi" class="btn primary">Probar conexión al router (experimental)</button>
  <button id="forgetWifi" class="btn warning">Olvidar red de casa y usar solo Iwagumi-RGB</button>
  <button id="syncTime" class="btn">Sincronizar hora con iPhone</button>
  <p class="muted">Al cambiar de canal, el iPhone puede desconectarse momentáneamente del ATOM. No se pierde la curva. Si falla la conexión, regresa a Ajustes → Wi-Fi y elige Iwagumi-RGB.</p>
 </div>`,()=>{
  $('sendWifi').onclick=async()=>{
   const ssid=$('ssid').value.trim(),password=$('password').value;
   if(!ssid||password.length<8||password.length>63){showMessage('Comprueba el nombre de red y la contraseña (8-63 caracteres).');return;}
   if(!confirm('Esta conexión experimental puede desconectar temporalmente el iPhone. La contraseña NO se guardará y tras un reinicio volverá el modo local. ¿Continuar?'))return;
   try{showMessage(await post('/api/wifi',{ssid,password}));hideModal();}catch(e){toastError(e)}
  };
  $('forgetWifi').onclick=async()=>{
   if(!confirm('¿Borrar solo los datos del router? Mantendremos la curva y la hora actual.'))return;
   try{showMessage(await post('/api/wifi/forget',{}));hideModal();}catch(e){toastError(e)}
  };
  $('syncTime').onclick=async()=>{
   try{showMessage(await post('/api/clock',{epoch:Math.floor(Date.now()/1000)}));hideModal();}catch(e){toastError(e)}
  };
 });
}
function demoData(){const d=new Date();return {ble:false,wifi:false,clockValid:true,clock:d.toLocaleString('es-ES'),ip:'Demo sin hardware',manual:false,rgb:[0,0,0],brightness:0,points:encodeCurve()}}
async function pollStatus(){try{let d=DEMO?demoData():await(await fetch('/api/status',{cache:'no-store'})).json();statusData=d;const clock=d.clock||'Sin hora';$('blePill').innerHTML=`<span class="dot ${d.ble?'ok':''}"></span>${d.ble?'Bluetooth OK':'Bluetooth pendiente'}`;
 $('clockSmall').textContent=clock;const timePart=clock.match(/(\d\d:\d\d:\d\d)/);$('liveClock').textContent=timePart?timePart[1]:'--:--:--';$('bleStat').textContent=d.ble?'Conectado':'Desconectado';$('ntpStat').textContent=d.clockValid?'Correcto':'Sin hora';$('wifiStat').textContent=d.wifiConnecting?'Conectando':d.wifi?'Router OK':'Local';$('wifiMessage').textContent=d.wifiStatus||'Red Iwagumi-RGB disponible';$('modeBadge').textContent=d.fullDemo?'CURVA 24H':d.manual?'VISTA FISICA / MANUAL':'AUTO';$('chTestStatus').textContent=d.chStatus||'Sin ensayos Chihiros';$('chTestStats').textContent='Tramas: '+(d.chFrames||0)+' · fallos: '+(d.chFailures||0);$('chTestStart').disabled=!!d.chActive;$('txInfo').textContent='Lotes: '+(d.txBatches??0)+' · tramas: '+(d.txFrames??0)+' · ultimo hace '+(d.txAge??0)+' s · fallos: '+(d.bleFailures??0);$('txNote').textContent=d.txStatus||'Aun no se ha intentado transmitir';
 if(d.fullDemo){
   const progress=Number(d.fullDemoMinute||0);
   $('simRealStatus').textContent='Reproduciendo: '+timeString(progress)+' · quedan '+d.fullDemoSeconds+' segundos. Si quieres, pulsa Detener.';
   if(document.querySelector('#simulator.active')){$('simRange').value=Math.min(progress,1439);simView(Math.min(progress,1439));}
 }else if(d.fullDemoMessage){
   $('simRealStatus').textContent=d.fullDemoMessage==='Preparado'?'Listo para reproducir con Bluetooth OK.':d.fullDemoMessage;
 }$('simLiveStatus').textContent=d.manual?'Vista fisica activa; vuelta a AUTO en '+(d.previewSeconds||'?')+' segundos.':'Vista fisica voluntaria: solo durante la luz diurna (14:30-23:00).';$('currentRGB').textContent=d.rgb.join(' / ')+' · Brillo '+(d.brightness??'?')+' %';$('previewdot').style.background=rgbHex(...d.rgb.map(x=>Math.round(x*(d.brightness||0)/100)));$('ipLabel').textContent='Dirección: '+d.ip;
 }catch(e){$('blePill').innerHTML='<span class="dot"></span>Sin conexión';$('clockSmall').textContent='ATOM desconectado';}}
async function init(){document.querySelectorAll('.tab').forEach(e=>e.addEventListener('click',()=>tab(e.dataset.tab)));
 $('pointSelect').onchange=e=>{selected=Number(e.target.value);fillSliders()};$('pointTimeDirect').onchange=e=>{const minute=timeToMinute(e.target.value);if(!Number.isNaN(minute))selectedTime(minute);else fillSliders()};$('brightness').oninput=e=>{points[selected].brightness=num(e.target.value);$('brightnessText').textContent=e.target.value+' %';updateGraphAndMeta();markChanged()};
 $('percentMode').onchange=e=>{percentMode=e.target.checked;fillSliders()};$('graph').addEventListener('click',graphClick);$('graph').addEventListener('keydown',e=>{if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();selected=clamp(selected+(e.key==='ArrowRight'?1:-1),0,points.length-1);fillSliders()}});
 $('editTime').onclick=openTimeModal;$('addPoint').onclick=addPoint;$('deletePoint').onclick=deletePoint;$('saveCurve').onclick=saveCurve;$('resetBtn').onclick=resetCurve;$('saveAs').onclick=saveAs;$('loadPreset').onclick=loadProfile;$('previewBtn').onclick=openSim;
 $('modalClose').onclick=hideModal;$('modal').onclick=e=>{if(e.target===$('modal'))hideModal()};
 $('helpBtn').onclick=()=>showModal('Cómo funciona','<p class="muted">La gráfica muestra 3 curvas RGB y una curva de brillo hardware (crema discontinua). Selecciona una hora en la barra horizontal o escribe directamente su hora; «Añadir hora» permite indicar cuándo quieres introducir un nuevo punto sin romper la progresión. Los comandos BLE envían color y brillo por separado.</p><p class="muted">La luna esta programada de 23:00 a 00:00 al 1 % (puede variar la percepcion real), luego se apaga. La curva trasera es independiente de tu Chihiros. El ATOM reabre Bluetooth al enviar cada lote de color y brillo, como el programa manual que funciono. El contador Tx refleja tramas escritas, no confirmadas por la pantalla. Previsualizar solo simula la luz en el teléfono.</p><p class="warningtext">Sin hora valida el ATOM no altera la pantalla. La Wi-Fi domestica es opcional y puede olvidarse sin perder la curva.</p>');
 $('chTestStart').onclick=async()=>{if(!confirm('PRUEBA EXPERIMENTAL: Chihiros mostrará rojo tenue del 1 al 4% unos 10 s, incluso de noche, y tratará de volver a AUTO. Puede molestar a los peces. Cierra My Chihiros y nRF Connect. ¿Empezar?'))return;try{showMessage(await post('/api/chihiros/start',{confirm:'anyhour'}));await pollStatus()}catch(e){toastError(e)}};
 $('chTestStop').onclick=async()=>{try{showMessage(await post('/api/chihiros/stop',{}));await pollStatus()}catch(e){toastError(e)}};
 for(const id of ['manualR','manualG','manualB','manualBrightNumber'])$(id).onchange=manualNumbersChanged;
 $('chTestManual').onclick=async()=>{
  const fields=['chManualR','chManualG','chManualB'];
  const values=fields.map(id=>Number($(id).value));
  if(values.some(v=>!Number.isInteger(v)||v<0||v>100))return showMessage('Chihiros: introduce enteros entre 0 y 100.');
  if(!confirm('Enviar RGB '+values.join('/')+' a Chihiros durante 8 segundos a cualquier hora, luego recuperar AUTO. La luz nocturna puede molestar a los peces. ¿Enviar?'))return;
  try{
   const response=await post('/api/chihiros/manual',{r:values[0],g:values[1],b:values[2],confirm:'anyhour'});
   showMessage(response);await pollStatus();
  }catch(e){toastError(e)}
 };
 $('quickSync').onclick=quickSync;$('reapplyBtn').onclick=async()=>{try{showMessage(await post('/api/reapply',{}));await pollStatus()}catch(e){toastError(e)}};$('manualColor').oninput=manualUpdate;$('manualBright').oninput=manualUpdate;$('manualApply').onclick=physicalPreview;$('manualStop').onclick=backAuto;$('goAuto').onclick=backAuto;$('wifiBtn').onclick=wifiModal;
 $('simRange').oninput=e=>{pauseSim();simView(num(e.target.value))};$('simRealStart').onclick=playWholeCurveOnAquarium;$('simRealStop').onclick=stopWholeCurveOnAquarium;$('simTimeInput').onchange=e=>{const t=timeToMinute(e.target.value);if(!Number.isInteger(t)){simView(Number($('simRange').value));return;}pauseSim();$('simRange').value=t;simView(t)};$('simPhysical').onclick=sendSimulatorToAquarium;$('simToAuto').onclick=backAuto;$('simPlay').onclick=playSim;$('simPause').onclick=pauseSim;$('closeSim').onclick=()=>{pauseSim();tab('custom')};
 window.addEventListener('resize',()=>{drawChart();if(document.querySelector('#simulator.active'))draw24Preview()});
 if(!DEMO){try{const response=await fetch('/api/status',{cache:'no-store'});if(!response.ok)throw Error('Sin acceso');const d=await response.json();const arr=parseCurve(d.points);if(!validate(arr))points=arr;else showMessage('Curva inválida recibida; se muestra la propuesta por defecto.')}catch(e){showMessage('No se detecta un ATOM: vista de demostración; los botones no controlarán el acuario.')}}else showMessage('Demostración de interfaz: sin conexión a la pantalla RGB.');
 selected=clamp(selected,0,points.length-1);fillSliders();manualUpdate();pollStatus();setInterval(pollStatus,1500)}
init();
</script></body></html>)IWAGUMI_UI";
