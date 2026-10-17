# IWAGUMI CIELO v3.1-S3

Programa de luz trasera Pez Verde para **M5Stack ATOMS3 Lite C124** (ESP32-S3, 8 MB). Curvas RGB y brillo hardware separadas, panel web desde el iPad/iPhone, amanecer rosado, día neutro, atardecer dorado y luz lunar de 23:00 a 00:00.

**La Chihiros no está controlada por este firmware.** Sigue usando su aplicación y programación original mientras no verifiquemos el protocolo de la lámpara.

## Estado comprobado

En la pantalla Pez Verde real se han probado desde nRF Connect: cambio RGB, apagado y brillo al 10 y 30 %. **Aún NO hemos verificado** encendido remoto, brillo lunar 1 %, compilación final, comunicación BLE desde ATOMS3 ni reconexiones automáticas.

## Preparar firmware desde GitHub

1. Abre **Actions → Compilar IWAGUMI ATOMS3 Lite**.
2. La tarea ejecuta pruebas de las curvas y compila para ESP32-S3.
3. Solo si termina con indicador verde, descarga el artefacto `IWAGUMI_ATOMS3LITE_LISTO_PARA_GRABAR`.
4. En ese ZIP está `IWAGUMI_ATOMS3LITE_COMPLETO.bin`, imagen unificada para dirección `0x0`. La instalación por USB desde el iMac se hará guiada por separado.

No instalar el programa del ATOM Lite C008 en el ATOMS3 Lite C124.

## Uso previsto

El ATOMS3 ofrece una Wi-Fi local `Iwagumi-RGB` y panel en `http://192.168.4.1`. Los datos de inicio de sesión de fábrica son de prueba y deben personalizarse antes de uso prolongado. El iPad permite configurar la Wi-Fi doméstica 2,4 GHz, para que el equipo sincronice su hora tras reinicios. No publiques tu contraseña personal de Wi-Fi en el repositorio.

Durante pruebas cierra DuoCo Strip y nRF Connect. Prueba primero encendido y un color tenue de día, con observación directa del acuario. Si algo falla, desconecta únicamente el ATOMS3 y usa la app original.

## Archivos

- `src/main.cpp`: firmware principal para ESP32-S3 y BLE.
- `src/schedule_core.h`: 28 puntos, interpolaciones y brillo.
- `src/ui.h`: web de control.
- `platformio.ini`: placa y particiones de 8 MB.
- `test/test_schedule.cpp`: pruebas automáticas de las curvas.
- `.github/workflows/compilar.yml`: construcción automática en GitHub Actions.

Perfil: 14:30–15:35 amanecer rosa 0–20 %; 15:35–21:10 día 20 %; 21:10–22:10 dorado progresivo hasta 30 %; 22:10–23:00 cobre a crepúsculo; 23:00–00:00 azul lunar al 1 %; el resto apagado.

**Proyecto experimental: compilar no equivale a haber probado el dispositivo real.**