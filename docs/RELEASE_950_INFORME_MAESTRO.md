# IWAGUMI CIELO 9.5.0 — entrega

**CI confirmada:** workflow `IWAGUMI CIELO 9.5 - Informe maestro y nube privada` success
https://github.com/rmw9mw9s49-blip/iwagumi-cielo/actions/runs/39174361548

## Firmware

- Archivo `IWAGUMI_CIELO_V95_SOLO_APLICACION.bin`
- Binario ESP32-S3 OTA app-only, flash DIO80, ATOMS3 Lite C124; conserva NVS, credenciales Wi-Fi y PIN OTA.
- Longitud: **1.771.776 bytes**.
- SHA-256 verificado: `7a14bba4d44c43c4d9104233ca4354eabdeb1ac1561f5a89fd8df30f95010f75`.

## Funcionalidad

- Informe maestro único `/api/diagnostico/maestro` con estado y últimos registros, descarga JSON.
- Centro de salud de CIELO en Servicio, sin 3 informes duplicados.
- Relay Cloudflare Worker `cloudflare/cielo-diagnostico-worker.mjs`, autenticación HMAC/SHA-256, sello temporal ±5min, registra `diagnosticos/ultimo.json` y archivo diario en GitHub privado.
- Sincronización opt-in en tarea FreeRTOS separada, con filtro de estado para no interrumpir el control Bluetooth.
- Mantiene watchdog (40s), curva Pez Verde/Chihiros, OTA, controles y recuperación AUTO de 9.4.4.
- Tests Node de relay firmando informes y detectando alteraciones, pruebas de CA GTS R1 y scripts UI, compilación PlatformIO.

## Estado de aceptación

- [x] Compilación y pruebas automáticas superadas.
- [x] BIN descargado y verificado SHA-256.
- [ ] Instalación física en ATOMS3 Lite.
- [ ] Observación de estabilidad nocturna de ambas luminarias bajo CIELO.
- [ ] Despliegue real de Cloudflare Worker y configuración de GitHub fine-grained token como secreto del Worker.
- [ ] Confirmar informe real en GitHub privado y consulta del asistente.

**Advertencia:** no proclamar disponible la nube privada hasta desplegar y configurar el Worker. No afirmar corregidos definitivamente los cuelgues previos sin prueba física.
