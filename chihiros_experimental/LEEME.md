# IWAGUMI CIELO — futura Chihiros WRGB II Slim 60

**ESTADO: solamente investigación y generador de paquetes, sin transmisión Bluetooth.**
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

## Datos por obtener del usuario
1. Captura de My Chihiros > información de dispositivo (modelo preciso y firmware).
2. Captura de nRF Connect con la lámpara descubierta: nombre BLE exacto, prefijo DYSILN o DYSLxx, y servicio GATT. **Solo leer. No hacer WRITE.**
3. Copia/captura de curva actual con horas y porcentajes R/G/B. Guardar respaldo ANTES de modificaciones.

## Próximas fases (después de identificar la unidad)
1. Firmware de solo escaneo Chihiros y Pez Verde; conservar firma DIO80.
2. Prueba manual protegida (pequeño cambio RGB durante horario diurno), con retorno a la configuración Chihiros.
3. Verificar comportamiento tras desconectar BLE, reinicio de ATOM y corte de corriente; diseñar apagado de emergencia y recuperación del horario local.
4. Solo si lo anterior funciona, coordinación de 2 controladores BLE y programación por segundos con valores enteros, sin cambios innecesarios.
5. Evitar conexión del móvil My Chihiros durante la prueba con ATOM.

NO compilar nuevo firmware de producción hasta superar las comprobaciones físicas.
