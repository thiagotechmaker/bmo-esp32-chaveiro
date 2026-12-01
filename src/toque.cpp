#include <Arduino.h>
#include <Preferences.h>
#include "toque.h"
#include "tela.h"
#include "config.h"

constexpr uint32_t SOLTAR_DEBOUNCE = 60;     // ms sem contato = soltou
constexpr uint16_t PRESSAO_MINIMA  = 350;    // mesma pressão mínima que a TFT_eSPI usa
constexpr uint32_t ESPERA_CALIBRAR = 20000;  // sem toque nesse tempo = touch ausente
constexpr int      REPETICOES_MAX  = 15;     // toques seguidos no mesmo pixel = leitura travada
const char* const  CHAVE_CAL       = "cal2"; // versão da calibração salva (mudar descarta uma ruim)

static bool disponivel = false;
static bool premido = false, consumido = false, emCarinho = false, ignorarProximo = false;
static uint32_t inicio = 0, ultimoContato = 0;
static int16_t inicioX = 0, inicioY = 0;
static int16_t ultimoX = -1, ultimoY = -1;
static int repeticoes = 0;

static bool tocando() { return tft.getTouchRawZ() > PRESSAO_MINIMA; }

static bool esperaToque(uint32_t ms) {
  uint32_t t = millis();
  while (millis() - t < ms) {
    if (tocando()) return true;
    delay(20);
  }
  return false;
}

static void esperaSoltar() {
  uint32_t t = millis();
  while (tocando() && millis() - t < 5000) delay(20);
  delay(200);
}

// Dedo de verdade sempre varia um pouco. Leitura travada (algo apertando a tela,
// fio solto, MISO disputado) repete exatamente o mesmo valor.
static bool leituraTravada() {
  if (!tocando()) return false;
  uint16_t x0, y0, x, y;
  tft.getTouchRaw(&x0, &y0);
  for (int i = 0; i < 15; i++) {
    delay(20);
    if (!tocando()) return false;
    tft.getTouchRaw(&x, &y);
    if (abs((int)x - x0) > 2 || abs((int)y - y0) > 2) return false;
  }
  return true;
}

static void avisoNaTela(const char* linha1, const char* linha2) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(linha1, LARGURA / 2, ALTURA / 2 - 12, 4);
  tft.drawString(linha2, LARGURA / 2, ALTURA / 2 + 18, 2);
  tft.setTextDatum(TL_DATUM);
}

static bool calibra(uint16_t* cal, Preferences& prefs) {
  avisoNaTela("Calibrar o touch", "Toque na tela com a ponta de uma caneta");
  if (!esperaToque(ESPERA_CALIBRAR)) {             // ninguém tocou: não trava aqui
    tft.fillScreen(TFT_BLACK);
    return false;
  }
  esperaSoltar();
  avisoNaTela("", "Toque nos cantos indicados");
  tft.calibrateTouch(cal, TFT_MAGENTA, TFT_BLACK, 15);
  prefs.putBytes(CHAVE_CAL, cal, 5 * sizeof(uint16_t));
  tft.fillScreen(TFT_BLACK);
  return true;
}

bool toqueInicia() {
  uint16_t rx, ry;
  tft.getTouchRaw(&rx, &ry);
  Serial.printf("Touch bruto ao ligar: z=%u x=%u y=%u (sem toque, z deve ser 0)\n", tft.getTouchRawZ(), rx, ry);
  if (leituraTravada()) {
    Serial.println("Touch travado (aperta sozinho sempre no mesmo ponto): seguindo sem touch.");
    Serial.println("Confira: nada apertando a tela, T_CS no GPIO 21, e teste desligar o SDO da tela.");
    avisoNaTela("Touch travado", "Confira os fios do touch (seguindo sem ele)");
    delay(3000);
    tft.fillScreen(TFT_BLACK);
    disponivel = false;
    return false;
  }

  Preferences prefs;
  prefs.begin("bmo", false);
  uint16_t cal[5];
  bool temCal = prefs.getBytes(CHAVE_CAL, cal, sizeof(cal)) == sizeof(cal);
  bool segurando = tocando();                      // segurar a tela ao ligar = recalibrar
  if (!temCal || segurando) {
    if (segurando) esperaSoltar();
    temCal = calibra(cal, prefs);
  }
  prefs.end();
  disponivel = temCal;
  if (disponivel) tft.setTouch(cal);
  Serial.println(disponivel ? "Touch pronto." : "Touch nao respondeu: seguindo sem touch.");
  return disponivel;
}

void toqueIgnoraAteSoltar() {
  if (premido) consumido = true;
  else ignorarProximo = true;
}

EventoToque toqueLe(uint32_t agora, EstadoToque& t) {
  if (!disponivel) return TOQUE_NADA;
  uint16_t x, y;
  if (tft.getTouch(&x, &y)) {
    ultimoContato = agora;
    t.premido = true;
    t.x = x;
    t.y = y;
    if (!premido) {
      premido = true;
      consumido = ignorarProximo;
      ignorarProximo = false;
      emCarinho = false;
      inicio = agora;
      inicioX = x;
      inicioY = y;
      repeticoes = (x == ultimoX && y == ultimoY) ? repeticoes + 1 : 0;
      ultimoX = x;
      ultimoY = y;
      if (repeticoes >= REPETICOES_MAX) {          // ninguém acerta o mesmo pixel tantas vezes
        Serial.println("Touch travado durante o uso: touch desligado ate reiniciar.");
        disponivel = false;
        premido = false;
        t.premido = false;
        return TOQUE_SOLTOU;
      }
      Serial.printf("toque x=%u y=%u\n", x, y);
      return TOQUE_COMECOU;
    }
    int dist = max(abs((int)x - inicioX), abs((int)y - inicioY));
    if (dist > DIST_CARINHO && (emCarinho || !consumido)) {
      consumido = emCarinho = true;
      inicioX = x;                                 // conta de novo a partir daqui
      inicioY = y;
      return TOQUE_CARINHO;
    }
    if (!consumido && agora - inicio > TEMPO_TOQUE_LONGO) {
      consumido = true;
      return TOQUE_LONGO;
    }
    return TOQUE_NADA;
  }

  if (premido && agora - ultimoContato > SOLTAR_DEBOUNCE) {
    premido = false;
    t.premido = false;
    return consumido ? TOQUE_SOLTOU : TOQUE_CURTO;
  }
  return TOQUE_NADA;
}
