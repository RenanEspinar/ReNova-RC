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
  radio.setAutoAck(true);
  radio.setRetries(3,3);
  radio.setCRCLength(RF24_CRC_16);
  radio.setPayloadSize(sizeof p);
  Serial.println(F("SPI OK | MOTORES | 1 Mbps | PA_MIN"));
}

// MODO 0 = monitor, 1 = TB6612FNG, 2 = L298N, 3 = ESC RC unidireccional.
// Usar una sola etapa por ensayo. NO alimentar motores desde el Nano.
const byte MODO=0;
const byte PWM=5, I1=4, I2=6, STBY=3, SENAL=9;
const int PWM_TOPE=90; // sobre 255
// Ejemplo sin salida fisica. Para el ESC real verificar TODOS los valores.
const int PARO_US=1000, LIMITE_US=1150;
const bool ESC_VERIFICADO=false;
Servo esc;
bool activo=false, listo=false, enlace=false;
unsigned long ultimo=0, informe=0;
int signo=0;
void parar(){
  activo=false; listo=false; signo=0;
  if(MODO==1 || MODO==2){
    digitalWrite(STBY,LOW);analogWrite(PWM,0);
    digitalWrite(I1,LOW);digitalWrite(I2,LOW);
  }
  if(MODO==3 && esc.attached()) esc.writeMicroseconds(PARO_US);
}
void setup(){
  pinMode(STBY,OUTPUT);pinMode(I1,OUTPUT);pinMode(I2,OUTPUT);pinMode(PWM,OUTPUT);
  parar();
  iniciar();
  if(MODO==3){
    if(!ESC_VERIFICADO || PARO_US<900 || LIMITE_US>2000 || LIMITE_US<=PARO_US || LIMITE_US-PARO_US>200){
      Serial.println(F("ESC bloqueado. Verificar manual."));while(true){}
    }
    esc.writeMicroseconds(PARO_US); // precargar antes de habilitar los pulsos
    esc.attach(SENAL);esc.writeMicroseconds(PARO_US);
  }
  radio.openReadingPipe(1,haciaB);radio.startListening();
  Serial.print(F("MODO="));Serial.println(MODO);
}
void loop(){
  if(enlace && millis()-ultimo>=250){
    parar();enlace=false;radio.flush_rx();Serial.println(F("CORTE 250 ms"));
  }
  if(!radio.available())return;
  radio.read(p,sizeof p);
  if(p[0]!=51 || p[2]>200 || p[3]!=1 || p[4]>1 || p[5]>1){
    parar();return;
  }
  ultimo=millis();enlace=true;
  int y=int(p[2])-100;
  bool pulsado=p[4];
  if(!pulsado){
    parar();listo=(y==0 && p[5]==1);
  } else if(!activo){
    activo= listo && y==0 && p[5]==1;
    listo=false;
  }
  int sentido=(y>0)-(y<0);
  if(activo && sentido && MODO!=3){
    if(signo && sentido!=signo) parar();
    else signo=sentido;
  }
  int pwm=activo?map(abs(y),0,100,0,PWM_TOPE):0;
  int us=activo?map(max(y,0),0,100,PARO_US,LIMITE_US):PARO_US;
  if(MODO==1 || MODO==2){
    if(!pwm){
      digitalWrite(STBY,LOW);analogWrite(PWM,0);
      digitalWrite(I1,LOW);digitalWrite(I2,LOW);
    }else{
      digitalWrite(I1,y>0); digitalWrite(I2,y<0);
      if(MODO==1)digitalWrite(STBY,HIGH);
      analogWrite(PWM,pwm);
    }
  }
  if(MODO==3)esc.writeMicroseconds(us);
  if(millis()-informe>=200){
    informe=millis();
    Serial.print(activo?F("ACTIVO"):listo?F("LISTO"):F("BLOQUEADO"));
    Serial.print(F(" Y="));Serial.print(y);
    if(MODO!=3){ Serial.print(F(" PWM_firmado="));Serial.print(sentido*pwm); }
    if(MODO==3 || MODO==0){ Serial.print(F(" ESC_us="));Serial.print(us); }
    Serial.println();
  }
}
