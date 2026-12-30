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
  Serial.println(F("SPI OK | LAB1 B | 1 Mbps | PA_MIN"));
}

bool primero=true;
byte anterior=0;
void setup(){
  iniciar();
  radio.openReadingPipe(1,haciaB);
  radio.startListening();
}
void loop(){
  while(radio.available()){
    radio.read(p,sizeof p);
    if(p[0]!=1 || memcmp(p+2,"Hola A",6)!=0) continue;
    Serial.print(F("RX seq=")); Serial.print(p[1]); Serial.print(' ');
    Serial.write(p+2,6);
    if(!primero && byte(p[1]-anterior)!=1) Serial.print(F(" SALTO"));
    anterior=p[1]; primero=false;
    Serial.println();
  }
}
