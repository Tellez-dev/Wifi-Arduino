# Alerta de nivel bajo en un tanque de agua con ESP32, Wi-Fi y MQTT

Dos estaciones ESP32 simuladas en Wokwi se comunican por Wi-Fi mediante MQTT. El emisor lee un interruptor que representa el flotador de un tanque; el receptor enciende un LED rojo cuando el nivel es bajo y devuelve una confirmación. Así se distinguen tres hechos: conexión a la red, publicación del dato y recepción por otro equipo.

Trabajo del curso de Internet de las cosas, Politécnico Grancolombiano. Autor: Jhoan Sebastian Tellez Perez.

## Hardware probado

ESP32 en el simulador Wokwi (dos pestañas, una por estación). El montaje Arduino Uno + ESP8266 de la consigna **no se probó**.

## Estructura

| Carpeta | Contenido |
| --- | --- |
| `01_Emisor/` | `sketch.ino`, `diagram.json` y `libraries.txt` de la estación emisora |
| `02_Receptor/` | `sketch.ino`, `diagram.json` y `libraries.txt` de la estación receptora |
| `registros/` | Registros del monitor serie de ambas estaciones |
| `capturas/` | Capturas de pantalla de Wokwi |

## Conexiones

| Estación | Componente | Conexión |
| --- | --- | --- |
| Emisor | Interruptor (flotador) | Terminal central a GPIO 27; terminal 1 a GND; terminal 3 libre |
| Emisor | LED verde | GPIO 25, resistencia de 330 Ω, ánodo; cátodo a GND |
| Receptor | LED rojo | GPIO 26, resistencia de 330 Ω, ánodo; cátodo a GND |

Contacto a GND = `NIVEL_BAJO`; contacto libre = `NIVEL_NORMAL`.

## Comunicación

- Red Wi-Fi virtual: `Wokwi-GUEST`, abierta, canal 6.
- Intermediario: `broker.hivemq.com`, TCP 1883, MQTT (calidad de servicio 0).
- Tema de datos: `poligran/s7/<GRUPO>/nivel`
- Tema de confirmaciones: `poligran/s7/<GRUPO>/recibos`
- Mensaje: `identificador|secuencia|estado`, por ejemplo `TX-b879530a|2|NIVEL_BAJO`.
- El LED verde del emisor se enciende solo cuando regresa una confirmación idéntica al último evento enviado.

## Cómo ejecutarlo

1. Abre dos pestañas de Wokwi con ESP32.
2. En cada una, pega `sketch.ino`, `diagram.json` y `libraries.txt` de su carpeta (la biblioteca necesaria es PubSubClient).
3. Cambia `GRUPO` por un código propio, breve y sin espacios, **igual en las dos pestañas**.
4. Inicia primero el receptor y espera «Escuchando». Luego inicia el emisor y mueve el interruptor una vez, esperando la confirmación antes de moverlo de nuevo.

## Resultados observados

Sesión `TX-b879530a`, 12 eventos publicados:

- Secuencias 1, 2, 6 y 9 a 12: la misma cadena apareció en TX, RX, ACK y CONFIRMADO (7 de 12).
- Secuencias 3 a 5: el receptor las procesó y respondió, pero las confirmaciones llegaron tarde al emisor y se descartaron.
- Secuencia 8: el receptor registró RX y envió el ACK, pero el emisor mostró «Sin confirmacion a los 5 s».
- Se observaron reconexiones MQTT en ambas estaciones.

## Limitaciones

- Se usó ESP32 en Wokwi, no el montaje Uno + ESP8266.
- Red virtual e intermediario público: no se midió latencia ni pérdida de mensajes.
- Los registros de emisor y receptor provienen de capturas tomadas en momentos distintos.
- No se ejecutaron las pruebas con el receptor detenido y luego reiniciado.

## Enlaces

- Emisor en Wokwi: https://wokwi.com/projects/482895337928996865
- Receptor en Wokwi: _pendiente de agregar_
