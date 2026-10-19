# IWAGUMI CIELO 9.5.3 — candidato de firmware (ESP32-S3 C124)

> **Estado**: candidato; compilación CI en curso. No publicar como actualización estable ni instalar hasta verificar el resultado y hacer una prueba física supervisada. Sustituye a 9.5.2 y mantiene curva Pez Verde/My Chihiros AUTO.

## Correcciones de código

1. Recuperación de Wi-Fi: si el router falla se conserva Iwagumi-RGB (192.168.4.1); se reintenta la red doméstica con esperas progresivas 15, 30, 60, 120 minutos como máximo, solo con credenciales guardadas y sin OTA, control manual, tormenta ni recuperación AUTO Chihiros en curso. Estado previo grabado antes de AP_STA para no reintentar inmediatamente tras PANIC.
2. BLE Pez Verde: backoff tras conexión o escritura fallida, máximo 120 s entre intentos; sin cambiar el protocolo RGB/brillo, el orden de comandos, el horario ni la curva.
3. NVS: corregida clave de 16 caracteres `c95PreviousCurve` (inválida) por `c95PrevCurve` (válida). Primera migración pendiente conserva curva y horario existentes, crea copia si hay espacio y marca como revisada: **nunca sobrescribe la curva del usuario**.
4. Cloud HMAC-SHA256: firma incremental `timestamp + "." + report` sin construir copia completa de 16–28 KB. Se conserva CA TLS y firma autenticada; exige el campo `saved:true` (acepta espacios de JSON) para declarar éxito.
5. Informe maestro: añade estado persistido/etapa/código de Wi-Fi, número de intentos, demora de reintento, mínimo de RAM desde el arranque, historial de errores y racha de fallos BLE. Estado `atencion` si no hay Wi-Fi o el mínimo de heap es inferior a 24 KB.
6. OTA: versión `9.5.3` y configuración de construcción `platformio_v953.ini`, aplicación ESP32-S3 flash 8 MB, particiones idénticas a 9.5.2; actualización HTTPS con SHA-256, solo tras confirmación en el panel.

## Pruebas exigidas

- [ ] Validación de invariantes UI/curvas, firmas y certificados TLS en GitHub Actions.
- [ ] Compilación PlatformIO ESP32-S3 8MB / DIO 80 MHz exitosa.
- [ ] BIN `IWAGUMI_CIELO_V953_SOLO_APLICACION.bin` con cabecera ESP32 válida, tamaño y SHA-256.
- [ ] Revisión de tamaño de aplicación respecto a particiones OTA.
- [ ] Prueba supervisada de arranque, preservación de curvas, apagado/encendido PV, una reconexión simulada, My Chihiros AUTO sin intervención y respuesta del relay; estas no pueden comprobarse solo con CI.
- [ ] Publicación y manifiesto `latest.json` en canal público una vez validada la seguridad de la instalación.

## Precauciones

No flashear el firmware `firmware.bin` en `0x0`: es **solo la partición de aplicación**, no imagen de recuperación completa. Mantener copia probada de 9.5.2. La prueba física es indispensable: un BIN compilado no demuestra compatibilidad BLE/puertos/chip. No introducir tokens de GitHub en el ATOM.
