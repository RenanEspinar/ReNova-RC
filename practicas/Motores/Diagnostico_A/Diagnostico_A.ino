// Nano clasico. Joystick KY-023 de 5 V. SW a D2, VRx A0, VRy A1.
int leer(byte pin){
  analogRead(pin);
  long suma=0;
  for(byte i=0;i<8;i++) suma+=analogRead(pin);
  return suma/8;
}
void setup(){
  Serial.begin(115200);
  pinMode(2,INPUT_PULLUP);
}
void loop(){
  int x=leer(A0),y=leer(A1);
  Serial.print(F("X=")); Serial.print(x);
  Serial.print(F(" Y=")); Serial.print(y);
  Serial.print(F(" SW=")); Serial.print(digitalRead(2));
  Serial.println(abs(x-512)<=25 && abs(y-512)<=25 ? F(" CENTRO_ANTERIOR") : F(" FUERA_ANTERIOR"));
  delay(150);
}
