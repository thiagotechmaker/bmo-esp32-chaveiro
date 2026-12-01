#include "tela.h"
#include "config.h"

TFT_eSPI tft;
TFT_eSprite tela(&tft);

static uint16_t paleta[16];

static constexpr uint16_t rgb565(RGB c) {
  return ((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3);
}

bool telaInicia() {
  tft.init();
  tft.setRotation(ROTACAO);
  tft.invertDisplay(INVERTER_CORES);
  tft.fillScreen(TFT_BLACK);

  // Diagnóstico: a tela responde pelo MISO? 0x9C = ligada e respondendo.
  // 0x00 ou 0xFF = não respondeu (normal se o fio SDO da tela estiver desligado).
  Serial.printf("Tela: modo=0x%02X formato=0x%02X\n", tft.readcommand8(0x0A), tft.readcommand8(0x0C));

  // mesma ordem do enum Cor
  const RGB cores[] = {COR_FUNDO, COR_CONTORNO, COR_BOCA, COR_LINGUA, COR_DENTES,
                       COR_TEXTO, COR_BOCHECHA, COR_LAGRIMA, COR_ALERTA};
  const int n = sizeof(cores) / sizeof(cores[0]);
  for (int i = 0; i < 16; i++) paleta[i] = i < n ? rgb565(cores[i]) : TFT_BLACK;

  tela.setColorDepth(4);
  if (!tela.createSprite(LARGURA, ALTURA)) return false;
  tela.createPalette(paleta, 16);
  tela.fillSprite(C_FUNDO);
  return true;
}

void telaRevela(uint32_t duracao) {
  const int meio = ALTURA / 2;
  int feito = 0;                             // linhas já mostradas para cada lado do centro
  uint32_t inicio = millis();
  while (feito < meio) {
    float t = (millis() - inicio) / (float)duracao;
    if (t > 1) t = 1;
    int h = (int)((1 - (1 - t) * (1 - t)) * meio + 0.5f);
    if (h > feito) {                         // envia só as faixas novas, de cima e de baixo
      tela.pushSprite(0, meio - h, 0, meio - h, LARGURA, h - feito);
      tela.pushSprite(0, meio + feito, 0, meio + feito, LARGURA, h - feito);
      feito = h;
    }
    delay(4);
  }
}

void telaTitulo(const char* texto) {
  tela.fillRect(0, 0, LARGURA, TITULO_ALT, C_TEXTO);
  tela.setTextColor(C_DENTES);
  tela.setTextDatum(ML_DATUM);
  tela.drawString(texto, 12, TITULO_ALT / 2 + 1, 4);
  tela.setTextDatum(MC_DATUM);
  tela.drawString("X", LARGURA - 22, TITULO_ALT / 2 + 1, 4);
  tela.setTextDatum(TL_DATUM);
}

void telaBotao(int x, int y, int w, int h, const char* texto, bool ativo) {
  tela.fillRoundRect(x, y, w, h, 8, ativo ? C_BOCA : C_LINGUA);
  tela.drawRoundRect(x, y, w, h, 8, C_TEXTO);
  tela.setTextColor(ativo ? C_DENTES : C_TEXTO);
  tela.setTextDatum(MC_DATUM);
  tela.drawString(texto, x + w / 2, y + h / 2 + 1, 4);
  tela.setTextDatum(TL_DATUM);
}

bool telaToqueFechar(int x, int y) { return y < TITULO_ALT + 6 && x > LARGURA - 54; }

bool dentro(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}
