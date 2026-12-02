# ResQ 2.0 — firmware ESP32

Firmware del prototipo físico ResQ: monitoreo ambiental, detección de movimiento, alertas locales, OLED interactiva y publicación a ThingSpeak.

> **Estado:** versión integrada para pruebas académicas; validar en hardware después de cualquier cambio de firmware.
>
> **Seguridad:** prototipo académico. No reemplaza un detector certificado de gas, incendios o intrusión. Las lecturas MQ-2 en ADC **no son ppm**, y los umbrales requieren calibración.

## Hardware y conexiones

| Elemento | Conexión ESP32 |
|---|---|
| OLED 128×64 SSD1306 (I²C 0x3C) | SDA GPIO21, SCL GPIO19, VCC 3V3, GND |
| Sensor MQ-2 | VCC 5V (VIN con USB), GND; AO a GPIO34 **mediante divisor de tensión** |
| Sensor DHT22 (módulo 3 pines) | + a 3V3, OUT a GPIO4, − a GND |
| Sensor HC-SR501 PIR | VCC a 5V, OUT a GPIO33, GND |
| LED verde + resistencia 220 Ω | GPIO23 |
| LED rojo + resistencia 220 Ω | GPIO22 |
| LED amarillo + resistencia 220 Ω | GPIO25 |
| Buzzer activo + etapa transistor | GPIO27, con resistencia de base y transistor adecuados |
| Botón integrado BOOT | GPIO0, sin cable extra |

**Divisor MQ-2 del montaje:** cuatro resistencias de 10 kΩ en serie entre AO y GND; el punto medio (después de dos resistencias) va a GPIO34. Con AO=5 V, ese esquema ofrece aproximadamente 2.5 V en GPIO34. Comprobar todas las filas de la protoboard antes de alimentar. No usar el AO de 5V directamente en el ESP32.

El MQ-2 necesita calentamiento y calibración, y el calefactor metálico se calienta al funcionar; evitar tocarlo. PIR y MQ-2 pueden sobrecargar una alimentación USB insuficiente. Los rieles 3.3V y 5V deben permanecer separados y los GND deben ser comunes.

## Estados e indicadores

Los estados ambientales y el movimiento se controlan **independientemente**:

| Situación | Verde | Rojo | Amarillo | Buzzer |
|---|---|---|---|---|
| Ambiente normal | Fijo | Apagado | Según movimiento | Silencio si no hay movimiento |
| Gas peligro | Apagado | Fijo | Según movimiento | Dos pitidos cortos por ciclo |
| Gas precaución | Apagado | Fijo | Según movimiento | Dos pitidos cortos por ciclo |
| Temperatura/humedad alta | Apagado | Fijo | Según movimiento | Dos pitidos cortos por ciclo |
| Movimiento PIR | Según ambiente | Según ambiente | Intermitente | Tres pitidos cortos por ciclo |
| Error DHT / calentamiento MQ-2 | Apagado | Intermitente | Según movimiento | Silencio, salvo movimiento |

**Prioridad sonora:** en operación normal, cualquier alerta ambiental (gas, temperatura o humedad) > movimiento > silencio. Durante DEMO de movimiento, si coincide una precaución ambiental no crítica, el buzzer alterna un ciclo ambiental completo (dos pitidos) y uno de movimiento (tres pitidos). Un peligro real de gas, temperatura o humedad conserva prioridad sonora inmediata. Todos los eventos ambientales usan dos pitidos por ciclo; movimiento usa tres. Un calentamiento normal o una falla DHT muestran aviso visual, sin considerarse por sí solos una alerta ambiental. Umbrales e intervalos se definen en `sketch/ResQConfig.h`; no están distribuidos como valores mágicos en el controlador.

El ESP32 evalúa las lecturas cada 2 s con los umbrales e histéresis de [ResQConfig.h](sketch/ResQConfig.h). La histéresis aplica un margen al salir del nivel de alerta para evitar cambios repetidos alrededor del umbral.

| Variable | Precaución | Peligro | Histéresis |
|---|---:|---:|---:|
| Gas MQ-2 | 1400 ADC | 2500 ADC | 120 ADC |
| Temperatura DHT22 | 40 °C | 50 °C | 1,5 °C |
| Humedad relativa DHT22 | 90 % | 95 % | 3 puntos porcentuales |

El PIR real se estabiliza durante 60 segundos. El MQ-2 tiene una espera inicial demostrativa de 120 segundos, insuficiente como validación de estabilidad/calibración comercial. Las mediciones del DHT22 se realizan cada 2 segundos. Los patrones de LED y buzzer no usan `delay()`.

## OLED y navegación durante alertas

Una pulsación breve de **BOOT** recorre las páginas:
1. **RESQ / Principal:** gas, temperatura, humedad, PIR y alerta vigente.
2. **RED / NUBE:** Wi-Fi, RSSI, estado ThingSpeak y segundos desde el último envío.
3. **DIAGNÓSTICO:** estado DHT22, PIR y MQ-2.

Al comenzar un episodio, la OLED puede abrir **ALERTA** una vez. Una pulsación corta vuelve a **Principal** y continúa el recorrido de tres páginas. La elección manual se conserva durante todo el episodio, incluso si se superponen alertas o hay un intervalo breve sin riesgo. El buzzer y los LEDs mantienen su comportamiento en cualquier página.

La OLED confirma el cierre tras seis segundos sin condiciones de alerta, comprobados con lecturas nuevas. La pantalla elegida se conserva. Si estás en **ALERTA**, verás `VERIFICANDO CIERRE` y luego `ALERTA FINALIZADA`. Tras un cierre estable, una alerta nueva puede volver a abrir la pantalla. Al arrancar, el monitor serie muestra `[OLED] Navegacion por episodio; cierre estable: 6000 ms`.

El doble BOOT abre o cierra el menú DEMO. Dentro del menú, un toque elige el escenario y una pulsación larga lo inicia. Durante una demo activa, puedes navegar con pulsaciones cortas y cancelarla con una larga o doble. La OLED conserva la etiqueta **DEMO**.

**Cuidado:** no mantener BOOT presionado mientras se reinicia el ESP32; GPIO0 participa en el modo de descarga del chip.

## Modo de demostración con BOOT

| Acción | Resultado |
|---|---|
| Una pulsación corta | Página siguiente; dentro del menú, escenario siguiente |
| Doble pulsación | Abre/cierra el menú DEMO |
| Pulsación larga (aprox. 1.6 s) en menú | Ejecuta el escenario seleccionado |
| Pulsación larga en ejecución | Cancela la demostración |

Escenarios: **GAS**, **TEMPERATURA**, **HUMEDAD**, **MOVIMIENTO**. Se inyectan valores de prueba desde `ResQConfig.h` al mismo motor de evaluación de sensores reales:
- GAS: 3000 ADC.
- TEMPERATURA: 52.0 °C.
- HUMEDAD: 97 %.
- MOVIMIENTO: activo.

La demostración permanece al menos 25 s desde su inicio. Luego termina cuando el cliente MQTT acepta el envío local o ThingSpeak responde HTTP 200 en modo HTTP. En cualquier caso termina al alcanzar 90 s y puede cancelarse manualmente. Una alerta concurrente no cancela el temporizador de DEMO. Al terminar se recuperan las mediciones reales. Los patrones son pulsados: el ciclo ambiental incluye 1 s de silencio y el de movimiento 450 ms. No se necesita liberar gas, aumentar calor real ni humedecer el DHT22.

Los escenarios conservan los seis campos y umbrales. El metadato `status` de ThingSpeak identifica las publicaciones de demostración como `DEMO` y las lecturas de sensores simulados como `SIMULATED`. La OLED conserva la etiqueta DEMO y el Monitor Serie registra el escenario en el campo DEMO= del mensaje [RESQ]. La alerta real de gas sigue visible. El importador actual lee los seis campos sin usar ese metadato. Haz las pruebas con valores sintéticos en un entorno aislado.

## Telemetría con ThingSpeak

El ESP32 publica por defecto al broker MQTT/TLS administrado por ThingSpeak. Cuando el importador del backend está habilitado y el canal está asociado con un dispositivo de la organización, ResQ consulta el feed mediante HTTPS, lo registra en MySQL y lo expone mediante la API REST de Monitoring para Angular.

| Parámetro | Valor |
|---|---|
| Broker TLS | `mqtt3.thingspeak.com:8883` |
| Protocolo | MQTT 3.1.1 |
| Topic | `channels/<TS_CHANNEL>/publish` |
| Entrega | QoS 0, `retain=false`, `cleanSession=true` |
| Certificado | DigiCert Global Root G2, validación del nombre del broker y de la vigencia con hora obtenida por NTP |

El cliente publica exclusivamente. El identificador del dispositivo MQTT, su usuario y su contraseña proceden de la exportación de ThingSpeak. Se debe usar un dispositivo que ya tenga permiso Publish sobre el canal. [Guía oficial de MQTT de ThingSpeak](https://www.mathworks.com/help/thingspeak/mqtt-basics.html) · [Publicación en el feed](https://www.mathworks.com/help/thingspeak/publishtoachannelfeed.html)

| Campo | Variable de ResQ | Unidad |
|---|---|---|
| `field1` | `GAS_ADC` | ADC bruto |
| `field2` | `TEMPERATURE_C` | C |
| `field3` | `WIFI_RSSI` | DBM |
| `field4` | `ALERT_FLAG` | BOOLEAN (0/1) |
| `field5` | `MOTION` | BOOLEAN (0/1) |
| `field6` | `HUMIDITY` | PERCENT |

MQTT envía los campos como pares separados por `&`. Usa el mismo canal y el mismo orden que HTTP. El importador y el heartbeat de ResQ continúan leyendo las entradas del canal por REST.

Se esperan al menos 20 segundos entre intentos. El PIR conserva el evento pendiente hasta que el cliente MQTT acepta el envío local o el canal responde HTTP 200. Una lectura inválida de temperatura o humedad omite la muestra. La red se procesa en una tarea separada para mantener disponibles el sensado, los controles y las alarmas durante pérdidas de conexión.

Con QoS 0, `Publish submitted` indica que el cliente aceptó el envío local. Confirma que se almacenó revisando el canal. El firmware reintenta la conexión con una pausa de 10 segundos tras cada intento y envía una captura nueva en el siguiente intervalo. No reenvía por HTTP una publicación MQTT de resultado incierto.

Para comprobar el recorrido completo, registra la hora y el escenario en el Monitor Serie, localiza la entrada en ThingSpeak y compara sus valores, unidades y marca temporal con Monitoring para el dispositivo asociado. El campo temporal y los seis valores permiten relacionar ambas evidencias. La vista pública del prototipo requiere habilitación independiente en el backend. El estado local y sus alarmas funcionan durante la pérdida de conectividad. El firmware no garantiza la recuperación de cada muestra que no llegó al canal.

Para probar escenarios sin pulsar BOOT, el Monitor Serie (115200, fin de línea New Line) acepta los comandos `DEMO=GAS`, `DEMO=TEMP`, `DEMO=HUM`, `DEMO=MOV` y `DEMO=OFF`. Las demostraciones también funcionan mediante el botón físico.

## Compilación y carga

1. Abre `sketch/sketch.ino` en Arduino IDE con los archivos `.h` y `.cpp` en la misma carpeta. Selecciona **DOIT ESP32 DEVKIT V1** (`esp32:esp32:esp32doit-devkit-v1`) y el puerto serie de la placa.
2. Versiones verificadas con Arduino CLI 1.6.0 y Arduino ESP32 Core 3.3.5. Instala PubSubClient 2.8, ThingSpeak 2.1.1, DHT sensor library 1.4.6, Adafruit Unified Sensor 1.1.15, Adafruit SSD1306 2.5.18, Adafruit GFX Library 2.0.0 y Adafruit BusIO 1.17.4. WiFi y WiFiClientSecure vienen con el Core.
3. Si no existe `sketch/secrets.h`, créalo copiando `sketch/secrets.example.h`. Completa la red Wi-Fi 2,4 GHz, `TS_CHANNEL`, `MQTT_CLIENT_ID`, `MQTT_USERNAME` y `MQTT_PASSWORD`. Mantén este archivo ignorado y la exportación TXT fuera del repositorio.
4. Con la placa conectada por USB, pulsa **Verificar** y luego **Subir** en Arduino IDE. Si usas Arduino CLI, ejecuta lo siguiente desde la raíz y sustituye `COMx` por el puerto detectado.

   ```powershell
   $build = Join-Path $env:LOCALAPPDATA "ResQ/firmware-build"
   arduino-cli board list
   arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir $build sketch
   arduino-cli upload --port COMx --fqbn esp32:esp32:esp32doit-devkit-v1 --input-dir $build sketch
   arduino-cli monitor --port COMx --config baudrate=115200
   ```

   El binario contiene las credenciales del dispositivo. Conserva la compilación en el directorio privado fuera del repositorio.

### Validación después de cargar

1. Usa el monitor serie a **115200 baudios**, con fin de línea **New Line**. Espera `[MQTT] Transport selected`, `[WiFi] Conectado`, `[MQTT] Connected to ThingSpeak` y `[MQTT] Publish submitted (QoS 0)`. El arranque puede requerir tiempo para asociar el Wi-Fi, sincronizar el reloj y estabilizar los sensores.
2. En ThingSpeak, abre el canal autorizado y comprueba que aparece una entrada nueva con fecha posterior al arranque y seis campos. Valida con sensores reales. El mensaje serie de QoS 0 por sí solo no confirma la entrada.
3. En ResQ, abre el dispositivo existente y consulta sus mediciones. Comprueba que la hora de la lectura coincide con la entrada nueva del canal. La conectividad se actualiza cuando el importador reconoce una publicación reciente.
4. Prueba una interrupción del Wi-Fi en condiciones controladas. El monitor debe informar de la pérdida y de la reconexión. Comprueba también que la OLED, los botones y las alarmas locales siguen respondiendo.

### Volver a HTTP

Añade `#define RESQ_USE_HTTP 1` y configura `TS_WRITE_KEY` en el archivo privado. Conserva el canal, vuelve a compilar y carga ese binario. El monitor mostrará `[HTTP] Transport selected` y `Write accepted (HTTP 200)` cuando corresponda. Este modo utiliza el publicador HTTP anterior, sin TLS. Para volver a MQTT, retira esa definición o ponla en `0` y carga una nueva compilación.

### Prueba C++ sin red

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I tests/fakes -I sketch tests/telemetry.cpp -o /tmp/resq-telemetry-test
/tmp/resq-telemetry-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I tests/fakes -I sketch tests/display.cpp sketch/ResQMonitorDevice.cpp -o /tmp/resq-display-test
/tmp/resq-display-test
```

La prueba verifica la codificación de los seis campos, la selección de transporte, los errores simulados de TLS y autenticación, y la reconexión. Los clientes simulados no abren sockets. La prueba de pantalla ejecuta el controlador con tiempo, GPIO, sensores y OLED simulados para verificar las páginas, los gestos de BOOT y las salidas durante las alertas.

### Comprobaciones por revisión del prototipo

- [ ] Compila en Arduino IDE sin errores.
- [ ] BOOT cambia de página con una alerta activa. Al terminar, la página elegida se conserva.
- [ ] LED amarillo y tres pitidos con PIR real; verde permanece según estado ambiental.
- [ ] Gas (solo DEMO): LED rojo fijo y dos pitidos.
- [ ] Temperatura y humedad (solo DEMO): LED rojo fijo y dos pitidos (igual que gas).
- [ ] Doble BOOT abre el menú, largo ejecuta demo; ninguna pulsación reinicia accidentalmente la placa.
- [ ] Se comprueba una entrada nueva en el canal con los seis campos.
- [ ] Los eventos cortos PIR aparecen en Field 5.
- [ ] Recuperación después de pérdida Wi-Fi sin perder alarmas locales.
- [ ] No se publica `secrets.h`, ni datos privados.

## Archivos relevantes

- `ResQConfig.h`: parámetros y umbrales editables.
- `DemoController.h`: escenarios y ciclo de prueba.
- `PushButton.h`: navegación con pulsaciones corta, doble y larga.
- `AlarmBuzzer.h`: patrones no bloqueantes.
- `OledStatusDisplay.h`: render y títulos de cada página.
- `ResQMonitorDevice.h/.cpp`: integración de sensores, estado, salidas y nube.
- `ThingSpeakPublisher.h`: tarea de publicación y selección de transporte.
- `ThingSpeakMqtt.h` y `ThingSpeakTelemetry.h`: sesión MQTT/TLS, topic y formato de telemetría.


## Diagnóstico de hotspot Wi-Fi (iPhone)

Si el Monitor Serie muestra `[TS] Sin WiFi, no se publica`, verificar que el SSID de `secrets.h` coincida con el nombre visible del hotspot; activar **Permitir a otros conectarse** y **Maximizar compatibilidad**; mantener el iPhone desbloqueado y visible en la pantalla Compartir Internet durante la asociación. Desactivar VPN/hotspot con limitaciones de operadores si corresponde. No compartir credenciales.

La conexión arranca sin bloquear el circuito. Si falla la asociación, el firmware puede reintentar cada 25 s. Si el enlace sigue activo y falta obtener IP, conserva la asociación para que continúe DHCP.

Para diagnosticar un fallo, captura 60 s desde el arranque a **115200 baudios**. Las líneas `STA_START`, `STA_CONNECTED`, `STA_GOT_IP`, `STA_LOST_IP` y `STA_DISCONNECTED` incluyen el tiempo en milisegundos desde el arranque. `STA_CONNECTED` indica asociación al punto de acceso y `STA_GOT_IP` confirma que se obtuvo IP. En `STA_DISCONNECTED`, el motivo `201` significa que el SDK no encontró el AP y `202` indica un fallo de autenticación Wi-Fi. Los códigos de motivo son distintos de los estados de `WiFi.status()`. Si ya se obtuvo IP y MQTT falla, revisa el siguiente mensaje de hora, TLS o autenticación MQTT.
