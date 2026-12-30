#include <Servo.h>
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
  Serial.println(F("SPI OK | LAB4 B | 1 Mbps | PA_MIN"));
}
Servo servo;
bool activo=false;
unsigned long ultimo=0;

void setup(){
  servo.attach(9); servo.writeMicroseconds(1500);
  iniciar();
  radio.openWritingPipe(haciaA);
  radio.openReadingPipe(1,haciaB);
  radio.startListening();
  Serial.println(F("ESPERA_CENTRO | 1500 us"));
}
void loop(){
  unsigned long ahora=millis();
  if(activo && ahora-ultimo>=300){
    activo=false;
    servo.writeMicroseconds(1500);
    Serial.print(F("FAILSAFE 1500 us dt_ms=")); Serial.println(ahora-ultimo);
  }
  if(!radio.available()) return;
  radio.read(p,sizeof p);
  if(p[0]!=4) return;
  if(p[2]>200 || p[3]>200) return;
  ultimo=millis();
  // Tras arrancar o perder enlace, exigir ambos ejes centrados
  if(!activo && p[2]==100 && p[3]==100) activo=true;
  int pulso=activo ? 1100+4*p[2] : 1500;
  servo.writeMicroseconds(pulso);
  p[4]=lowByte(pulso); p[5]=highByte(pulso); p[6]=activo;
  p[0]=14;
  delayMicroseconds(1500); // Margen para que A termine de pasar a escucha
  radio.stopListening();
  radio.write(p,sizeof p);
  radio.startListening();
  Serial.print(F("RX seq=")); Serial.print(p[1]);
  Serial.print(F(" X=")); Serial.print(p[2]); Serial.print(F(" Y=")); Serial.print(p[3]);
  Serial.print(F(" us=")); Serial.print(pulso);
  Serial.print(activo?F(" ACTIVO"):F(" ESPERA_CENTRO"));
  Serial.println();
}
