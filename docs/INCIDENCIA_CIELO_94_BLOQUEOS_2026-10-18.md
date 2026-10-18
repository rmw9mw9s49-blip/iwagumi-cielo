# Incidencia técnica — 18/10/2026, CIELO 9.4.0

**Estado:** fallo real observado; causa raíz todavía no confirmada. **Prioridad:** alta antes de cualquier OTA nueva o sesión nocturna automatizada.

## Observación física del usuario

Durante el atardecer, ATOMS3 Lite quedó aparentemente bloqueado en dos ocasiones. El panel Safari de CIELO en `192.168.0.25` **también dejó de responder**. El usuario desconectó y volvió a conectar la alimentación del ATOM para recuperarlo. Ha conservado el archivo `CIELO_94_servicio 4.log` (aportado a ChatGPT; no se copia aquí).

## Cronología de los dos episodios finales

| Último registro válido | Primer registro tras reinicio | Ventana sin actividad registrada |
|---|---|---|
| 21:42:51 | 21:57:53 | 15 min 02 s, incluye tiempo desconectado |
| 22:46:54 | 22:53:00 | 6 min 06 s, incluye tiempo desconectado |

En ambos episodios el reinicio posterior indica `causa reset=1` (`ESP_RST_POWERON`), compatible con reinicio tras cortar alimentación: **no representa el origen del bloqueo anterior**.

Hay otros eventos de reinicio a 21:09 y 21:13 relacionados temporalmente con ajustes de programación/OTA. No confundirlos con los dos episodios de congelación finales.

## Registros comprobados

- Antes de los bloqueos `fallos_pv=0`, `fallos_ch=0`, `wifi_drops=0`, `wifi=1` en las últimas muestras completadas.
- Memoria mínima antes del segundo fallo `min_heap=120468` bytes; no se observa agotamiento evidente, sin medir fragmentación o largest free block.
- `max_gap_ch_ms` acumulado de 67.788 y 62.112 **NO es latencia de escritura BLE**: `chEveningTick` calcula este valor como distancia entre INICIOS de envíos efectivos. Con evaluación cada 2 s, cuantización RGB en enteros y heartbeat, envíos espaciados ~60s pueden ser normales.
- `restauracion=1` durante curva Chihiros significa `chRestorePending=true`, bandera de recuperación pendiente que se conserva durante control manual por CIELO para poder volver a AUTO tras un reinicio; **no significa que AUTO se esté transmitiendo repetidamente o que esté fallando**.
- Tras reiniciar por última vez, el informe de las 23:01:34 señala Chihiros en `AUTO enviado por BLE`, `AUTO pendiente=0` y `BLE Chihiros activo=0`.
- El servicio registra muestras solo si `loop()` progresa, de modo que un fallo dentro de una llamada síncrona no puede incrementar el contador de errores ni guardar la última etapa.

## Revisión de código 9.4.0

- `loop()` atiende primero `web.handleClient()`, luego `srvTick()`, después `chihirosTick(now)` y finalmente `applyState(...)` para Pez Verde. Si una operación BLE síncrona no vuelve, el servidor HTTP y los diagnósticos del mismo bucle se paralizan simultáneamente.
- `chConnect()` puede hacer `chClient->connect(...)` y `scanner->start(4,false)` bloqueantes; `chFrame` ejecuta `chTx->writeValue(...,true)` (con respuesta) sin instrumentar etapa/tiempo real, y suma `chWriteFrames++` tras retornar.
- `connectBackground()` para ELK-BLEDOB también hace `client->connect`, `scanner->start(4,false)`, y `applyState` escribe por GATT y desconecta. No hay un watchdog del progreso general del `loop()` específico para estas operaciones.
- No hay pruebas suficientes para adjudicar el fallo solo a Chihiros, a Pez Verde, al BLE compartido, a LittleFS o al servidor. Interacción/concurrencia BLE sospechosa **no demostrada**.

## Acción inmediata recomendada

**No instalar versiones 9.4.1 ni 9.4.2 existentes**, porque no corrigen específicamente el bloqueo de la 9.4.0. Para dar estabilidad al acuario, dejar Chihiros en AUTO de My Chihiros y evitar activar «CIELO esta noche» hasta resolver el problema. Pez Verde puede mantenerse en AUTO, bajo observación, dado que también usa operaciones BLE.

## Requisitos de la siguiente versión

1. Instrumentar fases PREVIA/POSTERIOR a cada operación de conexión, escaneo, GATT y disco; guardar en RTC/NVS sólo hitos significativos, evitando desgaste flash.
2. Registrar latencia real por operación, no confundir con intervalo entre cambios de nivel entero; incluir `largest_free_block`, memoria y uptime exactos.
3. Watchdog seguro de tarea principal, con registro de última fase persistente y recuperación AUTO prioritaria para Chihiros después de reiniciar.
4. Evitar bloqueos del servidor por BLE: explorar ejecución dedicada/cola para BLE, con cancelación o mecanismos timeout seguros.
5. Prueba gradual y aislada de Pez Verde AUTO sola y Chihiros AUTO en My Chihiros, luego ensayo controlado de coexistencia BLE antes de habilitar controles continuos.
6. Incorporar correcciones antes de avanzar con actualización un-toque HTTPS en producción; conservar un firmware estable de recuperación.

**Nota:** ninguna línea del registro demuestra por sí sola una causa raíz concreta. 

## Confirmación visual adicional del usuario

El usuario confirmó que durante los dos episodios **las DOS luminarias quedaron fijas en su último color, al mismo tiempo que Safari dejó de responder**. Tras desconectar y volver a conectar el ATOM, ambas recuperaron el funcionamiento. Esto refuerza la hipótesis de que el control común dejó de ejecutar o emitir actualizaciones. No identifica aún la operación bloqueante ni distingue de forma concluyente entre un deadlock BLE, otro bloqueo síncrono, problemas de scheduler o un fallo más general. La solución debe permitir diagnosticar la última etapa completada y minimizar la dependencia del servidor HTTP respecto al ciclo BLE.

## Acceso por AP Iwagumi-RGB durante el congelamiento

El usuario intentó acceder también por la red Wi-Fi propia **Iwagumi-RGB** al panel HTML interno, sin éxito mientras ambas luces y la interfaz de la red doméstica estaban congeladas. Esto refuerza un problema del dispositivo/servidor común y reduce la probabilidad de que fuera un fallo exclusivo del router doméstico. **Pendiente de aclarar:** si el teléfono consiguió asociarse a la SSID Iwagumi-RGB y solo falló la carga en `http://192.168.4.1`, o si ni siquiera pudo conectarse a la SSID. La distinción cambia el diagnóstico (bucle HTTP bloqueado frente a subsistema Wi-Fi no operativo). 

## Aclaración confirmada sobre el AP

**Confirmado por el usuario:** durante el congelamiento, el iPhone **sí logró asociarse a la red Wi-Fi Iwagumi-RGB**, pero **no cargaba la interfaz HTML interna** de CIELO. Por lo tanto, la red AP seguía permitiendo asociación mientras el servidor web compartido no procesaba solicitudes. Es una evidencia fuerte de bloqueo/atasco del bucle principal o de su servidor HTTP, coherente con que las dos luces no recibían cambios, pero no prueba por sí sola que BLE sea la causa raíz ni que toda la pila Wi-Fi operara normalmente. Se descarta la hipótesis de imposibilidad de asociación a la SSID.
