# IWAGUMI CIELO Studio 9 — Rediseño iPhone

Inicio el 18/10/2026. Es una rama de producto conceptual, no una versión de firmware instalada.

**Dirección visual:** grafito profundo, tipografía nativa, imágenes del paisaje, dos controles de lámparas, cuatro escenas. Dos secciones principales: «Luz» y «Curvas». Sin párrafos instructivos ni diagnósticos en Inicio. En Ajustes se conserva el acceso técnico.

**Código producido en conversación:** paquete IWAGUMI_CIELO_9_STUDIO_COMPLETO.zip, con web/index.html, manifest e iconos; proyecto iOS/IwagumiCielo.xcodeproj en SwiftUI y APIController con HTTP Basic/Keychain; capturas y cabeceras de integración en docs/. El usuario puede descargarlo desde esta conversación. Los archivos fuente todavía no están publicados en el repositorio.

**API compatible firmware 8.1:** GET /api/status; POST /api/manual y /api/chihiros/manual; POST /api/chihiros/stop; /api/clock. Pez Verde responde a su programación en el ATOM; Chihiros conserva la curva en My Chihiros. No se puede anunciar sincronización continua de la curva Chihiros mientras no se desarrolle/valide ese firmware.

**Pruebas:** Chromium / 393, 375 y 1280 px sin errores JS ni desbordamientos; mocks de GET status y POST Chihiros, interacción básica completada. Swift parser y plutil validan sintaxis de código/proyecto iOS, pero no compilación Xcode, firma o ejecución en dispositivo.

**Seguridad:** V7/V8.1 no modificadas. Próximo paso: integración web de Studio 9 en una rama firmware_v9 DIO80 nueva; probar arranque del AP, credenciales y retorno AUTO físico. Después compilar SwiftUI en Xcode y realizar prueba real en iPhone.

Referencia de diseño: Apple Home/HIG, Philips Hue, sin reutilización de marcas o elementos protegidos.