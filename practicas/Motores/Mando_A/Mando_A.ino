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
// Nano clasico. Joystick KY-023 de 5 V. SW a D2, VRx A0, VRy A1.
int leer(byte pin){
  analogRead(pin);
  long suma=0;
  for(byte i=0;i<8;i++) suma+=analogRead(pin);
  return suma/8;
}

int centro=512, inferior=1023, superior=0;
bool calibrado=false, suelto=false, pausa=false;
byte sec=0;
unsigned long previo=0;
void calibrar(){
  // Mientras calibra no hay paquetes. Mantener desconectada la potencia.
  calibrado=false; suelto=false; inferior=1023; superior=0;
  Serial.println(F("Suelta el joystick. Midiendo centro..."));
  delay(500);
  long suma=0; int a=1023,b=0;
  for(int i=0;i<80;i++){
    int v=leer(A1); suma+=v; a=min(a,v); b=max(b,v); delay(8);
  }
  centro=suma/80;
  if(b-a>35 || centro<400 || centro>620 || digitalRead(2)==LOW){
    Serial.print(F("Centro inestable o fuera de rango, o SW pulsado. Y="));
    Serial.println(centro);return;
  }
  Serial.println(F("6 segundos: mueve Y a ambos extremos varias veces"));
  unsigned long t=millis();
  while(millis()-t<6000){
    int v=leer(A1); inferior=min(inferior,v); superior=max(superior,v);delay(5);
  }
  Serial.print(F("min centro max: "));Serial.print(inferior);Serial.print(' ');
  Serial.print(centro);Serial.print(' ');Serial.println(superior);
  calibrado=(centro-inferior>=300 && superior-centro>=300);
  Serial.println(calibrado?F("OK. Centra y suelta SW."):F("Recorrido insuficiente. Revisa y repite c."));
}
int normalizar(int v){
  if(!calibrado || abs(v-centro)<=30) return 0;
  v=constrain(v,inferior,superior);
  if(v>centro) return map(v,centro+30,superior,0,100);
  return map(v,inferior,centro-30,-100,0);
}
void setup(){
  pinMode(2,INPUT_PULLUP);
  iniciar();radio.openWritingPipe(haciaB);radio.stopListening();
  Serial.println(F("c calibra Y, p pausa radio, r reanuda"));
}
void loop(){
  while(Serial.available()){
    char k=Serial.read();
    if(k=='c') calibrar();
    if(k=='p'){pausa=true;suelto=false;}
    if(k=='r'){pausa=false;suelto=false;}
  }
  if(pausa || millis()-previo<50) return;
  previo=millis();
  int v=leer(A1), y=normalizar(v);
  bool pulsado=digitalRead(2)==LOW;
  if(!pulsado) suelto=calibrado && y==0;
  p[0]=51;p[1]=++sec;p[2]=100+y;p[3]=calibrado;
  p[4]=pulsado;p[5]=suelto;p[6]=p[7]=0;
  bool ack=radio.write(p,sizeof p);
  if(sec%4==0){
    Serial.print(F("ADC="));Serial.print(v);Serial.print(F(" Y="));Serial.print(y);
    Serial.print(F(" SW_pulsado="));Serial.print(pulsado);
    Serial.print(calibrado?F(" CAL_OK"):F(" SIN_CAL"));
    Serial.println(ack?F(" ACK"):F(" SIN_ACK"));
  }
}
