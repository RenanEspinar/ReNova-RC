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
  Serial.println(F("SPI OK | LAB4 A | 1 Mbps | PA_MIN"));
}
// Joystick de 5 V en Nano clasico. SW libre.
byte eje(byte pin){
  int v=analogRead(pin);
  if(abs(v-512)<=25) return 100;
  return map(v,0,1023,0,200);
}

byte sec=0;
unsigned long anterior=0;
bool pausa=false;
unsigned int total=0, buenas=0;
void setup(){
  iniciar();
  radio.openWritingPipe(haciaB);
  radio.openReadingPipe(1,haciaA);
  radio.startListening();
  Serial.println(F("p pausa, r reanuda"));
}
void loop(){
  while(Serial.available()){
    char k=Serial.read();
    if(k=='p') pausa=true;
    if(k=='r') pausa=false;
  }
  if(pausa || millis()-anterior<50) return;
  anterior=millis();
  radio.stopListening();
  radio.flush_rx();
  memset(p,0,sizeof p);
  p[0]=4; p[1]=++sec;
  p[2]=eje(A0); p[3]=eje(A1);
  unsigned long inicio=micros();
  radio.write(p,sizeof p);
  radio.startListening();
  bool respondio=false;
  unsigned long dt=0;
  while(micros()-inicio<30000UL){
    if(!radio.available()) continue;
    radio.read(p,sizeof p);
    dt=micros()-inicio;
    if(dt<30000UL && p[0]==14 && p[1]==sec){ respondio=true; break; }
  }
  Serial.print(F("seq=")); Serial.print(sec);
  if(respondio){
    ++buenas;
    Serial.print(F(" RTT_us=")); Serial.print(dt);
    Serial.print(F(" X=")); Serial.print(p[2]);
    Serial.print(F(" Y=")); Serial.print(p[3]);
    Serial.print(F(" us=")); Serial.print(word(p[5],p[4]));
    Serial.print(p[6]?F(" ACTIVO"):F(" ESPERA_CENTRO"));
  } else Serial.print(F(" TIMEOUT"));
  Serial.println();
  if(++total==20){
    Serial.print(F("RESP/20=")); Serial.println(buenas);
    total=buenas=0;
  }
}
