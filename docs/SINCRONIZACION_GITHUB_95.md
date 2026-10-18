# IWAGUMI CIELO 9.5 — Diagnóstico privado en GitHub

La 9.5 tiene **un único informe maestro local**, disponible en Servicio como `/api/master/report`. La sincronización automática a GitHub es **optativa y no queda activa por instalar el BIN**: exige desplegar un relay HTTPS de salida, con autorización del propietario.

## Arquitectura

ATOMS3 Lite (reporte local) → HTTPS verificado a Cloudflare Worker (`relay-cloudflare/worker.mjs`) → GitHub privado `rmw9mw9s49-blip/iwagumi-cielo`, archivo `diagnostico/INFORME_MAESTRO_ACTUAL.txt`.

El dispositivo NO almacena contraseñas de GitHub ni su token. No se abre ningún puerto del router ni se habilita acceso remoto al panel o a las luces. El relay solo acepta un archivo de diagnóstico de tamaño y formato limitados y lo guarda en ruta fija. En el ATOM únicamente se guardan la URL del relay y una clave dedicada del dispositivo.

## Activación inicial (propietario)

1. Crear en GitHub **un fine-grained personal access token** limitado al repositorio privado `iwagumi-cielo`, permiso **Contents: Read and write**. No usar un token de acceso global a toda la cuenta. Guardarlo exclusivamente como secreto en Cloudflare Worker.
2. Crear un Worker en Cloudflare; pegar el código `relay-cloudflare/worker.mjs`; desplegarlo con el nombre elegido. El URL debe tener formato `https://NOMBRE.workers.dev`. Este servicio puede tener un plan gratuito sujeto a límites; revisar condiciones actuales de Cloudflare.
3. En Settings → Variables and Secrets del Worker, configurar **secret** `GH_DIAGNOSTIC_TOKEN` con el token limitado anterior; crear un segundo secret `CIELO_DEVICE_TOKEN` con una cadena aleatoria de entre 32 y 120 caracteres. El propietario puede revocar o rotar cualquiera de ambos sin afectar a los colores del acuario.
4. Desde Safari local abrir CIELO → Servicio → «Vincular GitHub privado»; indicar `https://NOMBRE.workers.dev/ingest` y el **mismo** `CIELO_DEVICE_TOKEN`. Pulsar «Guardar vinculación». La clave nunca se incluye en los informes.
5. Pulsar «Sincronizar con GitHub» con Chihiros bajo My Chihiros AUTO, sin tormenta y Wi-Fi conectado. Cuando termine, comprobar el estado. GitHub privado debe mostrar el archivo `diagnostico/INFORME_MAESTRO_ACTUAL.txt`.

La sincronización periódica se intenta **cada seis horas** cuando no hay BLE crítico. Si no hay internet o el enlace está ocupado, conserva el informe local; no garantiza que GitHub esté actualizado hasta que el relay devuelva HTTP 2xx. En condiciones normales, ChatGPT puede leer ese archivo mediante su GitHub conectado **cuando el usuario solicite un análisis**. No es supervisión permanente de la conversación.

## Precauciones

- El informe no incluye SSID Wi-Fi, contraseña Wi-Fi ni clave del relay, pero puede contener fechas y diagnósticos de funcionamiento.
- El token del dispositivo queda guardado en la NVS del ESP32 sin cifrado de flash garantizado. Proteger físicamente el controlador y rotarlo si se extravía.
- No se deben publicar informes en `iwagumi-cielo-updates-`, que es el repositorio **público de distribución de firmwares**.
- La aceptación final requiere prueba real de TLS con el certificado que tenga `*.workers.dev`, puesta en marcha del Worker y confirmación de escritura en GitHub; compilar por sí solo no valida el servicio externo.
- Si el proyecto se comercializa, sustituir el esquema de una clave compartida por identidades por dispositivo, rotación y auditoría.
