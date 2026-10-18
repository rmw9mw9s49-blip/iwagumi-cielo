# Entrega CIELO 9.5.1 · 19/10/2026

## Estado verificado
- **Firmware CIELO 9.5.1** compilado satisfactoriamente en GitHub Actions privado: `39175995157`.
- **BIN ESP32-S3 C124 app-only** `IWAGUMI_CIELO_V951_SOLO_APLICACION.bin`, 1.769.504 bytes, SHA-256 `d38841e3947e2849ef55702e324b28a271dcaa3b9a875e9474d6932e26fdaf5a`.
- Publicado y accesible públicamente en `https://github.com/rmw9mw9s49-blip/iwagumi-cielo-updates-/releases/tag/v9.5.1`. Release contiene el BIN de tamaño correcto.
- Manifiesto público `https://raw.githubusercontent.com/rmw9mw9s49-blip/iwagumi-cielo-updates-/main/latest.json` indica v9.5.1, tamaño y digest correctos.
- **Workflow de publicación pública 39176344823 SUCCESS.** GitHub tiene listo el firmware; **todavía no se ha probado la instalación física por Internet en el ATOM del usuario**.

## UX y curvas incluidas
- Pez Verde: perfil intenso por defecto, 27 puntos del `DEFAULT_POINTS` (14:30 magenta, 21:25-22:45 dorado a cobre/carmín, nocturno azul hasta 24:00), primera migración guarda `c95PreviousCurve`, marca `c95IntenseReady`; no reescribe ediciones posteriores. El usuario **había autorizado explícitamente** sustituir la anterior al actualizar.
- Se retiró la UI de «Aplicar Impacto»/«Restaurar Impacto», y también el Laboratorio avanzado antiguo. La tormenta queda bajo un menú opcional separado, no como laboratorio.
- Chihiros inicia siempre bajo My Chihiros AUTO, con opción de sesión CIELO entre 14:00 y 23:05 bajo confirmación, luego restaura My Chihiros. **No existe control autónomo CIELO 24h validado**; no dar a entender que sí.
- Registro: **un único informe maestro** `GET /api/diagnostico/maestro` en formato JSON, descarga de ese mismo informe, y acciones «Ver informe», «Sincronizar ahora», «Actualizar». Incluye RTC watchdog/fase previa, memoria, errores BLE, Wi-Fi, estado OTA, historial reciente.
- Firmware fuente privado rama `cielo-9-5-informe-maestro-nube` (archivo `firmware_v95/main.cpp` y módulos `src/cielo95_*.h`).

## Sincronización GitHub privado
- Preparada y comprobada con pruebas unitarias simuladas (HMAC-SHA256 y escritura GitHub) pero **NO conectada todavía a un servidor Cloudflare real**.
- Fuente del relay en `cloudflare/cielo-diagnostico-worker.mjs`, configuración detallada en `docs/CIELO95_PUESTA_EN_MARCHA_NUBE_PRIVADA.md`.
- Requiere que el propietario despliegue Worker HTTPS, configure `DEVICE_SECRET`, `GITHUB_TOKEN` de permisos Contents read/write limitado al repo, `GH_OWNER`, `GH_REPO`, `GH_BRANCH=main` como secretos y variables de Cloudflare; después introducir en CIELO Servicio URL https terminada /ingest y solo `DEVICE_SECRET` dedicado (NUNCA token de GitHub) y pulsar «Sincronizar ahora».
- No se abren puertos ni se expone el panel LAN. Cuando `diagnosticos/ultimo.json` exista, la conexión GitHub del usuario podrá recuperarlo a demanda y analizar una noche sin nuevas capturas.
- Si no se configura relay, el Informe Maestro funciona íntegramente **local**.

## Procedimiento de aceptación
1. Con Chihiros My Chihiros AUTO, sin tormentas ni pruebas, Wi-Fi casa conectado, iPhone Safari `http://192.168.0.25` → Servicio → Comprobar versiones.
2. Confirmar «9.5.1 disponible» y pulsar «Actualizar CIELO». **No interrumpir corriente** ni volver a pulsar mientras descarga/escribe. Puede haber corte temporal de Safari por reinicio.
3. Esperar y reabrir `http://192.168.0.25` → Servicio → comprobar «Versión instalada: 9.5.1» y «Informe Maestro». Verificar curva de Pez Verde al día siguiente (sin forzar demo) y Chihiros My Chihiros AUTO.
4. Solo después de aceptación física, activar Worker privado y validar primer informe.
5. Ante error/queda instalada 9.4.4, **no afirmar éxito**, descargar la BIN publicada y usar Servicio → Instalación manual de recuperación (avanzado) con clave OTA existente.

## Limitaciones
- Los bloqueos BLE de 9.4.0 no tienen causa raíz confirmada; watchdog y trazas son mitigaciones, no prueba de estabilidad prolongada.
- La transmisión cloud se ejecuta aparte para reducir interferencias BLE, pero todavía necesita prueba física con el ATOM.
- Los controles y firmwares solo conocen estados enviados/registrados; no verifican físicamente luz/CO₂.
