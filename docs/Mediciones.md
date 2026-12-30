# De la palanca a la trama PPM

## Cómo leer el firmware

En A, setup espera 3 s y promedia 100 lecturas por eje para fijar el centro. El programa rechaza centros fuera de 200–820 cuentas. leer descarta la primera conversión tras cambiar de canal y promedia 8 muestras. muestrear aplica un filtro recursivo con redondeo entero. En forma aproximada, la nueva salida es 0,75 veces la anterior más 0,25 veces la lectura actual.

eje devuelve cero hasta ±60 cuentas inclusive. Fuera de esa zona descuenta 60 y escala cada lado según el recorrido disponible. La salida se limita a ±500. El eje vertical izquierdo usa solo la mitad positiva para el gas. Los rangos iniciales son estimaciones del banco original. El comando c mide extremos y pausa los envíos. Solo debe usarse con la propulsión desconectada.

[Datos de la sesión del joystick](../datos/joystick.csv). En la prueba anterior con zona de ±35, el ruido pico a pico de X pasó de 143 a 30 cuentas. La reducción relativa fue (143 − 30) / 143 ≈ 79 %. El registro contiene resúmenes de 2 ventanas. No permite calcular el espectro del ruido ni atribuir ese resultado a V4.

## Un canal de radio, 8 consignas

El emisor verifica los registros 39 y 40 y deja RF_CH en 40. Los 8 valores viajan juntos a 1 Mbit/s por la dirección AUX4B con CRC de 16 bits. En Nano AVR, los campos de 16 bits usan primero el byte menos significativo.

| Mensaje | Bytes desde 0 | Contenido |
|---|---|---|
| Mando | 0–15 | CH1 a CH8 en µs, 2 bytes por valor |
| Mando | 16 y 17 | Identificador 84 y secuencia de 8 bits |
| Retorno | 0–2 | Milivoltios en 2 bytes y porcentaje con signo, −1 si se desconoce |
| Retorno | 3–5 | Identificador 82, secuencia recibida y estado activo |

Los 18 bytes de mando requieren 144 µs de transmisión ideal de carga útil. Hay que sumar cabeceras, CRC, confirmación y posibles reintentos. A intenta actualizar cada 40 ms, unos 25 Hz. B prepara el retorno para una confirmación posterior. El eco puede ir atrasado. ACK25 mide confirmaciones sobre 25 intentos, no la latencia.

## Cómo interpretar el receptor

- **SIN_RF**. Comprueba que ambos Nano tengan la misma versión. SPI OK únicamente comprueba comunicación local con la radio.
- **CENTRAR**. B espera 10 mandos de reposo aceptados. En el [ejemplo de clase](../datos/centrar.csv), CH3, CH5 y CH7 diferían del reposo. Los registros de A y B son una comparación de la sesión, sin marcas de tiempo sincronizadas.
- **BANCO**. B copia los canales en una sección atómica. Timer1 los toma al inicio de trama. No se necesita otra transmisión por cada canal.
- **CORTE**. El corte se enclava y tiene prioridad sobre los mandos. Revisa [las condiciones de reinicio](../firmware/LEEME.txt). No confíes en una orden de radio si el enlace ya se perdió.

### Prueba con osciloscopio

Mide entre flancos ascendentes en D4 de B. La marca dura 300 µs y el intervalo entre marcas representa el canal. En reposo los 8 intervalos suman 9 800 µs. Restan 12 700 µs para la marca final y la pausa hasta completar 22 500 µs. La frecuencia de trama es aproximadamente 44,4 Hz. Una lectura automática de 648 Hz equivale a 1,54 ms entre flancos y puede corresponder a un canal.

Con el Nano B aislado de los actuadores, apaga A. Tras 200 ms sin paquetes válidos B pasa a espera y el generador sigue emitiendo el perfil de reposo. El cambio en D4 se observa al actualizar la trama. Anota por separado el último paquete, el cambio de estado y la primera trama de reposo.

## Retorno de batería

Instala pyserial y pymavlink en un entorno Python 3. Cierra el monitor del puerto de B. Ejecuta desde la raíz un solo programa a la vez.

- `python Telemetria/Simular_bateria.py` envía datos simulados a B, primero 15 720 mV y 68 %, después 14 300 mV sin porcentaje y por último un valor inválido. No requiere APM ni batería.
- `python Telemetria/puente.py` requiere 2 puertos USB distintos. Selecciona primero la APM y después B. Mission Planner se conecta por TCP local a 127.0.0.1, puerto 5760. El puente transporta MAVLink en ambos sentidos y copia datos de SYS_STATUS hacia B. Evita enviar órdenes o escribir parámetros durante la observación.

El intervalo de 10 000 a 17 500 mV es un filtro del ejemplo. No determina el estado seguro de una batería. B descarta datos de 3 s o más. SIN_BAT no equivale a 0 V. Nunca conectes una batería 4S directamente al Nano.

## Prueba reproducible

Ejecuta `python3 tests/auxiliares.py` con Python 3 y g++ en Linux. Extrae auxiliares y validoAux del código publicado y comprueba 1 024 máscaras de D0 a D9 con entradas simuladas. Algunas máscaras son equivalentes porque solo se usan 6 pines. Comprueba la validez de las salidas, la prioridad de CH7 y el enclavamiento. No mide el tiempo físico, los rebotes ni el alcance RF.

[Documentación RF24](https://rf24.readthedocs.io/en/latest/md_COMMON__ISSUES.html) · [Arduino Nano](https://docs.arduino.cc/hardware/nano/) · [Pérdida de radio en ArduCopter](https://ardupilot.org/copter/docs/radio-failsafe.html). Las versiones antiguas y derivadas pueden comportarse de otra manera.
