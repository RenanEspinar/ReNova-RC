# ReNova-RC

Banco de radiocontrol de **8 canales** con 2 Arduino Nano clásicos, 2 radios nRF24L01+ y salida PPM para estudiar la entrada RC de [APM-ReNova](https://github.com/RenanEspinar/APM-ReNova).

[English overview](docs/English.md) · [Protocolo y mediciones](docs/Mediciones.md) · [Laboratorios](practicas/) · [Simuladores](simuladores/)

> **Solo para banco.** Retira las hélices, desconecta los ESC y la batería 4S. Trabaja por USB, sin propulsión. Si pierde la radio, B puede seguir produciendo PPM válido. El autopiloto podría ignorar la pérdida. CH7 puede armar realmente según la configuración. Un interruptor que depende de la misma radio no garantiza el corte.

## ¿Por qué puede haber 100 % de ACK y ninguna barra en movimiento?

En una prueba A pedía 2 000 µs de gas, pero B entregaba 1 000 µs. La radio confirmaba los paquetes mientras el programa esperaba que los 8 mandos estuvieran en reposo. El [registro de la sesión](datos/centrar.csv) permite localizar las 3 diferencias. Este proyecto permite observar cada etapa por separado.

```mermaid
flowchart LR
  J[2 joysticks y AUX] --> A[Nano A]
  A -->|SPI| T[Radio A]
  T -->|18 bytes| R[Radio B]
  R -->|SPI| B[Nano B]
  B -->|D4 PPM| P[APM]
  R -. ACK con retorno .-> T
```

## Primera prueba en banco

1. Instala Arduino IDE, el núcleo Arduino AVR Boards y RF24 de TMRh20. Se usó RF24 1.6.2. Los ejercicios con servos también requieren Servo. Selecciona Nano clásico ATmega328P, 16 MHz.
2. Con las placas desconectadas revisa los [esquemas de alimentación](esquemas/03_alimentacion.svg) y [radio](esquemas/02_radio.svg). En ambos Nano conecta CE a D7, CSN a D8, MOSI a D11, MISO a D12 y SCK a D13. Usa 3,3 V regulados para el módulo desnudo, nunca 5 V. Asegura capacidad para los picos de corriente de la variante PA/LNA y tierra común local.
3. Carga [Emisor A](firmware/Emisor_A_AUX/Emisor_A_AUX.ino) y [Receptor B](firmware/Receptor_B_AUX/Receptor_B_AUX.ino) en placas distintas. Abre ambos monitores a 115 200 baudios. Desconecta cualquier receptor comercial antes de conectar B.
4. Deja abiertos los auxiliares y centra las palancas con resorte. Espera a que B indique **BANCO**. Si aparece **CENTRAR**, compara los 8 valores con la tabla. Consulta las [instrucciones de V4](firmware/LEEME.txt) antes de mover auxiliares.
5. Mide D4 de B respecto de GND. Para ver las barras, revisa el [esquema PPM](esquemas/05_ppm.svg) y la configuración de entrada de tu placa. Observa Radio Calibration sin guardar cambios. No conectes D4 de A con D4 de B.

| Canal | Entrada en A | Reposo (µs) | Función |
|---|---|---:|---|
| 1 | A0 | 1500 | Roll |
| 2 | A1 | 1500 | Pitch |
| 3 | A3 | 1000 | Gas, solo mitad positiva |
| 4 | A2 | 1500 | Yaw limitado a 1250–1750 µs |
| 5 | D5 y D6 | 1100 | Selector |
| 6 | D9 | 1100 | Auxiliar |
| 7 | D2 y D3 | 1000 | Mantener abiertos durante la prueba |
| 8 | D4 | 1100 | Auxiliar |

[Joysticks](esquemas/04_joysticks.svg) · [Contactos a GND](esquemas/06_aux.svg) · [Telemetría](esquemas/07_telemetria.svg) · [Actuadores de la práctica anterior](esquemas/01_actuadores.svg)

## Prácticas independientes

Cada carpeta usa su propio protocolo. Carga siempre la pareja de la misma práctica. Los pines de las prácticas iniciales cambian respecto de V4.

| Carpeta | Qué observar |
|---|---|
| [UART](practicas/Clase3/) | Con 2 Nano, cruza D11 de cada emisor local hacia D10 del otro y comparte GND. Verifica primero las declaraciones de SoftwareSerial. |
| [Radio](practicas/Radio/) | Lab1 envía A → B. Lab2 invierte los papeles. Lab3 mide ida y vuelta. Lab4 transmite el joystick. |
| [Motores](practicas/Motores/) | Empieza con Diagnostico_A. Compara las señales del puente H y del ESC mediante instrumentos, sin potencia. |
| [Tres canales](practicas/TresCanales/) | Compara lo que calcula A con la interpretación de B. |
| [V4](firmware/) | Sigue una consigna desde el ADC hasta la separación entre marcas PPM. |

Descarga el repositorio y abre [Simulador3CH.html](simuladores/Simulador3CH.html) o [Motores.html](simuladores/Motores.html) en el navegador. Son modelos educativos de etapas anteriores. Sus tiempos de corte no describen V4.

## Autoría y uso

RENAN ANDRES ESPINAR SAAVEDRA · Bolivia. Código propio, incluidos simuladores, bajo [GPL-3.0-only](LICENSE). Textos didácticos propios y diagramas bajo [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/). Las bibliotecas y proyectos enlazados conservan sus propias licencias.
