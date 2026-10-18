# IWAGUMI CIELO 9.4 — entrega y límites verificados

## Estado
- Fuente principal permanece **privada**, sin claves Github incrustadas.
- ATOMS3 Lite C124: ESP32-S3, 8MB, `flash_mode=dio`, `f_flash=80MHz`.
- Compilación de `platformio_v94.ini` automatizada por `.github/workflows/cielo_v94.yml`.
- BIN `IWAGUMI_CIELO_V94_SOLO_APLICACION.bin`: actualizar desde Mac en `0x10000` una vez.
- La OTA local permite futuras instalaciones por Wi-Fi **desde el navegador del iPhone** eligiendo el BIN. No es todavía un sistema de comprobación/descarga desatendida desde GitHub.
- El repositorio **público separado** de solo archivos `iwagumi-cielo-updates` todavía debe crearse. La integración de comprobación de versiones dependerá de completar esta infraestructura. No publicar el repo privado.

## Fotografía e investigación RGB
Valores transmitidos físicamente en la sesión 16/10/2026 (Pez Verde con vinilo azul fijo):
- Hielo `200/220/240` a 10% y 30%.
- Dorado `255/190/120` a 30%.
- Dorado intenso `255/160/40` a 30%.
- Naranja `255/112/32` a 30%.
- Cobre rojizo `255/72/36` a 30%.

El montaje de la prueba 9.2.6 muestra cuánto domina el azul de fondo; no hay una copia verificada de las fotografías originales de *todos* los ensayos, por lo que el color *Impacto 9.4* debe calificarse físicamente.
Nuevo perfil Pez Verde `src/schedule_v94.h`: magenta, violeta, coral y oro/cobre/carmín más notorios, brillo hasta 50% en atardecer. No se activa por instalar, hay botón explícito «Aplicar colores intensos» y restauración de backup.

## Servicio
- LittleFS en partición de datos, montaje no destructivo habitual, rotación automático de registro al llegar 180KB.
- Resumen de transmisiones agrupadas por minuto en vez de escribir cada 2s (desgaste flash).
- Errores y eventos significativos detallados; informe TXT copiable y descargable.
- Muestra uptime, heap mínimo, caídas Wi-Fi, estado y retorno AUTO, BLE y última tormenta.
- No transmite información de manera automática a ChatGPT ni a servidores externos.
- El log permite auditoría de las órdenes BLE *enviadas*; no verifica que la pantalla haya mostrado exactamente el tono.

## OTA local segura (primer uso)
1. Instalar 9.4 por USB. Desde iPhone conectar al AP `Iwagumi-RGB` e ir a `http://192.168.4.1`.
2. Terminar antes los ensayos y asegurarse de que Chihiros esté en AUTO.
3. Mantener pulsado durante 2s el botón integrado ATOMS3 Lite GPIO41. Ventana de 120s.
4. Abrir apartado Servicio/Actualizaciones, elegir contraseña OTA única de mínimo 12 caracteres y pulsar Configurar. Se guarda solo SHA256 de clave en NVS.
5. Para cada actualización futura: descargar BIN auténtico, abrir panel en LAN, introducir contraseña OTA, elegir BIN, pulsar Instalar. ATOM escribe partición de aplicación inactiva, valida imagen y reinicia.
6. Nunca cortar alimentación durante escritura. Conservar USB y BIN anterior como recuperación de emergencia.

## Audio tormenta
Safari iOS requiere tocar «Escuchar trueno de prueba»; el usuario debe escuchar ese trueno para validar salida. Mantener Safari en primer plano y volumen audible durante la tormenta; si se suspende la pestaña no es fiable. El ATOM no contiene altavoz. Evento BLE de relámpago sí se registra independiente del audio.

## Pendiente de validación física
- Cómo cambia Pez Verde en la habitación con vinilo azul y brillo 50%.
- Audio desde el iPhone en una prueba real.
- Pareo OTA GPIO41 y primera subida desde Safari (aún no probados con el hardware).
- Montaje LittleFS real; archivo de log exportado.
- Recuperación desde OTA interrumpida, fail-safe en prueba real.
