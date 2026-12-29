#include <Arduino.h>
#include <Wire.h>

#define PCF_ADDR 0x27 // Define um apelido constante chamado PCF_ADDR para o endereço hexadecimal 0x27, para identificar um componente eletronico especifico na rede comunicação do circuito em especifico.

void escreverPCF(byte valor) {
  Wire.beginTransmission(PCF_ADDR);
  Wire.write(valor);
  Wire.endTransmission();
}

void setup(){
  Serial.begin(115200);
  delay(500);
  Wire.begin(21, 22);
  Serial.println("Teste 4 - Entendendo funcionamento dos reles de verdade.");
}

void loop() {
  
}