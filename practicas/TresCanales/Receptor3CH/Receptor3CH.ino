// Nano clásico | RC de tres canales | RF24 de TMRh20 | monitor a 115200 baudios
// Radio a 3,3 V regulados. Probar sin alimentación de motores y sin hélice.
#include <Servo.h> // Permite generar pulsos para un ESC compatible.
#include <SPI.h> // Habilita el bus SPI.
#include <RF24.h> // Carga el controlador de radio.
RF24 radio(7,8); // CE en D7, CSN en D8, MOSI en D11, MISO en D12 y reloj en D13.
const byte canal = 40; // Los tres canales lógicos comparten el canal RF 40.
const byte haciaB[6]="B0001", haciaA[6]="A0001"; // B escucha en B0001. A0001 queda sin uso.
byte p[8] = {}; // Reserva ocho bytes para el paquete recibido.

void iniciar() { // Configura el monitor y la radio.
  Serial.begin(115200); // Usa 115200 baudios.
  if (!radio.begin()) { // Comprueba que el módulo responde por SPI.
    Serial.println(F("FALLO SPI: revisar alimentacion y pines. Reiniciar.")); // Informa del fallo de conexión.
    while (true) {} // Mantiene el programa detenido hasta reiniciar.
  } // Fin del bloque.
  radio.setChannel(canal); // Sintoniza la misma frecuencia que A.
  radio.setDataRate(RF24_1MBPS); // Iguala la velocidad del emisor.
  radio.setPALevel(RF24_PA_MIN); // Usa potencia mínima para el banco.
  radio.setAutoAck(true); // Confirma automáticamente los paquetes recibidos.
  radio.setRetries(3,3); // Configura reintentos para una eventual transmisión.
  radio.setCRCLength(RF24_CRC_16); // Comprueba integridad con CRC de 16 bits.
  radio.setPayloadSize(sizeof p); // Espera paquetes fijos de ocho bytes.
  Serial.println(F("SPI OK | MOTORES | 1 Mbps | PA_MIN")); // Confirma el inicio local de la radio.
} // Fin de la función.

// MODO 0 = monitor, 1 = TB6612FNG, 2 = L298N, 3 = ESC RC unidireccional.
// Usar una sola etapa por ensayo. NO alimentar motores desde el Nano.
const byte MODO=0; // Cero solo calcula y muestra valores. Mantener durante el diagnóstico.
const byte PWM=5, I1=4, I2=6, STBY=3, SENAL=9; // D5 regula potencia, D4 y D6 sentido, D3 habilita TB6612 y D9 controla ESC.
const int PWM_TOPE=90; // Limita el PWM a 90 sobre 255.
// Ejemplo sin salida fisica. Para el ESC real verificar TODOS los valores.
const int PARO_US=1000, LIMITE_US=1150; // Ejemplo de pulsos en microsegundos pendiente de verificar con el ESC.
const bool ESC_VERIFICADO=false; // Bloquea el ESC hasta verificar modelo, protocolo y límites.
Servo esc; // Crea el generador de pulsos.
bool activo=false, listo=false, enlace=false; // Recuerda armado, permiso previo y estado del enlace.
unsigned long ultimo=0, informe=0; // Registra último paquete válido y última impresión.
int signo=0; // Recuerda la dirección de marcha desde el armado.
void parar(){ // Lleva la etapa seleccionada al estado de parada.
  activo=false; listo=false; signo=0; // Cancela el armado y olvida el sentido.
  if(MODO==1 || MODO==2){ // Aplica la parada al puente seleccionado.
    digitalWrite(STBY,LOW);analogWrite(PWM,0); // Inhibe el TB6612 y anula el PWM.
    digitalWrite(I1,LOW);digitalWrite(I2,LOW); // Desactiva ambas entradas de dirección.
  } // Fin del bloque.
  if(MODO==3 && esc.attached()) esc.writeMicroseconds(PARO_US); // Envía el pulso de paro solo si el ESC está conectado por software.
} // Fin de la función.
void setup(){ // Prepara el receptor al arrancar.
  pinMode(STBY,OUTPUT);pinMode(I1,OUTPUT);pinMode(I2,OUTPUT);pinMode(PWM,OUTPUT); // Configura las salidas del puente.
  parar(); // Arranca desarmado antes de iniciar la radio.
  iniciar(); // Configura el enlace.
  if(MODO==3){ // Entra aquí únicamente si se eligió el ESC.
    if(!ESC_VERIFICADO || PARO_US<900 || LIMITE_US>2000 || LIMITE_US<=PARO_US || LIMITE_US-PARO_US>200){ // Verifica permiso y límites básicos de los pulsos.
      Serial.println(F("ESC bloqueado. Verificar manual."));while(true){} // Detiene la ejecución si falta validación.
    } // Fin del bloque.
    esc.writeMicroseconds(PARO_US); // Precarga el pulso de paro.
    esc.attach(SENAL);esc.writeMicroseconds(PARO_US); // Asigna D9 y reafirma el paro.
  } // Fin del bloque.
  radio.openReadingPipe(1,haciaB);radio.startListening(); // Abre la tubería de recepción 1 en B0001 y escucha.
  Serial.print(F("MODO="));Serial.println(MODO); // Confirma el modo seleccionado.
} // Fin de la función.
void loop(){ // Supervisa el enlace y procesa órdenes.
  if(enlace && millis()-ultimo>=250){ // Detecta 250 ms sin paquete válido.
    parar();enlace=false;radio.flush_rx();Serial.println(F("CORTE 250 ms")); // Desarma, vacía la cola y anuncia el corte.
  } // Fin del bloque.
  if(!radio.available())return; // Si no hay datos, vuelve a comprobar el tiempo.
  radio.read(p,sizeof p); // Copia el paquete recibido al arreglo p.
  if(p[0]!=51 || p[2]>200 || p[3]!=1 || p[4]>1 || p[5]>1 || p[6]>200){ // Valida identificador, rangos, calibración y bits de control.
    parar();return; // Rechaza la trama incorrecta y detiene la salida.
  } // Fin del bloque.
  ultimo=millis();enlace=true; // Renueva el temporizador del enlace.
  int x=int(p[6])-100; // CH1 recupera X restando 100 al byte 6. Solo monitor y neutro.
  int y=int(p[2])-100; // CH2 recupera Y del byte 2. Este eje gobierna la potencia.
  bool pulsado=p[4]; // CH3 lee el botón del byte 4. Uno significa pulsado.
  if(!pulsado){ // Al soltar el botón se cancela la marcha.
    parar();listo=(x==0 && y==0 && p[5]==1); // Solo queda listo con X e Y en cero y permiso del emisor.
  } else if(!activo){ // Si acaba de pulsar, comprueba el armado.
    activo= listo && x==0 && y==0 && p[5]==1; // Exige permiso previo y ambos ejes aún en neutro.
    listo=false; // Consume el permiso para impedir un arranque tardío.
  } // Fin del bloque.
  int sentido=(y>0)-(y<0); // Obtiene −1, 0 o +1 según el signo de Y.
  if(activo && sentido && MODO!=3){ // Aplica la protección de inversión al puente y al simulador.
    if(signo && sentido!=signo) parar(); // Detiene el sistema si cambia directamente de sentido.
    else signo=sentido; // Recuerda el primer sentido hasta desarmar.
  } // Fin del bloque.
  int pwm=activo?map(abs(y),0,100,0,PWM_TOPE):0; // Escala la magnitud de Y a PWM limitado si está activo.
  int us=activo?map(max(y,0),0,100,PARO_US,LIMITE_US):PARO_US; // El ESC unidireccional solo acepta el tramo positivo de Y.
  if(MODO==1 || MODO==2){ // Escribe salidas únicamente para los modos de puente.
    if(!pwm){ // Comprueba si corresponde potencia cero.
      digitalWrite(STBY,LOW);analogWrite(PWM,0); // Anula la habilitación y la potencia.
      digitalWrite(I1,LOW);digitalWrite(I2,LOW); // Deja inactivas las entradas de dirección.
    }else{ // Con potencia positiva configura el puente.
      digitalWrite(I1,y>0); digitalWrite(I2,y<0); // Selecciona la polaridad según el signo de CH2.
      if(MODO==1)digitalWrite(STBY,HIGH); // Habilita el TB6612 cuando corresponde.
      analogWrite(PWM,pwm); // Aplica a D5 el ciclo de trabajo calculado.
    } // Fin del bloque.
  } // Fin del bloque.
  if(MODO==3)esc.writeMicroseconds(us); // Actualiza el pulso solo en modo ESC validado.
  if(millis()-informe>=200){ // Limita los informes a unos cinco por segundo mientras llegan paquetes.
    informe=millis(); // Guarda la hora de impresión.
    Serial.print(activo?F("ACTIVO"):listo?F("LISTO"):F("BLOQUEADO")); // Muestra el estado lógico, que en modo cero es simulado.
    Serial.print(F(" CH1="));Serial.print(x); // Imprime la posición horizontal.
    Serial.print(F(" CH2="));Serial.print(y); // Imprime la posición vertical.
    Serial.print(F(" CH3="));Serial.print(pulsado); // Imprime 1 si se mantiene pulsado SW.
    if(MODO!=3){ Serial.print(F(" PWM_firmado="));Serial.print(sentido*pwm); } // Muestra PWM con signo para indicar dirección.
    if(MODO==3 || MODO==0){ Serial.print(F(" ESC_us="));Serial.print(us); } // Muestra el pulso calculado en microsegundos.
    Serial.println(); // Termina la línea del monitor.
  } // Fin del bloque.
} // Fin de la función.
