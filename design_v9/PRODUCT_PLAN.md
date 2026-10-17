# IWAGUMI CIELO 9 — diseño, investigación y siguiente versión

**Estado (18/10/2026):** el prototipo iPhone ya existe como HTML autónomo descargable y ha sido probado en navegador móvil (393×852). **Todavía NO es firmware instalable, ni controla luces**. Mantener intactas V7 y V8.1.

## Benchmark
- My Chihiros: curva y presets propios; el usuario observa saltos de color visibles. https://apps.apple.com/us/app/my-chihiros/id1478240739
- Philips Hue: grupos de luces y escenas accesibles desde la primera pantalla. https://www.philips-hue.com/en-us/explore-hue/apps/bridge
- AquaBle: gráfico RGB de 24h, vista y edición táctiles. https://github.com/caleb-venner/AquaBle
- Adaptive Lighting: transición e intervalo independientes, lógica nocturna. https://github.com/basnijholt/adaptive-lighting
- Pez Verde: color ambiental/degradado y presets de fondo. https://pezverde.es/pantallas-retroiluminadas/2606-pantalla-retroiluminada-rgb-pezverde-60-x-35.html
- Aquarimate: parámetros, cambios de agua, abonado, fauna y mantenimiento. https://www.aquarimate.com/
- Apple HIG: jerarquía simple, controles claros, recuperación ante errores y accesibilidad. https://developer.apple.com/design/human-interface-guidelines/design-principles/

## Prototipo preparado esta noche
- Cuatro secciones: Inicio, Curvas, Escenas, Ajustes.
- Inicio: identidad IWAGUMI CIELO, representación del iwagumi, dos tarjetas de luminarias y gráfico de ambas.
- Curvas: comparación de 24h; Chihiros y Pez Verde pueden seleccionarse y editarse individualmente sin mezclarse.
- Escenas: amanecer rosa, luz natural, atardecer cobre y luna azul, en modo simulación.
- Ajustes: diagnóstico BLE/Wi-Fi, exportar/importar JSON del borrador, apariencia, acceso directo iPhone.
- Idioma español, interfaz iPhone 393x852, dark premium y light alternativo, botones grandes, tipografía de sistema y sin librerías externas.
- Pantalla de inicio Apple / web manifest / iconos png 180, 192 y 512 / service worker **solo alojado en HTTPS**.
- El HTML autónomo se encuentra en el artefacto de esta conversación IWAGUMI_CIELO_9_PROTO_IOS.zip y también disponible como IWAGUMI_CIELO_9_DEMO.html.
- Tests de navegador: vistas navegables, selector Ambas-Chihiros-Pez Verde, edición, escenas, ajustes; cero errores JS.

## Integración segura de dos luces
- Chihiros WRGB II Slim 60, firmware 24, prefijo BLE DYSL60, Nordic UART 6E400001/2/3, 17 puntos reales confirmados; orden manual RGB y regreso AUTO verificados físicamente con nRF Connect y con V8.1.
- Pez Verde ELK-BLEDOB, Bluetooth FFF0/FFF3, 28 puntos y manejo por lotes que funciona en V7.
- Los dos canales mantienen curvas, formatos, estados, telemetría y recuperación diferentes.
- No sobrescribir horarios guardados My Chihiros; no usar comandos de borrado/reset.
- El ATOM debe serializar las conexiones BLE por dispositivo. Registrar cada envío, error, reconexión y retorno a AUTO.
- En fallo de ATOM, Chihiros en modo manual podría mantener último brillo: un comando AUTO enviado por software NO es un respaldo ante pérdida total de alimentación. Acordar protección adicional antes de automatizar un día entero; mantener rutina de fábrica y probar a fondo.
- Cuando no haya hora válida tras corte, recuperar la hora desde iPhone, red local AP Iwagumi-RGB primero.
- El firmware V9 final solo podrá instalarse después de compilación DIO80 y test físico de 24h con ambas luces.
- Evitar forzar luz nocturna repetidamente durante pruebas.

## iPhone
Fase A: acceso de Safari a servidor local del ATOM + Añadir a pantalla de inicio. La web local requiere conectar el iPhone a Iwagumi-RGB.
Fase B: PWA web completa con HTTPS y service worker para caché offline; API segura hacia controlador local requiere plan explícito de red y autenticación. HTTP 192.168.4.1 no equivale a HTTPS.
Fase C: evaluar app iOS Swift si se requiere control nativo Bluetooth y notificaciones fuera del navegador.

## Funciones para después
1. Diario de agua ultrarrápido: NO2, NH4, NO3, conductividad, cambios, abonado, fauna y fotos. No saturar Inicio.
2. Recordatorios de mantenimiento de filtro Oase, limpieza, poda y cambios de agua.
3. Historial comparativo de fotos del paisajismo y escenas.
4. Diagnóstico BLE exportable y explicación sencilla de errores.
5. Perfiles ligados al vinilo degradado azul para compensar rosa, cobre y luna.
6. Control CO2 solo si se puede integrar Energeeks de forma fiable con fail-safe.

## Próximas acciones
- Revisión estética por el usuario del prototipo actual.
- Convertir el prototipo a panel conectado mediante API de estado **solo lectura** en nueva variante compilable sin reemplazar V8.1.
- Construir motor de Chihiros a intervalos de 2–4 s con colas de mensajes y pruebas de fallo. La resolución real de sus LED en enteros puede dejar micro-escalones.
- Probar comportamiento tras desconexión, restauración AUTO, corte de corriente y dos luces activas antes de autorizar control permanente.
