# IWAGUMI CIELO — futura Chihiros WRGB II Slim 60

**ESTADO: investigación, interpolación y pruebas OFFLINE. No existe firmware Chihiros instalable aún.**
El firmware funcional de Pez Verde V7 NO se modifica.

## Evidencia externa
- https://github.com/TheMicDiet/chihiros-led-control/blob/main/docs/protocol.md
- https://github.com/BartdeJonge/chihiros-esphome
- WRGB II Slim suele anunciarse como DYSILN / DYSLxx; confirmar unidad concreta.
- Nordic UART BLE: servicio 6E400001, write 6E400002, notify 6E400003.
- 3 canales R/G/B (0..100%); comando manual 5A 01 07 msg_hi msg_lo 07 canal % XOR.
- La escritura puede interrumpir el modo automático interno: no habilitar control constante ni alterar horarios sin plan de recuperación.

## Trabajo completado
- chihiros_protocol.h codifica solamente cambios individuales RGB según protocolo publicado.
- test_protocol.cpp verifica la trama documentada, checksum, incrementos y bytes reservados.
- No hay BLE en el módulo, no se envían órdenes a ninguna luminaria.
- GitHub Actions compila el test sin hardware.

## Datos confirmados por el usuario
- WRGB2 SLIM 60, firmware 24, nombre BLE prefijo `DYSL60`.
- nRF Connect confirma `6E400001` Nordic UART, RX Write `6E400002`, TX Notify `6E400003`.
- El usuario confirma que los 17 puntos en `chihiros_curve.h` son los valores que tenía guardados en My Chihiros. Son nuestra referencia.
- Registro solo de modelo y prefijo del dispositivo; no es necesario conservar el ID completo.
- El único requisito antes de probar es que confirme que **My Chihiros puede volver a modo AUTO** sin perder esos ajustes.

## Próximas fases (después de identificar la unidad)
1. Firmware de solo escaneo Chihiros y Pez Verde; conservar firma DIO80.
2. Prueba protegida en horario diurno: comprobar primero la recuperación AUTO (`switchToAuto` o `switchToScene`), después un cambio mínimo de canal, y restauración inmediata. Los comandos de modo se generan sin incluir nunca RESET.
   IMPORTANTE: el firmware 24 no se ha probado físicamente con estos comandos; no utilizar a medianoche.
3. Verificar comportamiento tras desconectar BLE, reinicio de ATOM y corte de corriente; diseñar apagado de emergencia y recuperación del horario local.
4. Solo si lo anterior funciona, coordinación de 2 controladores BLE y programación por segundos con valores enteros, sin cambios innecesarios.
5. Evitar conexión del móvil My Chihiros durante la prueba con ATOM.

NO compilar nuevo firmware de producción hasta superar las comprobaciones físicas.
