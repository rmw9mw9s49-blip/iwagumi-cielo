# CIELO 9.5 · Informe Maestro y nube privada

## Qué está implementado

- `GET /api/diagnostico/maestro`: **la única fuente de datos de diagnóstico** en JSON. Incluye firmware, hora, uptime, reinicio, watchdog, memoria libre/mínima/bloque continuo, LittleFS, Wi-Fi, actividad BLE Pez Verde/Chihiros, restauración AUTO, errores, OTA GitHub y cola reciente de eventos.
- `GET /api/diagnostico/maestro?download=1`: descarga `CIELO_INFORME_MAESTRO.json`, mismo contenido.
- UI Servicio muestra resumen con botones **Ver informe**, **Descargar informe único** y **Sincronizar ahora**, configuraciones ocultas.
- Sincronización opcional HTTPS a Cloudflare Worker por tarea FreeRTOS; jamás se envían contraseñas Wi-Fi, PIN OTA, token GitHub ni direcciones MAC. Clave HMAC aleatoria compartida entre dispositivo y Worker, guardada solamente en NVS del dispositivo y en un Secret de Cloudflare; no ponerla en el repositorio.
- El Worker verifica firma HMAC-SHA256 del cuerpo y timestamp con tolerancia de cinco minutos; lo guarda en el **repositorio GitHub PRIVADO** de firmware en `diagnosticos/ultimo.json` y, durante la noche, en `diagnosticos/dias/AAAA-MM-DD.json`. Las fechas archivadas permiten comparar siete días.
- URL relay: `https://<nombre>.<cuenta>.workers.dev/ingest`, no requiere abrir ningún puerto de router; TLS verifica certificados y hostname.
- Sin configuración del relay, **el informe funciona íntegramente local** y nunca sube datos.
- Se prohíbe enviar informes si Chihiros está bajo CIELO, hay tormenta, pruebas, Wi-Fi en transición, restauración AUTO o insuficiente memoria disponible.

## Parte que requiere actuación del titular de Cloudflare/GitHub

**No hay un Worker desplegado ni credenciales externas configuradas de forma automática**. El firmware puede compilarse sin este despliegue y no afirma falsamente que el relay esté funcionando.

1. Crear una cuenta gratis en Cloudflare o utilizar una cuenta existente. En **Workers & Pages → Create Worker**, nombrar `cielo-diagnostico`.
2. Copiar y desplegar el contenido de `cloudflare/cielo-diagnostico-worker.mjs` como código del Worker (no publicar este código junto a secretos).
3. En Cloudflare → Worker → Settings → Variables and Secrets, añadir:
   - Secret `DEVICE_SECRET`: cadena aleatoria de 32-128 caracteres; **debe coincidir** con la que se escribirá en CIELO.
   - Secret `GITHUB_TOKEN`: token de GitHub **fine-grained** limitado al repositorio privado `rmw9mw9s49-blip/iwagumi-cielo` con permiso **Contents: Read and write**. No copiar nunca al ATOM ni a ChatGPT.
   - Variable `GH_OWNER`: `rmw9mw9s49-blip`.
   - Variable `GH_REPO`: `iwagumi-cielo`.
   - Variable `GH_BRANCH`: `main`, **si la rama principal del repositorio es main**; comprobarla antes (una rama distinta impide subir reportes).
4. Comprobar `https://<worker>.<cuenta>.workers.dev/health` → `{"service":"cielo-diagnostico","ready":true}`. **Ese chequeo no comprueba los secretos ni permisos de GitHub.**
5. Desde iPhone → CIELO → Servicio → **Conexión privada · configuración inicial**, introducir URL completa terminada en `/ingest` y la **misma** `DEVICE_SECRET`. Pulsar **Guardar conexión**, luego **Sincronizar ahora** con ambas luces en AUTO, sin tormentas ni pruebas, y Wi-Fi doméstico conectado.
6. Esperar al menos 30 segundos y tocar **Actualizar**. Cuando el relay indique éxito, buscar el archivo `diagnosticos/ultimo.json` en el repositorio privado. Al ser un archivo privado, el asistente con GitHub conectado podrá leerlo cuando el usuario se lo solicite; no hay vigilancia autónoma continua.

## Privacidad y límites

- Nadie puede acceder al ATOM desde GitHub; flujo solo **ATOM → Worker → repositorio privado**.
- Un informe robado durante transporte o con firma inválida es rechazado, sin desactivar HTTPS.
- El informe contiene información operativa sensible de la casa, horarios, Wi-Fi RSSI, uptime y programación; sigue siendo privado y exige acceso a la cuenta de GitHub.
- **No hay acceso remoto directo del asistente al dispositivo**. Accede únicamente a informes ya sincronizados en el repo privado y solo mediante GitHub conectado.
- El watchdog de la 9.4.3 intenta reiniciar un cuelgue, pero no demuestra haber eliminado su causa raíz.
- Los registros se condensan, pueden faltar segundos previos al bloqueo; conservar una línea anterior de RTC facilita el análisis, pero los cortes de alimentación pueden perder datos RTC.
- Cloudflare Workers y GitHub tienen cuotas y condiciones de uso que podrían cambiar.
- No usar como sistema de seguridad vital; las luminarias deben continuar su ciclo natural de fábrica si falla el dispositivo.

## Validación

Compilación automatizada en `.github/workflows/cielo_v95.yml`. El relay incluye pruebas simuladas `node cloudflare/test-relay.mjs` para verificar HMAC, contenido alterado, GitHub falso y no revelación de token.
**Pendiente de prueba física:** ejecución durante una noche y envío real a Worker desplegado.
