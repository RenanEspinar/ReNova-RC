// Nano clásico | RC de tres canales | RF24 de TMRh20 | monitor a 115200 baudios
// Radio a 3,3 V regulados. Probar sin alimentación de motores y sin hélice.
// Nano clasico. A0 VRx, A1 VRy, D2 SW a masa. RF24 de TMRh20.
// Arranca en local. Para pruebas con Potencia_B, dejar B en MODO=0.
// No sustituye la comprobacion electrica ni un corte fisico.
#include <SPI.h> // Activa el bus SPI del Nano.
#include <RF24.h> // Carga el controlador del nRF24L01.
RF24 radio(7,8); // CE usa D7 y CSN usa D8.
const byte haciaB[6]="B0001"; // Dirección de destino compartida con B.
const int maxPP=180; // Límite empírico pico a pico antes del filtro.
const int zonaMin=50, zonaMax=60; // La banda neutra admite de 50 a 60 cuentas por lado.
struct Eje { // Agrupa las mediciones de un eje.
  int raw, base, historial[5], filtrado, centro, minimo, maximo; // Guarda lectura, promedio, ventana, resultado y calibración.
  long q, suma; // Usa 32 bits para el filtro y la suma sin desbordar el entero de 16 bits.
  int bajo, alto, fmin, fmax, zona; // Guarda extremos en reposo antes y después del filtro y la zona neutra.
}; // Fin de la estructura.
Eje e[2]; // Reserva una estructura para X y otra para Y.
byte pos=0, sec=0; // Índice circular y contador de paquetes.
bool inicio=true, confiable=false, tx=false, suelto=false, radioOK=false; // Controla arranque, calibración, emisión, permiso previo y radio.
unsigned long muestra=0, reporte=0, envio=0; // Tiempos en milisegundos para tareas periódicas.
int mediana(const int *h){ // Calcula la mediana sin modificar el historial.
  int a[5]; // Reserva una copia local ordenada.
  for(int i=0;i<5;i++){ // Inserta cada muestra en la copia.
    int j=i; // Empieza en la primera posición libre.
    while(j>0 && a[j-1]>h[i]){a[j]=a[j-1]; --j;} // Desplaza los elementos mayores hacia la derecha.
    a[j]=h[i]; // Coloca la muestra en su posición.
  } // Fin del bloque.
  return a[2]; // Devuelve el tercero de cinco valores ordenados.
} // Fin de la función.
void leer(){ // Actualiza los dos filtros.
  for(byte i=0;i<2;i++){ // Procesa primero X y después Y.
    Eje &a=e[i]; // Trabaja sobre el eje original mediante referencia.
    byte pin=i?A1:A0; // Selecciona A0 para X o A1 para Y.
    analogRead(pin); // Descarta la primera conversión tras cambiar de entrada.
    a.raw=analogRead(pin); // Conserva la lectura instantánea para diagnóstico.
    int s=a.raw; // Inicia la suma con esa lectura.
    for(byte j=1;j<8;j++) s+=analogRead(pin); // Añade siete conversiones más.
    a.base=s/8; // Calcula la media entera de ocho lecturas.
    if(inicio){ // Inicializa el filtro con la primera media.
      for(byte j=0;j<5;j++) a.historial[j]=a.base; // Rellena la ventana para evitar ceros artificiales.
      a.q=256L*a.base; // Escala por 256 para conservar fracciones.
    } // Fin del bloque.
    a.historial[pos]=a.base; // Reemplaza la muestra más antigua.
    long objetivo=256L*mediana(a.historial); // Escala la mediana de las cinco medias.
    a.q+=(objetivo-a.q)/4; // Avanza un cuarto de la diferencia en cada actualización.
    a.filtrado=(a.q+128)/256; // Redondea al volver a cuentas del ADC.
  } // Fin del bloque.
  inicio=false; pos=(pos+1)%5; // Avanza una posición y vuelve a cero después de la cuarta.
} // Fin de la función.
// Solo se ajusta en la calibracion, nunca mientras se conduce.
int ajustarZona(int previa,int centro,int inferior,int superior){ // Calcula cuánto movimiento ignorar cerca del centro.
  int excursion=max(centro-inferior,superior-centro); // Busca la mayor desviación observada en reposo.
  int propuesta=max(previa,excursion+10); // Añade diez cuentas de margen sin reducir la zona anterior.
  return constrain(propuesta,zonaMin,zonaMax); // Limita la zona al intervalo configurado.
} // Fin de la función.
int ordenar(int v,int centro,int inf,int sup,int zona){ // Convierte cuentas del ADC a una orden de −100 a +100.
  if(abs(v-centro)<=zona)return 0; // Entrega cero dentro de la banda neutra.
  v=constrain(v,inf,sup); // Recorta valores fuera del recorrido medido.
  if(v>centro)return map(v,centro+zona+1,sup,1,100); // Escala el tramo positivo de 1 a 100.
  return -map(centro-zona-v,1,centro-zona-inf,1,100); // Escala el tramo negativo de −1 a −100.
} // Fin de la función.
void local(){ // Detiene la transmisión.
  tx=false; suelto=false; // Borra la autorización previa al dejar de enviar.
  if(radioOK)radio.powerDown(); // Pone el módulo inicializado en reposo.
} // Fin de la función.
bool reposo(bool primera){ // Mide estabilidad inicial o retorno al centro.
  bool ok=true; // Parte de una prueba válida hasta detectar un fallo.
  inicio=true; // Reinicia el historial al medir reposo.
  for(byte j=0;j<10;j++){leer();delay(3);} // Deja estabilizar el filtro durante diez ciclos.
  for(Eje &a:e){a.suma=0;a.bajo=a.fmin=1023;a.alto=a.fmax=0;} // Reinicia sumas y extremos de ambos ejes.
  for(int j=0;j<300;j++){ // Evalúa 300 muestras por eje.
    leer(); // Actualiza las lecturas.
    if(digitalRead(2)==LOW)ok=false; // Rechaza la prueba si SW está presionado.
    for(Eje &a:e){ // Acumula las estadísticas por separado.
      a.suma+=a.filtrado; // Suma los valores filtrados.
      a.bajo=min(a.bajo,a.base);a.alto=max(a.alto,a.base); // Actualiza los extremos de las medias de ocho lecturas.
      a.fmin=min(a.fmin,a.filtrado);a.fmax=max(a.fmax,a.filtrado); // Actualiza los extremos después del filtro.
    } // Fin del bloque.
    delay(3); // Espera 3 ms además del tiempo de conversión.
  } // Fin del bloque.
  for(byte i=0;i<2;i++){ // Revisa cada eje por separado.
    Eje &a=e[i]; int media=(a.suma+150)/300; // Redondea el promedio de las 300 muestras.
    if(primera){a.centro=media;a.zona=zonaMin;} // En la primera medición fija el centro y la zona inicial.
    a.zona=ajustarZona(a.zona,a.centro,a.fmin,a.fmax); // Amplía la zona según la dispersión.
    if(a.alto-a.bajo>maxPP) Serial.println(F("FALLO pp_antes > 180")); // Avisa si la señal previa al filtro supera el límite.
    if(a.fmax-a.fmin>40){Serial.println(F("FALLO pp_filtrado > 40"));ok=false;} // Rechaza más de 40 cuentas pico a pico tras filtrar.
    if(abs(media-a.centro)>20) Serial.println(F("AVISO: retorno desplazado")); // Avisa si el centro se desplazó más de 20 cuentas.
    if(a.alto-a.bajo>maxPP || abs(media-a.centro)>20 || media<240 || media>783 || // Evalúa ruido, deriva y margen disponible a ambos lados.
       a.fmin<a.centro-a.zona || a.fmax>a.centro+a.zona) ok=false; // También rechaza cualquier salida de la zona en reposo.
    Serial.print(i?F("Y "):F("X "));Serial.print(F("centro="));Serial.print(media); // Muestra el eje y su centro medido.
    Serial.print(F(" pp_antes="));Serial.print(a.alto-a.bajo); // Imprime la amplitud pico a pico previa al filtro.
    Serial.print(F(" pp_filtrado="));Serial.println(a.fmax-a.fmin); // Imprime la amplitud pico a pico final.
  } // Fin del bloque.
  return ok; // Devuelve el resultado conjunto.
} // Fin de la función.
void calibrar(){ // Inicia la calibración guiada.
  local(); confiable=false; // Silencia la radio e invalida el ajuste anterior.
  Serial.println(F("Suelta SW y la palanca. NO mover hasta AHORA.")); // Pide dejar los ejes libres.
  delay(1300); // Da 1,3 segundos para soltar la palanca.
  while(millis()<6000UL)delay(5); // Evita medir durante los primeros seis segundos del encendido.
  bool ok=reposo(true); // Registra el centro de referencia.
  Serial.println(F("AHORA: 8 segundos. Recorre ambos ejes, manten cada extremo medio segundo.")); // Indica cuándo recorrer los cuatro extremos.
  for(Eje &a:e){a.minimo=1023;a.maximo=0;} // Prepara la búsqueda de mínimos y máximos.
  unsigned long t=millis(); // Guarda el instante inicial del recorrido.
  while(millis()-t<8000){ // Mantiene abierta la medición durante ocho segundos.
    leer(); // Actualiza los dos ejes.
    for(Eje &a:e){a.minimo=min(a.minimo,a.filtrado);a.maximo=max(a.maximo,a.filtrado);} // Registra extremos filtrados de cada eje.
    delay(3); // Separa los ciclos de lectura.
  } // Fin del bloque.
  Serial.println(F("SUELTA TODO. Comprobando retorno al centro.")); // Solicita el retorno al centro.
  delay(1600); // Espera a que se estabilice la palanca.
  if(!reposo(false))ok=false; // Acumula un fallo si el retorno es inestable.
  for(byte i=0;i<2;i++){ // Comprueba los recorridos de X e Y.
    Eje &a=e[i]; // Selecciona los datos del eje.
    Serial.print(i?F("Y "):F("X "));Serial.print(a.minimo);Serial.print(' '); // Imprime nombre y mínimo.
    Serial.print(a.centro);Serial.print(' ');Serial.print(a.maximo);Serial.print(F(" zona=+/-"));Serial.println(a.zona); // Imprime centro, máximo y semiancho de la zona.
    if(a.centro-a.minimo<200 || a.maximo-a.centro<200)ok=false; // Exige al menos 200 cuentas por lado.
  } // Fin del bloque.
  confiable=ok; // Conserva el resultado hasta recalibrar o reiniciar.
  Serial.println(ok?F("CAL_OK | LOCAL. Espera 1 s en centro. t para prueba de radio con B MODO 0"):F("REVISAR | cmd local, TX bloqueado. Comprueba GND, VCC, SW y recorrido. Repite c.")); // Indica si se permite iniciar la radio.
} // Fin de la función.
bool neutro(){ // Verifica el neutro instantáneo.
  for(Eje &a:e)if(abs(a.base-a.centro)>150 || abs(a.filtrado-a.centro)>a.zona)return false; // Exige ambos ejes filtrados en zona y medias a 150 cuentas o menos.
  return true; // Confirma que ambos cumplen.
} // Fin de la función.
bool centroEstable=false; // Arranca sin autorización de neutro.
unsigned long desde=0; // Marca el inicio del intervalo estable.
void iniciarTX(){ // Prepara el enlace de salida.
  if(!confiable || !centroEstable || !neutro() || digitalRead(2)==LOW){Serial.println(F("Requiere CAL_OK, centro y SW suelto"));return;} // Exige calibración, centro estable y botón libre.
  local(); // Reinicia el permiso de movimiento.
  radioOK=radio.begin(); // Comprueba la comunicación SPI con el módulo.
  if(!radioOK){Serial.println(F("FALLO SPI"));return;} // Cancela el intento si falla la radio.
  radio.setChannel(40);radio.setDataRate(RF24_1MBPS);radio.setPALevel(RF24_PA_MIN); // Usa canal RF 40, 1 Mbps y potencia mínima.
  radio.setAutoAck(true);radio.setRetries(3,3);radio.setCRCLength(RF24_CRC_16); // Activa ACK, tres reintentos y CRC de 16 bits.
  radio.setPayloadSize(8);radio.openWritingPipe(haciaB);radio.stopListening(); // Configura ocho bytes, destino B y modo transmisor.
  tx=true;Serial.println(F("TX ACTIVO. s para volver a local.")); // Habilita el envío periódico.
} // Fin de la función.
void setup(){ // Configura el Nano una vez.
  pinMode(2,INPUT_PULLUP);Serial.begin(115200); // Activa la resistencia interna de D2 y abre el monitor.
  // Valores del banco como referencia de pantalla, no autorizan TX.
  e[0].centro=697; e[1].centro=700; // Usa los centros anteriores solo para visualizar.
  for(Eje &a:e){a.minimo=0;a.maximo=1023;a.zona=zonaMin;} // Adopta el rango completo hasta medirlo.
  Serial.println(F("RC 3CH | LOCAL | c calibra | t radio | s local | v resumen inmediato")); // Muestra las teclas de control.
} // Fin de la función.
void loop(){ // Ejecuta las tareas repetitivas.
  if(millis()-muestra<5)return; // Deja al menos 5 ms entre muestras.
  muestra=millis();leer(); // Actualiza el reloj y lee el joystick.
  if(!confiable || !neutro() || digitalRead(2)==LOW){ // Detecta cualquier condición que impide preparar el armado.
    desde=muestra;centroEstable=false; // Reinicia el tiempo estable.
  }else centroEstable=muestra-desde>=600; // Exige 600 ms continuos con palanca centrada y botón libre.
  bool ver=false; // Por defecto espera el próximo informe periódico.
  while(Serial.available()){ // Procesa los caracteres que llegaron por USB.
    char k=Serial.read(); // Lee una tecla.
    if(k=='c'){calibrar();desde=millis();centroEstable=false;return;} // Calibra y exige un nuevo intervalo de neutro.
    if(k=='s'){local();Serial.println(F("LOCAL"));return;} // Detiene los envíos y vuelve al monitor local.
    if(k=='t')iniciarTX(); // Intenta activar la transmisión.
    if(k=='v')ver=true; // Solicita un informe inmediato.
  } // Fin del bloque.
  bool pulsado=digitalRead(2)==LOW; // Convierte el nivel bajo de D2 en CH3 igual a uno.
  int orden[2]={0,0}; // Inicializa ambas órdenes en neutro.
  for(byte i=0;i<2;i++){ // Calcula cada canal analógico.
    Eje &a=e[i]; // Selecciona su calibración.
    if(a.centro-a.minimo>=200 && a.maximo-a.centro>=200) // Evita dividir por recorridos insuficientes.
      orden[i]=ordenar(a.filtrado,a.centro,a.minimo,a.maximo,a.zona); // Aplica zona muerta y escala independiente por lado.
  } // Fin del bloque.
  if(!pulsado)suelto=confiable && centroEstable; // Registra si había neutro estable antes de pulsar.
  else if(!tx)suelto=false; // Impide guardar permisos en modo local al pulsar.
  static bool ack=false; // Conserva el resultado del último envío.
  if(tx && millis()-envio>=50){ // Programa un paquete cada 50 ms, unos 20 Hz.
    envio=millis(); // Marca el instante del envío.
    byte paquete[8]={}; // Reserva ocho bytes en cero. El último queda libre.
    paquete[0]=51; // Identificador de formato compatible con Potencia_B.
    paquete[1]=++sec; // Incrementa la secuencia de 0 a 255 con retorno a cero.
    paquete[2]=100+orden[1]; // CH2 lleva Y desplazado a 0…200 para caber en un byte.
    paquete[3]=confiable; // Indica si la calibración pasó las pruebas.
    paquete[4]=pulsado; // CH3 vale 1 al pulsar y 0 al soltar.
    paquete[5]=suelto; // Informa si hubo neutro estable antes de pulsar.
    paquete[6]=100+orden[0]; // CH1 lleva X con el mismo desplazamiento de 100.
    ack=radio.write(paquete,8); // Envía los tres canales juntos y registra el ACK de radio.
  } // Fin del bloque.
  if(ver || millis()-reporte>=250){ // Actualiza la pantalla cada 250 ms o al pedirlo.
    reporte=millis(); // Guarda la hora del informe.
    for(byte i=0;i<2;i++){ // Muestra los dos canales analógicos.
      Serial.print(i?F(" Y="):F("X="));Serial.print(e[i].raw); // Imprime la lectura directa del eje.
      Serial.print(F(" fil="));Serial.print(e[i].filtrado); // Imprime la salida del filtro.
      Serial.print(i?F(" CH2="):F(" CH1=")); // Identifica CH1 como X y CH2 como Y.
      if(e[i].centro-e[i].minimo>=200 && e[i].maximo-e[i].centro>=200)Serial.print(orden[i]); // Muestra la orden cuando el recorrido es suficiente.
      else Serial.print(F("NA")); // Marca el valor como no disponible si falta recorrido.
    } // Fin del bloque.
    Serial.print(F(" CH3="));Serial.print(pulsado); // Muestra el botón con la misma polaridad que recibe B.
    if(!tx) Serial.println(confiable?F(" LOCAL CAL_OK"):F(" LOCAL SIN_VALIDAR")); // Distingue calibración local válida o pendiente.
    else Serial.println(ack?F(" ACK"):F(" SIN_ACK")); // Indica si hubo confirmación de radio, independiente del motor.
  } // Fin del bloque.
} // Fin de la función.
