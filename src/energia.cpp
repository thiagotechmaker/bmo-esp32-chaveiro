#include <Arduino.h>
#include "energia.h"
#include "config.h"

constexpr int CANAL_PWM = 0, FREQ_PWM = 5000;

static float brilhoAtual = 0;
static uint8_t brilhoAlvo = 0;
static int brilhoEscrito = -1;
static uint32_t ultimoT = 0, proxLeitura = 0;
static int bateria = -1;

static void escreveBrilho(int v) {
  if (PINO_BACKLIGHT < 0 || v == brilhoEscrito) return;
  brilhoEscrito = v;
  ledcWrite(CANAL_PWM, PWM_INVERTIDO ? 255 - v : v);
}

// Tensão da bateria -> porcentagem (curva típica de Li-ion 1S)
static int leBateria() {
  uint32_t soma = 0;
  for (int i = 0; i < 8; i++) soma += analogReadMilliVolts((uint8_t)PINO_BATERIA);
  int mv = (int)(soma / 8 * DIVISOR_BATERIA);
  static const int16_t TABELA[][2] = {
    {4200, 100}, {4100, 90}, {4000, 80}, {3900, 65}, {3800, 50},
    {3700, 35},  {3600, 20}, {3500, 10}, {3400, 5},  {3300, 0}};
  if (mv >= TABELA[0][0]) return 100;
  for (int i = 1; i < 10; i++) {
    if (mv >= TABELA[i][0]) {
      int v0 = TABELA[i][0], p0 = TABELA[i][1], v1 = TABELA[i - 1][0], p1 = TABELA[i - 1][1];
      return p0 + (mv - v0) * (p1 - p0) / (v1 - v0);
    }
  }
  return 0;
}

void energiaInicia() {
  if (PINO_BACKLIGHT >= 0) {
    ledcSetup(CANAL_PWM, FREQ_PWM, 8);
    ledcAttachPin((uint8_t)PINO_BACKLIGHT, CANAL_PWM);
    escreveBrilho(0);
  }
  if (PINO_BATERIA >= 0) {
    analogSetPinAttenuation((uint8_t)PINO_BATERIA, ADC_11db);
    bateria = leBateria();
    Serial.printf("Bateria: %d%%\n", bateria);
  }
  ultimoT = millis();
}

void energiaBrilho(uint8_t alvo, bool imediato) {
  brilhoAlvo = alvo;
  if (imediato) {
    brilhoAtual = alvo;
    escreveBrilho(alvo);
  }
}

void energiaAtualiza(uint32_t agora) {
  float dt = (int32_t)(agora - ultimoT) / 1000.0f;
  if (dt < 0) dt = 0;
  ultimoT = agora;
  if (brilhoAtual != brilhoAlvo) {                 // ~0,5 s de apagado a aceso
    float passo = 500 * dt;
    if (fabsf(brilhoAlvo - brilhoAtual) <= passo) brilhoAtual = brilhoAlvo;
    else brilhoAtual += brilhoAlvo > brilhoAtual ? passo : -passo;
    escreveBrilho(lroundf(brilhoAtual));
  }
  if (PINO_BATERIA >= 0 && (int32_t)(agora - proxLeitura) >= 0) {
    bateria = leBateria();
    proxLeitura = agora + 30000;
  }
}

int energiaBateria() { return bateria; }
