#include <SPI.h>
#include <RF24.h>
RF24 radio(7,8); // CE y CSN. D11 MOSI, D12 MISO, D13 SCK
const byte canal = 40; // Mismo canal en A y B. Otro equipo puede usar 45 o 50.
const byte haciaB[6]="B0001", haciaA[6]="A0001"; // Cambiar el sufijo por pareja
byte p[8] = {};

void iniciar() {
  Serial.begin(115200);
  if (!radio.begin()) {
    Serial.println(F("FALLO SPI: revisar alimentacion y pines. Reiniciar."));
    while (true) {}
  }
  radio.setChannel(canal);
  radio.setDataRate(RF24_1MBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.setAutoAck(false); // Solo cuentan los mensajes recibidos por el programa
  radio.setCRCLength(RF24_CRC_16);
  radio.setPayloadSize(sizeof p);
  Serial.println(F("SPI OK | LAB1 A | 1 Mbps | PA_MIN"));
}

byte sec = 0;
void setup(){
  iniciar();
  radio.openWritingPipe(haciaB);
  radio.stopListening();
}
void loop(){
  p[0]=1;
  p[1]=sec++;
  memcpy(p+2,"Hola A",6);
  radio.write(p,sizeof p); // Sin ACK. Esto no prueba la entrega.
  Serial.print(F("TX seq=")); Serial.print(p[1]); Serial.println(F(" Hola A"));
  delay(500);
}
