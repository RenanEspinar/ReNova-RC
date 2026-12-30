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
 Serial.println(F("SPI OK | RF40 | 1 Mbps | Receptor_B"));
  rf.setDataRate(RF24_1MBPS); rf.setPALevel(RF24_PA_MIN);
 rf.setCRCLength(RF24_CRC_16); rf.setAutoAck(true);rf.setRetries(3,3);
 rf.enableDynamicPayloads();rf.enableAckPayload();
}
#include <util/atomic.h>
// D4 = PD4. Timer1 a 2 MHz. Cambiar a false solo si se confirma polaridad opuesta.
const bool positivo=true;
const uint16_t seguro[8]={1500,1500,1000,1500,1100,1100,1000,1100};
volatile uint16_t siguiente[8];
volatile byte vida=0; // Vigilancia independiente del bucle principal.
void nivel(bool marca){
 if(marca==positivo)PORTD|=_BV(PD4);else PORTD&=~_BV(PD4);
}
volatile uint16_t trama[8];
ISR(TIMER1_COMPA_vect){
 static uint16_t suma;
 static byte i=0;static bool inicio=true;
 uint16_t us;
 if(inicio){
  nivel(true);us=300;
  if(i==0){
   suma=0;
   for(byte j=0;j<8;j++)trama[j]=vida?siguiente[j]:seguro[j];
   if(vida)--vida;
  }
 }else{
  nivel(false);
  if(i<8){suma+=trama[i];us=trama[i++]-300;}
  else{us=22500-suma-300;i=0;} // Novena marca y pausa de sincronismo.
 }
 inicio=!inicio;OCR1A+=uint16_t(us*2U);
}
void ppm(){
 pinMode(4,OUTPUT);nivel(false);noInterrupts();
 TCCR1A=0;TCCR1B=0;TCNT1=0;OCR1A=2000;TIFR1=_BV(OCF1A);
 TIMSK1=_BV(OCIE1A);TCCR1B=_BV(CS11);interrupts();
}
uint32_t batT=0,ultimo=0;uint16_t mv=0;int8_t pct=-1;
bool activo=false,visto=false;byte sec=0,cuenta=0;
// USB recibe V15800,72 seguido de salto de linea. -1 significa porcentaje desconocido.
bool usbPuente=false;
void bateria(){
 static char linea[22];static byte i=0;
 while(Serial.available()){
  char a=Serial.read();
  if(a=='V')usbPuente=true;
  if(a=='\n'){
   linea[i]=0;unsigned int v;int p;
   if(sscanf(linea,"V%u,%d",&v,&p)==2 && v>=10000 && v<=17500 && p>=-1 && p<=100){
    mv=v;pct=p;batT=millis();
   }else mv=0;
   i=0;
  }else if(i<sizeof(linea)-1)linea[i++]=a;
 }
}
bool bloqueoCorte=false;
bool validoAux(const uint16_t *c){
 return (c[4]==1100||c[4]==1500||c[4]==1900) &&
 (c[5]==1100||c[5]==1900) && (c[6]==1000||c[6]==1500||c[6]==1900) &&
 (c[7]==1100||c[7]==1900);
}
void perder(){
 activo=false;cuenta=0;visto=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){vida=0;}
}
void setup(){
 Serial.begin(115200);ppm();iniciarRadio();rf.openReadingPipe(1,destino);rf.startListening();
}
void loop(){
 bateria();
 if(visto && millis()-ultimo>=200)perder();
 // Copiar los valores programados por Timer1 sin interrumpir una actualizacion.
 static uint32_t informe=0;
 if(!usbPuente && millis()-informe>=250){
  informe=millis();
  uint16_t copia[8];
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
   for(byte j=0;j<8;j++)copia[j]=trama[j];
  }
  Serial.print(!visto?F("SIN_RF "):bloqueoCorte?F("CORTE "):activo?F("BANCO "):F("CENTRAR "));
  Serial.print(F("D4 "));
  Serial.print(F("Roll="));Serial.print(copia[0]);Serial.print(' ');
  Serial.print(F("Pitch="));Serial.print(copia[1]);Serial.print(' ');
  Serial.print(F("Throttle="));Serial.print(copia[2]);Serial.print(' ');
  Serial.print(F("Yaw="));Serial.print(copia[3]);Serial.print(' ');
  Serial.print(F("CH5="));Serial.print(copia[4]);Serial.print(' ');
  Serial.print(F("CH6="));Serial.print(copia[5]);Serial.print(' ');
  Serial.print(F("CH7="));Serial.print(copia[6]);Serial.print(' ');
  Serial.print(F("CH8="));Serial.print(copia[7]);Serial.print(' ');

  Serial.println(F("us"));
 }
 byte pipe;
 if(!rf.available(&pipe))return;
 Mando m;
 if(rf.getDynamicPayloadSize()!=sizeof m){rf.flush_rx();perder();return;}
 rf.read(&m,sizeof m);
 if(m.id!=84||!validoAux(m.ch)||m.ch[3]<1250||m.ch[3]>1750){perder();return;}
 for(byte i=0;i<8;i++)if(m.ch[i]<1000||m.ch[i]>2000){perder();return;}
 if(visto && sec==m.seq)return;
 sec=m.seq;visto=true;ultimo=millis();
 // El corte tiene prioridad aun antes de habilitar los mandos.
 if(m.ch[6]==1900)bloqueoCorte=true;
 if(bloqueoCorte){
  activo=false;cuenta=0;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
   for(byte j=0;j<8;j++)siguiente[j]=seguro[j];
   siguiente[6]=1900;vida=9;
  }
  return;
 }
 if(!activo){
  bool reposo=m.ch[6]==1000 && m.ch[4]==1100 && m.ch[5]==1100 && m.ch[7]==1100 && m.ch[2]==1000 && m.ch[0]==1500 && m.ch[1]==1500 && m.ch[3]==1500;
  cuenta=reposo?cuenta+1:0;if(cuenta>=10)activo=true;
 }
 if(activo)ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
  for(byte i=0;i<8;i++)siguiente[i]=m.ch[i];
  vida=9; // Si se cuelga loop, vuelve al perfil de banco en menos de 226 ms.
 }
 Retorno r={0,-1,82,sec,byte(activo)};
 if(mv && millis()-batT<3000){r.mv=mv;r.pct=pct;}
 rf.writeAckPayload(pipe,&r,sizeof r); // Se devuelve en un ACK posterior.
}
