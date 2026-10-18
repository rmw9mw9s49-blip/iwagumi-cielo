# IWAGUMI CIELO — aplicación nativa para iPhone

El proyecto SwiftUI/Xcode de la app iOS 9 ha sido creado y respaldado en la **Biblioteca de ChatGPT** del usuario, como `/IWAGUMI_CIELO_9_APP_iPHONE_SWIFTUI.zip` (18 de octubre de 2026).

Contiene `CieloApp.swift`, `CieloController.swift`, `CieloViews.swift`, `Info.plist`, `IwagumiCielo.xcodeproj/project.pbxproj`, `Assets.xcassets` y las imágenes de icono y acuario.

**Estado:** proyecto fuente nativo preparado; aún requiere abrirse y compilarse en Xcode, firmarse y probarse físicamente en iPhone. No es firmware del ATOM ni un archivo `.bin`. El firmware de la luz se mantiene por separado en `firmware_v91/` y `platformio_v91.ini`.

**Próximos pasos:** mejorar diseño minimalista, conectar de forma estable con el ATOM por Wi-Fi local, comprobar permisos iOS de red local/ATS, probar en iPhone y distribuir como app de pruebas sin tocar la instalación actual del ATOM hasta validación.

**Conservación:** no perder ni sobrescribir el ZIP de la biblioteca; para retomar el proyecto, recuperar esa copia. No contiene claves privadas del usuario.

## Actualización CIELO 9.2 — 18/10/2026

Se creó una versión nativa SwiftUI ajustada al diseño mínimo de Studio 9.2: Inicio de consulta sin escenas ni controles, Curvas editable con puntos, guardar/cargar/exportar/restaurar y pruebas manuales, más diagnósticos Wi-Fi. Se respaldó el código fuente corregido en Biblioteca ChatGPT: `/IWAGUMI_CIELO_9_2_APP_iPHONE_SWIFTUI_FINAL.zip`.

El firmware correspondiente está aislado en `firmware_v92/main.cpp`, `src/ui_v92.h`, `platformio_v92.ini` y CI `.github/workflows/cielo_v92.yml`. HTML: `design_v9/CIELO_STUDIO_9_2_DEMO.html`.

**Estado verificado:** compilación firmware DIO80 correcta y pruebas estáticas de interfaz/curvas; app iOS solo comprobada por parser Swift, sigue pendiente Xcode real y prueba de iPhone. La conexión Wi-Fi doméstica debe verificarse físicamente y el código de causa se muestra en Ajustes (no implica que esté resuelto). La curva Chihiros editable se guarda en ATOM **como borrador**, sin reprogramar su AUTO existente.
