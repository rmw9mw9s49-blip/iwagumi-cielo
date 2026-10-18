# CIELO 9.4.3 — entrega de prueba

Compilación GitHub Actions: https://github.com/rmw9mw9s49-blip/iwagumi-cielo/actions/runs/39170832803

Resultado CI: SUCCESS; target: ATOMS3 Lite C124 ESP32-S3 / 8 MB / DIO80. **La prueba física en el equipo del usuario continúa pendiente.**

- Nombre de aplicación OTA: `IWAGUMI_CIELO_V943_SOLO_APLICACION.bin`
- Tamaño: **1.750.352 bytes**
- SHA-256: `c5efb2563aeeea9f506b9ce3d45c5d1ff3992bc9ae78792d2dd7aad24d61fd2c`
- No cargar desde la web la imagen `WIFI_SEGURO_DIO80.bin` de 1.815.888 bytes.
- Cambios: WDT 40s, fases BLE Pez Verde/Chihiros, monitor de RAM contigua y latencia real, reducir reconexiones PV a <=5/min mientras Chihiros CIELO activo, CA ISRG Root X1 además de DigiCert G2, preservar OTA antigua y curvas.
- **Limitaciones:** no está resuelta ni demostrada la causa raíz de los cuelgues 9.4.0, el watchdog ofrece recuperación provisional; la consulta HTTPS de GitHub tras nueva CA todavía requiere test físico. No publicar como versión estable antes de prueba.
- Distribución pública: no subir solo manifiesto sin publicar antes BIN correspondiente. `latest.json` sigue en v9.4.0 para no ofrecer un archivo ausente.
