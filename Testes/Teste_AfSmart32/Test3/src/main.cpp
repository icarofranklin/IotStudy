#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int TOTAL_VAGAS = 4;

// Lógica de Shopping (Sensor no teto):
// Chão livre = ~200 cm (VAGA LIVRE)
// Carro estacionado = teto do carro fica a < 100 cm (VAGA OCUPADA)
const int LIMITE_OCUPACAO_CM = 100;

struct Vaga {
  int id;
  int trigPin;
  int echoPin;
  int ledGreen;
  int ledRed;
  bool ocupada;
  int distancia;
};

// ---------------------------------------------------------------
// MAPEAMENTO DE PINOS CORRIGIDO
// ---------------------------------------------------------------
// Alterações em relação à versão original:
//   • Vaga 2: echo movido de GPIO27 → GPIO34 (input-only, seguro)
//   • Vaga 4: echo movido de GPIO17 → GPIO35 (input-only, seguro)
//   • Vaga 4: green movido de GPIO2  → GPIO17  (GPIO2 é strapping pin)
//   • Vaga 4: red   movido de GPIO15 → GPIO27  (GPIO15 é strapping pin)
//
// Pinos EVITADOS como saída: GPIO0, GPIO2, GPIO12, GPIO15 (strapping)
// Pinos INPUT-ONLY (só echo): GPIO34, GPIO35, GPIO36, GPIO39
// ---------------------------------------------------------------
Vaga vagas[TOTAL_VAGAS] = {
  {1, 13, 12, 18, 19, false, 0},
  {2, 14, 34, 23, 25, false, 0},
  {3, 26, 33, 32,  4, false, 0},
  {4, 16, 35, 17, 27, false, 0}
};

int lerDistancia(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duracao = pulseIn(echoPin, HIGH, 30000);
  if (duracao == 0) return 999;
  return (duracao * 0.034) / 2;
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Parking");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(1000);
  lcd.clear();

  for (int i = 0; i < TOTAL_VAGAS; i++) {
    pinMode(vagas[i].trigPin, OUTPUT);
    pinMode(vagas[i].echoPin, INPUT);
    pinMode(vagas[i].ledGreen, OUTPUT);
    pinMode(vagas[i].ledRed, OUTPUT);

    digitalWrite(vagas[i].ledGreen, HIGH);
    digitalWrite(vagas[i].ledRed, LOW);
  }
}

void loop() {
  int totalOcupadas = 0;

  for (int i = 0; i < TOTAL_VAGAS; i++) {
    int d = lerDistancia(vagas[i].trigPin, vagas[i].echoPin);
    vagas[i].distancia = d;

    // Se o obstáculo estiver a menos de 100 cm, há um carro embaixo do sensor
    if (d > 0 && d <= LIMITE_OCUPACAO_CM) {
      vagas[i].ocupada = true;
      digitalWrite(vagas[i].ledRed, HIGH);
      digitalWrite(vagas[i].ledGreen, LOW);
      totalOcupadas++;
    } else {
      vagas[i].ocupada = false;
      digitalWrite(vagas[i].ledRed, LOW);
      digitalWrite(vagas[i].ledGreen, HIGH);
    }
    delay(20);
  }

  int totalLivres = TOTAL_VAGAS - totalOcupadas;

  // ---------------------------------------------------------------
  // ATUALIZAÇÃO DO LCD (máx. 16 colunas por linha)
  // ---------------------------------------------------------------
  // Linha 0: "L:2 O:2        " → 16 caracteres
  lcd.setCursor(0, 0);
  lcd.print("L:");
  lcd.print(totalLivres);
  lcd.print(" O:");
  lcd.print(totalOcupadas);
  lcd.print("        ");   // padding para apagar caracteres antigos

  // Linha 1: "[L][O][L][O]" → 12 caracteres
  lcd.setCursor(0, 1);
  for (int i = 0; i < TOTAL_VAGAS; i++) {
    lcd.print(vagas[i].ocupada ? "[O]" : "[L]");
  }
  lcd.print("    ");       // padding

  // ---------------------------------------------------------------
  // MONITOR SERIAL
  // ---------------------------------------------------------------
  Serial.println("=========================================");
  Serial.printf("TOTAL: %d | LIVRES: %d | OCUPADAS: %d\n",
                TOTAL_VAGAS, totalLivres, totalOcupadas);
  for (int i = 0; i < TOTAL_VAGAS; i++) {
    Serial.printf("Vaga %d -> Altura: %3d cm | %s\n",
                  vagas[i].id,
                  vagas[i].distancia,
                  vagas[i].ocupada ? "[ OCUPADA (Carro) ]" : "[ LIVRE (Chao) ]");
  }
  Serial.println("=========================================\n");

  delay(400);
}