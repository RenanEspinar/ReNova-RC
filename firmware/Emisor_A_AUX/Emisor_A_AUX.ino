// Solo banco. Nano clasico 16 MHz. Sin ESC ni helices.
// RF24 de TMRh20. CE D7, CSN D8, MOSI D11, MISO D12, SCK D13.
#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
RF24 rf(7,8);
const byte destino[6]="AUX4B";
struct Mando {uint16_t ch[8]; byte id,seq;};
struct Retorno {uint16_t mv; int8_t pct; byte id,eco,estado;};
static_assert(sizeof(Mando)==18 && sizeof(Retorno)==6,"Solo Nano AVR");
void iniciarRadio(){
 if(!rf.begin()){Serial.println(F("FALLO SPI"));while(1){}}
 rf.setChannel(39);
 if(rf.getChannel()!=39){Serial.println(F("ERROR SPI 39"));while(1){}}
 rf.setChannel(40);
 if(rf.getChannel()!=40){Serial.println(F("ERROR SPI 40"));while(1){}}
 Serial.println(F("SPI OK | RF40 | 1 Mbps | Emisor_A"));
  rf.setDataRate(RF24_1MBPS); rf.setPALevel(RF24_PA_MIN);
 rf.setCRCLength(RF24_CRC_16); rf.setAutoAck(true);rf.setRetries(3,3);
 rf.enableDynamicPayloads();rf.enableAckPayload();
}
// Derecho A0/A1, izquierdo A2/A3. SW sin conectar.
// OLED opcional SSD1306 128x64 I2C 0x3C. Cambiar a 1 solo con pantalla compatible.
#define OLED 0
#if OLED
#include <Wire.h>
void cmd(byte x){Wire.beginTransmission(0x3C);Wire.write(0);Wire.write(x);Wire.endTransmission();}
void pantalla(){
 Wire.begin();Wire.setWireTimeout(5000,true);Wire.setClock(400000);
 const byte ini[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x80,0xa4,0xa6,0xaf};
 for(byte x:ini)cmd(x);
 for(byte row=0;row<8;row++){cmd(0xb0+row);cmd(0);cmd(16);
 for(byte j=0;j<8;j++){Wire.beginTransmission(60);Wire.write(64);for(byte k=0;k<16;k++)Wire.write(0);Wire.endTransmission();}}
}
void mostrar(uint16_t v){
 const byte glyph[13][5]={{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},{8,8,8,8,8},{0,96,96,0,0},{31,32,64,32,31}};
 byte a[]={byte(v/10000),byte(v/1000%10),11,byte(v/100%10),byte(v/10%10),12};
 for(byte row=0;row<2;row++){cmd(0xb3+row);cmd(12);cmd(17);
 for(byte g:a){Wire.beginTransmission(60);Wire.write(64);
 for(byte j=0;j<6;j++){uint16_t val=0;byte orig=j==5?0:glyph[(!v&&g<10)?10:g][j];
 for(byte k=0;k<7;k++)if(orig&(1<<k))val|=3U<<(2*k);
 Wire.write(byte(val>>(8*row)));Wire.write(byte(val>>(8*row)));}
 Wire.endTransmission();}}
}
#endif
Mando m={};Retorno r={};
const int signo[4]={1,1,1,1}; // Invierte el eje necesario cambiando 1 por -1.
int centro[4],f[4];
uint32_t t=0,logT=0,ecoT=0;
int leer(byte j){
 analogRead(A0+j);long s=0;
 for(byte i=0;i<8;i++)s+=analogRead(A0+j);
 return s/8;
}
// A0 roll, A1 pitch, A2 yaw, A3 throttle.
// Recorridos positivos estimados en cuentas ADC DESPUES de la zona muerta.
// Se infieren de las excursiones sobre reposo en Mission Planner y del centro anterior.
// El comando c permite sustituir estas estimaciones por mediciones de esta sesion.
int pos[4]={320,340,318,314},neg[4];
void muestrear(){
 for(byte j=0;j<4;j++)f[j]=(3L*f[j]+leer(j)+2)/4;
}
int eje(byte j){
 int d=f[j]-centro[j];
 if(abs(d)<=60)return 0;
 int rango=d>0?pos[j]:neg[j];
 long valor=(abs(d)-60)*500L/rango;
 return signo[j]*(d>0?1:-1)*min(500L,valor);
}
bool extremos(){
 // Sin transmitir durante la captura. B vuelve al perfil de banco.
 Serial.println(F("12 s: recorre ambos ejes de cada palanca. Manten cada extremo 1 s."));
 int lo[4],hi[4];
 for(byte j=0;j<4;j++)lo[j]=hi[j]=centro[j];
 uint32_t inicio=millis();
 while(millis()-inicio<12000UL){
  muestrear();
  for(byte j=0;j<4;j++){lo[j]=min(lo[j],f[j]);hi[j]=max(hi[j],f[j]);}
 }
 Serial.println(F("Suelta ambas palancas. Comprobando centro en 3 s."));
 inicio=millis();while(millis()-inicio<3000UL)muestrear();
 bool bien=true;
 for(byte j=0;j<4;j++){
  Serial.print(F("A"));Serial.print(j);Serial.print(' ');
  Serial.print(lo[j]);Serial.print(' ');Serial.print(centro[j]);Serial.print(' ');Serial.println(hi[j]);
  if(centro[j]-lo[j]<200 || hi[j]-centro[j]<200 || abs(f[j]-centro[j])>60)bien=false;
 }
 if(!bien){Serial.println(F("Repite c. Sin TX."));return false;}
 for(byte j=0;j<4;j++){
  pos[j]=hi[j]-centro[j]-65;neg[j]=centro[j]-lo[j]-65;
 }
 Serial.println(F("OK. Extremos activos hasta reiniciar."));return true;
}
// Contactos secos a GND. CH7: centro abierto inhibe, D2 solicita, D3 corta.
// CH5: abierto 1100, D5 1500, D6 1900. CH6 D9 y CH8 D4.
// D10 debe seguir como salida SS en AVR: usamos D4 para CH8.
bool corte=false;
void auxiliares(){
 static byte estable=0;
 if(digitalRead(3)==LOW)corte=true;
 bool pide=digitalRead(2)==LOW;
 if(!pide || corte)estable=0;
 else if(estable<3)estable++;
 m.ch[4]=digitalRead(6)==LOW?1900:digitalRead(5)==LOW?1500:1100;
 m.ch[5]=digitalRead(9)==LOW?1900:1100;
 m.ch[6]=corte?1900:estable>=3?1500:1000;
 m.ch[7]=digitalRead(4)==LOW?1900:1100;
 if(corte)m.ch[2]=1000;
}
void setup(){
 const byte pines[]={2,3,4,5,6,9};
 for(byte p:pines)pinMode(p,INPUT_PULLUP);
 Serial.begin(115200);
 #if OLED
 pantalla();
 #endif
 iniciarRadio();rf.openWritingPipe(destino);rf.stopListening();
 Serial.println(F("Suelta las dos palancas. Calibrando en 3 s"));delay(3000);
 long s[4]={};
 for(int i=0;i<100;i++){for(byte j=0;j<4;j++)s[j]+=leer(j);delay(5);}
 for(byte j=0;j<4;j++){
  centro[j]=f[j]=s[j]/100;Serial.print(F("Centro A"));Serial.print(j);Serial.print('=');Serial.println(centro[j]);
  if(centro[j]<200 || centro[j]>820){Serial.println(F("Centro fuera de rango. Revisar y reiniciar"));while(1){}}
 }
 for(byte j=0;j<4;j++)neg[j]=centro[j]-65;
 Serial.println(F("V4 AUX BANCO | c mide extremos opcionalmente | sin helices ni ESC"));
 m.id=84;
}
void loop(){
 static bool listo=true;
 if(Serial.available() && Serial.read()=='c')listo=extremos();
 if(!listo)return;
 muestrear();
 if(millis()-t<40)return;
 t=millis();m.seq++;
 m.ch[0]=1500+eje(0);m.ch[1]=1500+eje(1);
 int gas=eje(3);m.ch[2]=1000+2*max(0,gas); // Palanca con resorte. Solo mitad positiva.
 m.ch[3]=1500+eje(2)/2; // Yaw limitado para el banco.
 auxiliares();
 bool ok=rf.write(&m,sizeof m);
 static byte intentos=0,aciertos=0,porcentaje=255;
 intentos++; if(ok)aciertos++;
 if(intentos==25){porcentaje=4*aciertos;intentos=0;aciertos=0;}
 while(rf.available()){
  Retorno a;
  if(rf.getDynamicPayloadSize()!=sizeof a){rf.flush_rx();break;}
  rf.read(&a,sizeof a);
  if(a.id==82 && byte(m.seq-a.eco)<=5){r=a;ecoT=millis();}
 }
 if(millis()-logT>=250){
  logT=millis();bool fresco=r.id==82 && millis()-ecoT<500;
  Serial.print(ok?F("ACK "):F("SIN_ACK "));
  if(porcentaje<=100){Serial.print(F("ACK25="));Serial.print(porcentaje);Serial.print(F("% "));}
  Serial.print(!fresco?F("SIN_ECO "):r.estado?F("BANCO "):F("CENTRAR "));
  Serial.print(F("TX "));
  Serial.print(F("Roll="));Serial.print(m.ch[0]);Serial.print(' ');
  Serial.print(F("Pitch="));Serial.print(m.ch[1]);Serial.print(' ');
  Serial.print(F("Throttle="));Serial.print(m.ch[2]);Serial.print(' ');
  Serial.print(F("Yaw="));Serial.print(m.ch[3]);Serial.print(' ');
  Serial.print(F("CH5="));Serial.print(m.ch[4]);Serial.print(' ');
  Serial.print(F("CH6="));Serial.print(m.ch[5]);Serial.print(' ');
  Serial.print(F("CH7="));Serial.print(m.ch[6]);Serial.print(' ');
  Serial.print(F("CH8="));Serial.print(m.ch[7]);Serial.print(' ');
  Serial.print(F("us | "));
  uint16_t v=fresco?r.mv:0;
  if(v){
   Serial.print(v/1000.0,2);Serial.print(F(" V "));
   if(r.pct>=0){Serial.print(int(r.pct));Serial.print('%');}
   if(v<14400)Serial.print(F(" AVISO <14.4V"));
  }else Serial.print(F("SIN_BAT"));
  Serial.println();
  #if OLED
  mostrar(v);
  #endif
 }
}
