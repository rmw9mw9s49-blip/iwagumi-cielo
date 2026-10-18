# IWAGUMI CIELO Studio 9 — Rediseño iPhone

Inicio el 18/10/2026. Es una rama de producto conceptual, no una versión de firmware instalada.

**Dirección visual:** grafito profundo, tipografía nativa, imágenes del paisaje, dos controles de lámparas, cuatro escenas. Dos secciones principales: «Luz» y «Curvas». Sin párrafos instructivos ni diagnósticos en Inicio. En Ajustes se conserva el acceso técnico.

**Código producido en conversación:** paquete IWAGUMI_CIELO_9_STUDIO_COMPLETO.zip, con web/index.html, manifest e iconos; proyecto iOS/IwagumiCielo.xcodeproj en SwiftUI y APIController con HTTP Basic/Keychain; capturas y cabeceras de integración en docs/. El usuario puede descargarlo desde esta conversación. Los archivos fuente todavía no están publicados en el repositorio.

**API compatible firmware 8.1:** GET /api/status; POST /api/manual y /api/chihiros/manual; POST /api/chihiros/stop; /api/clock. Pez Verde responde a su programación en el ATOM; Chihiros conserva la curva en My Chihiros. No se puede anunciar sincronización continua de la curva Chihiros mientras no se desarrolle/valide ese firmware.

**Pruebas:** Chromium / 393, 375 y 1280 px sin errores JS ni desbordamientos; mocks de GET status y POST Chihiros, interacción básica completada. Swift parser y plutil validan sintaxis de código/proyecto iOS, pero no compilación Xcode, firma o ejecución en dispositivo.

**Seguridad:** V7/V8.1 no modificadas. Próximo paso: integración web de Studio 9 en una rama firmware_v9 DIO80 nueva; probar arranque del AP, credenciales y retorno AUTO físico. Después compilar SwiftUI en Xcode y realizar prueba real en iPhone.

Referencia de diseño: Apple Home/HIG, Philips Hue, sin reutilización de marcas o elementos protegidos.
## Entrega integrada, 18/10/2026

Firmware **V9 Studio** generado en `firmware_v9/main.cpp`, panel exacto en `src/ui_v9.h`, icono en `src/ui_v9_icon.h`, entorno `platformio_v9.ini` y workflow `.github/workflows/cielo_v9.yml`. Compilación correcta en GitHub Actions: https://github.com/rmw9mw9s49-blip/iwagumi-cielo/actions/runs/39112836973 . Artefactos: binario completo en offset 0x0 y **app-only en offset 0x10000**; se prefiere el segundo para conservar la NVS de 8.1. Se validó que el payload app-only coincide byte por byte con la imagen completa en 0x10000 y que el PNG del icono es válido. También se mejoró la recuperación AUTO forzada desde el panel. No hay test físico aún de este firmware V9.

El paquete de entrega incluye app SwiftUI con dos errores de rango corregidos, proyecto Xcode, vistas de diseño, documentación, script opcional de instalación para Mac y copia de recuperación 8.1. Swift sintaxis y project.pbxproj verificados en entorno Linux, pero **no compilado ni firmado con Xcode ni instalado en iPhone**. Para ese paso se necesitará un Mac moderno. La curva automática Chihiros continua en My Chihiros; V9 solo permite vista previa y control manual temporizado con AUTO posterior.
