
/* ============================================================================
 * bebedouro_simples.ino — Bebedouro refrigerado para cães (versão simples)
 * Microcontroladores e Aplicações (IC/UFAL) · Projeto 2
 *
 * A cada ~1 s: lê a temperatura da água, calcula o PWM da Peltier e mostra
 * no LCD a temperatura atual, a desejada e a ação em curso.
 *
 * Ligações:
 *   D9  → 220 Ω → gate do MOSFET IRLZ44N (10 kΩ do gate ao GND)
 *   D7  → fio amarelo (dados) do DS18B20, com 4,7 kΩ para o 5 V
 *
 *   LCD 16x2 HD44780 (modo 4 bits, paralelo):
 *     1 Vss → GND        2 Vdd → 5 V        3 V0 → pino central do potenciômetro
 *     4 RS  → D12        5 RW  → GND        6 E  → D11
 *     7–10 D0–D3 → não conectados
 *     11 D4 → D5         12 D5 → D4         13 D6 → D3         14 D7 → D2
 *     15 A  → 5 V        16 K  → GND
 *
 * Bibliotecas: OneWire, DallasTemperature, LiquidCrystal (já vem na IDE)
 * ========================================================================== */

#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal.h>

// ===================== TEMPERATURA DESEJADA =================================
// >>> É AQUI que se escolhe a temperatura que a água deve atingir (em °C). <<<
float T_DESEJADA = 20.0;
// ============================================================================

// Ganhos do controlador (P + I):
//   KP: quanto o PWM sobe para cada 1 °C acima da desejada   [% por °C]
//   KI: quanto o PWM sobe a cada segundo por 1 °C de erro    [% por °C·s]
//       (KI = 0 deixa só o proporcional)
float KP = 25.0;    // 4 °C acima da desejada → PWM em 100 %
float KI = 0.04;    // corrige o erro que o proporcional sozinho deixa

// Faixa de leitura considerada plausível (fora dela → falha, Peltier desliga)
const float T_MIN_VALIDA = -5.0;
const float T_MAX_VALIDA = 60.0;

// Faixa em torno do alvo em que o LCD mostra "Mantendo" (°C)
const float FAIXA_MANTENDO = 1.0;

const int PINO_PWM    = 9;   // PWM → gate do MOSFET
const int PINO_SENSOR = 7;   // dados do DS18B20 (D0/D1 são da Serial; D2–D5, D11, D12 são do LCD)

//                RS  E   D4 D5 D6 D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

OneWire           fio(PINO_SENSOR);
DallasTemperature sensor(&fio);

float integral = 0;   // parte integral acumulada do controlador (%)

// Escreve um texto numa linha do LCD e completa com espaços até 16 colunas
// (evita usar lcd.clear(), que faz a tela piscar).
void escreveLinha(int linha, const char *texto) {
  lcd.setCursor(0, linha);
  int n = 0;
  while (texto[n] != '\0' && n < 16) {
    lcd.print(texto[n]);
    n++;
  }
  while (n < 16) {
    lcd.print(' ');
    n++;
  }
}

void setup() {
  pinMode(PINO_PWM, OUTPUT);
  analogWrite(PINO_PWM, 0);      // Peltier desligada ao ligar
  Serial.begin(9600);
  sensor.begin();

  lcd.begin(16, 2);
  escreveLinha(0, "Bebedouro");
  escreveLinha(1, "Iniciando...");
}

void loop() {
  // 1) Leitura da temperatura da água (leva ~750 ms)
  sensor.requestTemperatures();
  float T = sensor.getTempCByIndex(0);

  // Falha: sensor desconectado (-127), valor de reset do DS18B20 (85)
  // ou leitura fora da faixa plausível
  bool falha = (T == DEVICE_DISCONNECTED_C) || (T == 85.0) ||
               (T < T_MIN_VALIDA) || (T > T_MAX_VALIDA);

  // 2) Controle
  float pwm;                                // potência da Peltier, 0 a 100 %
  float erro = 0;
  if (falha) {
    pwm = 0;
    integral = 0;
  } else {
    erro = T - T_DESEJADA;                  // > 0: água mais quente que o desejado
    pwm = KP * erro + integral;
    if (pwm > 0 && pwm < 100) {
      integral = integral + KI * erro;      // só acumula fora da saturação
    }
    pwm = constrain(pwm, 0, 100);           // PWM só existe de 0 a 100 %
  }
  analogWrite(PINO_PWM, pwm * 255 / 100);   // 0–100 % → 0–255

  // 3) LCD
  //    Linha 0: "T:24.5 Alvo:17.0"
  //    Linha 1: "Resfriando  80%" / "Mantendo    45%" / "Desligado" / "FALHA SENSOR"
  char linha0[17];
  char linha1[17];
  char txtAlvo[6];
  dtostrf(T_DESEJADA, 4, 1, txtAlvo);       // Arduino não formata float com sprintf

  if (falha) {
    snprintf(linha0, sizeof(linha0), "T:--.- Alvo:%s", txtAlvo);
    snprintf(linha1, sizeof(linha1), "FALHA SENSOR");
  } else {
    char txtT[6];
    dtostrf(T, 4, 1, txtT);
    snprintf(linha0, sizeof(linha0), "T:%s Alvo:%s", txtT, txtAlvo);

    int pwmInt = (int)(pwm + 0.5);
    if (pwmInt == 0) {
      snprintf(linha1, sizeof(linha1), "Desligado");
    } else if (abs(erro) <= FAIXA_MANTENDO) {
      snprintf(linha1, sizeof(linha1), "Mantendo   %3d%%", pwmInt);
    } else {
      snprintf(linha1, sizeof(linha1), "Resfriando %3d%%", pwmInt);
    }
  }
  escreveLinha(0, linha0);
  escreveLinha(1, linha1);

  // 4) Registro pela serial (tempo em s, temperatura, PWM) para os gráficos
  Serial.print(millis() / 1000);
  Serial.print(',');
  Serial.print(T, 2);
  Serial.print(',');
  Serial.println(pwm, 1);

  delay(250);                               // ~750 ms da leitura + 250 ms ≈ 1 s
}