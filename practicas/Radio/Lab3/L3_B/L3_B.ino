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
  Serial.println(F("SPI OK | LAB3 B | 1 Mbps | PA_MIN"));
}
bool omitir=false;

void setup(){
  
  iniciar();
  radio.openWritingPipe(haciaA);
  radio.openReadingPipe(1,haciaB);
  radio.startListening();
  Serial.println(F("o omite una respuesta"));
}
void loop(){
  while(Serial.available()) if(Serial.read()=='o') omitir=true;
  if(!radio.available()) return;
  radio.read(p,sizeof p);
  if(p[0]!=3) return;
  if(omitir){
    omitir=false; Serial.print(F("OMITIDA seq=")); Serial.println(p[1]); return;
  }
  unsigned long msB=millis();
  memcpy(p+2,&msB,4);
  p[0]=13;
  delayMicroseconds(1500); // Margen para que A termine de pasar a escucha
  radio.stopListening();
  radio.write(p,sizeof p);
  radio.startListening();
  Serial.print(F("RX seq=")); Serial.print(p[1]);
  Serial.print(F(" respuesta enviada"));
  Serial.println();
}
