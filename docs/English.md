# ReNova-RC · Bench guide

Two classic Arduino Nano boards exchange eight control values over a single nRF24L01+ link. The receiver generates PPM on D4 and can return battery telemetry. This is a teaching project for [APM-ReNova](https://github.com/RenanEspinar/APM-ReNova).

**Bench only.** Remove propellers and disconnect ESCs and the flight battery. Use USB power and regulated 3.3 V for the radios. Keep the auxiliary contacts open. CH7 can trigger arming on some configurations. Loss of radio can leave valid PPM on D4. A radio command cannot guarantee a stop after link loss.

1. Check the [wiring](../esquemas/02_radio.svg). Install Arduino AVR Boards and RF24. Flash the matching [transmitter and receiver](../firmware/) to separate boards.
2. Center both sticks and open the serial monitors at 115200 baud. CENTRAR means the receiver is waiting for 10 accepted neutral packets. BANCO means the receiver is passing commands through.
3. Measure D4 on board B against local ground. Channel values are intervals between rising edges. The full frame is 22.5 ms. Disconnect the transmitter and observe the neutral fallback.
4. Compare the [classroom measurements](../datos/) with the [protocol guide](Mediciones.md). Run the host test with Python 3 and g++ using `python3 tests/auxiliares.py`.

Original code is GPL-3.0-only. Original teaching text and diagrams are CC BY-NC-SA 4.0. See the [Spanish guide](../README.md) for channel assignments and exercises.
