// Nano clasico ATmega328P a 16 MHz. Monitor USB a 115200.
#include <SoftwareSerial.h>
SoftwareSerial enlace(10,11);
const bool joystick = false; // true si VRx=A0 y VRy=A1
byte x=100,y=100,seq=0;
bool pausa=false, error=false;
unsigned long ultimo=0;
void setup(){
  Serial.begin(115200);
  enlace.begin(9600);
  enlace.stopListening();
  Serial.println("a d w s c | e: error | p: pausa | r: reinicio neutro");
}
void loop(){
  while(Serial.available()){
    switch(Serial.read()){
      case 'a': x=50; y=100; break;
      case 'd': x=150; y=100; break;
      case 'w': y=160; x=100; break;
      case 's': y=40; x=100; break;
      case 'c': x=y=100; break;
      case 'p': pausa=true; break;
      case 'r': pausa=false; error=false; x=y=100; break;
      case 'e': error=true; break;
    }
  }
  if(pausa || millis()-ultimo<50) return;
  ultimo=millis();
  if(joystick){
    x=map(analogRead(A0),0,1023,0,200);
    y=map(analogRead(A1),0,1023,0,200);
  }
  byte f[5]={0xA5,seq,x,y,byte(seq+x+y)};
  if(error){ f[4]^=1; error=false; Serial.println("Error inyectado"); }
  for(byte i=0;i<5;i++) enlace.write(f[i]);
  Serial.print("TX "); Serial.print(seq++); Serial.print(' ');
  Serial.print(int(x)-100); Serial.print(' '); Serial.println(int(y)-100);
}
