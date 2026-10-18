# IWAGUMI CIELO 9.4.3 — Análisis de incidentes y cambios

## Evidencia confirmada, 18/10/2026
- Firmware 9.4.0: dos episodios de congelación del HTML en red doméstica y AP Iwagumi-RGB. El iPhone sí se asociaba al AP, pero ambos servicios HTTP dejaban de responder. Ambas luces quedaban fijas en su último color, y se recuperaban al cortar y restablecer la alimentación del ATOM.
- Los dos vacíos de registro comienzan tras las muestras de 21:42:51 y 22:46:54, respectivamente; restablecimiento visible 21:57:53 y 22:53:00. La duración exacta de los bloqueos no se puede deducir de la duración de esos huecos.
- Contadores fallos_pv=0, fallos_ch=0, wifi_drops=0 antes de cada bloqueo; no excluyen llamadas BLE bloqueadas porque una llamada que no retorna no incrementa los contadores.
- max_gap_ch_ms representa tiempo entre comienzos de transmisiones, NO latencia BLE. Con redondeo de RGB y heartbeat Chihiros ~60 s puede ser esperable.
- Ram mínima antes del segundo bloque: 120468 bytes, no hay evidencia de agotamiento simple de RAM.
- El usuario instaló firmware 9.4.2: registro OTA 23:28:52 y final 23:29:03, 1745040 bytes, reinicio software ESP32 causa=3 y estado 9.4.2 a las 23:31.
- Después de 9.4.2 la UI mostró GitHub HTTPS error -1; la CA DigiCert Global Root G2 incluida no correspondía a la cadena Let's Encrypt ISRG Root X1 observada para raw.githubusercontent.com en octubre de 2026. La causa específica de error -1 NO se confirma por el código HTTP (también puede ser fallo DNS/TLS/conectividad).
- A las 23:31 la 9.4.2 llevaba 117s funcionando; no hay suficiente tiempo de funcionamiento para evaluar los bloqueos nocturnos bajo control simultáneo.

## Cambios implementados en 9.4.3
- Actualizada la confianza TLS con ambas raíces DigiCert G2 e ISRG Root X1; hostname HTTPS sigue verificado y SHA-256 del firmware sigue siendo obligatorio antes de activar OTA. Nunca utilizar setInsecure().
- Telemetría en servicio para fases BLE Pez Verde y Chihiros (conexión, escritura, recuperación AUTO) y duración real por operación; aviso si supera 5000 ms. Registra fases en RTC_NOINIT sin escritura de flash continua.
- Watchdog de la tarea principal configurado a 40s, con alimentación desde cada vuelta del loop y mientras se reciben chunks de OTA, para intentar recuperación cuando el bucle no progresa. El reinicio es medida de contingencia, no corrección confirmada de la causa raíz.
- Mantiene NVS de curvas, AP, servicio, clave OTA ya configurada, control de iluminación y registro LittleFS.
- Interfaz Servicio: campo de estabilidad/última fase reiniciada. URL `/api/health` para consulta manual.
- GitHub autoactualización permanece voluntaria: no descargar sin confirmar; la versión se verificará físicamente tras instalarla mediante OTA manual de recuperación.

## Limitaciones y criterios de aceptación física
- No se ha reproducido el bloqueo con un ATOM real ni se ha verificado la causa raíz; no declarar problema cerrado.
- Probar primero servicio web y consulta HTTPS con Chihiros en AUTO. Comprobar indicador WDT en Servicio.
- Después observar Pez Verde en AUTO y solo bajo supervisión hacer control Chihiros CIELO nocturno.
- Si hay nuevo bloqueo, obtener `/api/health`, registros del arranque y línea `REINICIO_EN_BLE` o `BLE_LENTO`. No intentar flash si la tarea está activa.
- Si Github da error HTTP -1 de nuevo, buscar detalles del enlace y considerar alternativa de navegador con HTTPS de Safari para no depender de una CA embebida.
