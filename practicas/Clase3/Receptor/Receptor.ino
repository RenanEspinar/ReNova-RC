// Exclusivo Nano clasico ATmega328P, 16 MHz. Timer1 reservado para D9.
#include <SoftwareSerial.h>
SoftwareSerial enlace(10,11);
byte f[5],n=0;
unsigned long valido=0,ultimoByte=0;
bool activo=false;
void setup(){
  Serial.begin(115200);
  pinMode(LED_BUILTIN,OUTPUT);
  pinMode(9,OUTPUT);
  // PWM hardware a 50 Hz. Cada cuenta representa 0,5 us.
  TCCR1A=0; TCCR1B=0; TCNT1=0;
  ICR1=39999; OCR1A=3000;
  TCCR1A=_BV(COM1A1)|_BV(WGM11);
  TCCR1B=_BV(WGM13)|_BV(WGM12)|_BV(CS11);
  enlace.begin(9600);
  Serial.println("ESPERA 1500 us");
}
void loop(){
  while(enlace.available()){
    byte b=enlace.read();
    unsigned long ahora=millis();
    if(ahora-ultimoByte>15) n=0;
    ultimoByte=ahora;
    if(!n && b!=0xA5) continue;
    f[n++]=b;
    if(n<5) continue;
    n=0;
    if(f[2]>200 || f[3]>200 || f[4]!=byte(f[1]+f[2]+f[3])){
      Serial.println("DESCARTE"); continue;
    }
    valido=ahora; activo=true;
    digitalWrite(LED_BUILTIN,HIGH);
    int x=int(f[2])-100, y=int(f[3])-100;
    int pulso=1500+4*x;
    OCR1A=2*pulso;
    Serial.print("RX "); Serial.print(f[1]); Serial.print(" X=");
    Serial.print(x); Serial.print(" Y="); Serial.print(y);
    Serial.print(" us="); Serial.println(pulso);
  }
  if(activo && millis()-valido>=300){
    activo=false; digitalWrite(LED_BUILTIN,LOW);
    OCR1A=3000; Serial.println("FAILSAFE 1500 us");
  }
}
