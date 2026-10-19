# Auditoría técnica previa — IWAGUMI CIELO 9.5.2

Fecha: 19/10/2026. Objetivo: revisión de las 08:30 (Europe/Madrid), preparación de una versión mejorada que pueda instalarse desde CIELO mediante OTA, **sin instalar ni publicar firmware sin pruebas y confirmación**.

## Observaciones confirmadas

- Equipo real: M5Stack ATOMS3 Lite C124, ESP32-S3, 8 MB. Firmware instalado y confirmado por usuario: 9.5.2.
- CIELO contacta por HTTPS al Worker `iwagumi-cielo-relay.m2ymhgyw2y.workers.dev/ingest`.
- Log de Cloudflare evidenció `POST /ingest`, `Content-Type: application/json`, 16.651 bytes, cabeceras `X-Cielo-Timestamp` y `X-Cielo-Signature`; el primer Worker devolvía 401 por esperar una contraseña en vez de verificar HMAC. El Worker corregido respondió y escribió un informe JSON en GitHub.
- **Informe realmente leído desde GitHub**: `diagnosticos/cielo/ultimo.json`, recepción `2026-10-19T01:22:57.605Z`, generado `19/10/2026 03:22:54`. Confirmada conectividad integral, aunque la interfaz CIELO informa **«Respuesta inesperada del relay»**: upload exitoso no implica reconocimiento del ACK por el firmware.
- Informe: uptime 6052 s; watchdog activo; motivo reinicio 3 (no interpretarlo sin mapa ESP-IDF), `heap_free=127588`, `heap_minimum=7716`, `largest_heap_block=86004`; `max_operation_ms=4843`, 0 operaciones marcadas lentas; filesystem OK y 0 errores.
- Wi-Fi doméstico conectado, `wifi_disconnects=0`, RSSI -54 dBm; AP propio activo.
- Pez Verde programa: `tx_frames=25`, `errors=0`. NO equivale a confirmar físicamente cada trama.
- Chihiros: `ble_active=false`, `tx_frames=0`, estado «Prueba Chihiros aun no iniciada». No afirmar estabilidad BLE Chihiros no probada.
- Registro de `NUBE_ERROR Relay HTTPS (401)` a las 03:12 pertenece a sincronización **anterior** al primer informe almacenado correctamente.
- Manifiesto público `iwagumi-cielo-updates-` anuncia aún 9.5.1. **No sustituir firmware 9.5.2 por 9.5.1**.

## Bloqueos y acciones de ingeniería

1. **Obtener fuente exacta 9.5.2 o una fuente reproducible que incorpore todas las mejoras 9.3–9.5.2**. El repositorio privado, en `main`, solo expone fuentes `firmware_v92/main.cpp` como rama versionada más reciente visible, además de `src/main.cpp`; no hay ruta `firmware_v95`. No fabricar actualización basada en la antigua 9.2.
2. **Contrato de respuesta relay**: inspeccionar condición exacta del firmware `HTTPClient` al evaluar JSON de `POST /ingest`. Worker actual retorna HTTP 200, cuerpo con `ok: true`, `saved_to`, `received_at_utc`, `verified`. Si el firmware espera campos distintos, armonizar de forma compatible (preferiblemente adaptar Worker y validar con traza), con tests de contrato. Evitar presuponer nombres.
3. **RAM**: investigar caída mínima a 7716 bytes asociada al intervalo del envío HTTPS (se observó `heap=18368` durante minuto 03:12, pero las causas precisas no están probadas). Separar buffer de informe, evitar copias de Strings/JSON, transferir en streaming, usar HTTPS con control de timeout y asignación, medir picos, free heap y largest free block antes/después de TLS, FS, BLE, OTA.
4. **BLE Pez Verde**: instrumentar ciclo conexión, reconexión con backoff, límite de tiempo de exploración, ACK comprobable si el dispositivo lo admite, cola serializada, recuperación tras desconexión y watchdog cooperativo. No modificar curva ni secuencia sin validación real.
5. **BLE Chihiros**: conservar My Chihiros AUTO por defecto; control CIELO solo temporal si se prueba el protocolo y recuperación automática, sin asumir que `tx_frames=0` es un fallo.
6. **Wi-Fi y AP**: evitar operaciones bloqueantes, recuperación tras pérdida, NTP sincronizado, mantener AP de emergencia, OTA protegida con timeout, persistencia segura de credenciales.
7. **Firmware OTA**: compilar ESP32-S3 con configuración de particiones/DIO y BIN de aplicación correcto; pruebas, comparar SHA-256, release firmado o verificado, manifiesto `latest.json` de versión superior a 9.5.2. Actualización iniciada por usuario desde CIELO; **no instalar en remoto mientras duerme**.
8. **Diagnóstico maestro**: distinguir error reciente/antiguo y última entrega confirmada; contador de éxito/fallo nube, HTTP code, parse ACK, memoria mínima por operación, uptime y reinicios; capturar último estado sin exponer secretos.
9. **Cloudflare seguridad**: el token GitHub se compartió en un mensaje anterior: **rotarlo** y conservar `GITHUB_TOKEN` solo como secret. HMAC operativo; confirmar material exacto firmado en fuente del firmware y reducir formatos candidatos. Añadir protección anti-replay y límites de tasa tras validar exactitud; no registrar firmas/secretos completos.
10. **Historial**: `ultimo.json` mantiene solo la última fotografía (historial de Git commits, no serie explícita). Plantear retención diaria/por incidencia con costes/rate-limits y hash deduplicado.

## Criterio de entrega de versión

- Compilación automatizada + análisis estático + pruebas funcionales de firmware + tests Worker HMAC/ACK.
- No perder AP, curva Pez Verde, WiFi almacenada, Chihiros AUTO y OTA local.
- No informar «actualizado» por consultar manifiesto 9.5.1 desde firmware 9.5.2.
- Preservar firmware conocido como recuperable.
- Nota final al usuario con **qué está implementado y verificado** frente a **qué queda bloqueado por falta de fuentes y hardware**.

Este documento contiene diagnóstico y plan; no representa firmware nuevo compilado.


## Encargo ampliado 19/10/2026: revisión y compilación OTA solicitadas a las 08:30

El usuario confirma que **ChatGPT generó el código fuente de CIELO 9.5.2 en el hilo anterior «Organizar versión 9.1»**, pero sospecha que no se guardó al llenarse dicho hilo. Su objetivo NO es solo una auditoría: solicita **versión compilada superior a 9.5.2, instalable desde el panel CIELO**, con muchas más mejoras sin perder la funcionalidad instalada.

Prioridades:
1. Intentar recuperar fielmente las fuentes/artefactos completos 9.5.2 del hilo, Library, conversación o repositorios. Las fuentes versionadas visibles en GitHub privado terminan en 9.2 y NO equivalen a 9.5.2. Las referencias a binarios 9.4.x o 9.5.1 tampoco son fuente completa de 9.5.2.
2. Investigar el informe maestro nuevo: evento previo de HTTPS con heap mínimo 7716 B, wifi 0 caídas, reset reason 3 (no interpretar sin mapa), Pez Verde sin errores de envío pero sin ACK físico, Chihiros sin prueba. Añadir telemetría de memoria máxima y mínima antes/durante/después de red HTTPS, BLE, FS y OTA.
3. Corregir el bug «Respuesta inesperada del relay»: HMAC y upload a GitHub ya funcionaron, pero el ACK JSON exitoso que devuelve Cloudflare no es aceptado por el firmware. Inspeccionar contrato real antes de cambiarlo, con tests; conservar HMAC y evitar retransmisiones infinitas/duplicadas.
4. Endurecer Wi-Fi con reconexión backoff, timeout y recuperación; BLE Pez Verde con cola serializada, reconexión, tasas/latencias, brillo independiente, control de errores reales y retorno automático al programa; Chihiros siempre My Chihiros AUTO por defecto hasta pruebas físicas.
5. Revisar watchdog sin bloqueos, integridad de FS/historial, parámetros de curva, sincronización hora/UTC, privacidad, tokens, diagnósticos claros y alertas relevantes.
6. Añadir mejoras extras útiles: mediciones de latencia, capacidad y fragmentación RAM, control de tamaño de informes, estrategia anti-replay HMAC, métricas de sincronización, aceptación del informe confirmada y protección de secretos.
7. Asegurar OTA desde CIELO: BIN ESP32-S3 C124 8 MB solo aplicación, compilación y tests CI, SHA-256, manifiesto con versión ESTRICTAMENTE superior a 9.5.2, comprobación de compatibilidad y rollback/recuperación.
8. Si se recupera el fuente completo equivalente a 9.5.2, implementar y compilar con pruebas; no instalar ni activar modificaciones del acuario sin consentimiento del usuario. Si no se recupera, NO construir ni etiquetar 9.5.3 a partir de fuente vieja 9.2: entregar la limitación documentada junto con todas las correcciones seguras factibles del relay/tests y pasos para recuperar fuente.
9. El token de GitHub que el usuario reveló en un chat es una credencial expuesta que requiere revocación/rotación; nunca publicarla ni guardarla en código.

Estado: el código fuente íntegro 9.5.2 todavía no está localizado; diagnóstico e informe en GitHub verificados. La tarea de las 08:30 ejecutará esta revisión, pero no puede garantizarse una compilación funcional si no se recupera la base.
