#include <Arduino.h>
#include "menu.h"
#include "tela.h"
#include "ajustes.h"

// ---------- Menu principal ----------
constexpr int ITEM_X = 8, ITEM_L = LARGURA - 16, ITEM_Y0 = TITULO_ALT + 4, ITEM_A = 36, ITEM_PASSO = 40;
static const ItemMenu ITENS[] = {ITEM_ALEATORIO, ITEM_FIXO, ITEM_RELOGIO, ITEM_GALERIA, ITEM_DATA_HORA};
static const char* const ROTULOS[] = {"Rostos aleatorios", "Rosto fixo", "Relogio", "Fotos e QR code", "Data e hora"};
constexpr int NUM_ITENS = sizeof(ITENS) / sizeof(ITENS[0]);

void menuDesenha() {
  tela.fillSprite(C_FUNDO);
  telaTitulo("Menu");
  for (int i = 0; i < NUM_ITENS; i++) {
    const int y = ITEM_Y0 + i * ITEM_PASSO;
    const bool ativo = (ITENS[i] == ITEM_ALEATORIO && !ajustes.fixo) || (ITENS[i] == ITEM_FIXO && ajustes.fixo);
    telaBotao(ITEM_X, y, ITEM_L, ITEM_A, ROTULOS[i], ativo);
    if (ITENS[i] == ITEM_FIXO && ajustes.fixo) {   // nome do rosto escolhido, pequeno à direita
      tela.setTextColor(C_DENTES);
      tela.setTextDatum(MR_DATUM);
      tela.drawString(rostoNome(ajustes.rosto), ITEM_X + ITEM_L - 10, y + ITEM_A / 2, 2);
      tela.setTextDatum(TL_DATUM);
    }
  }
}

ItemMenu menuItemEm(int x, int y) {
  if (telaToqueFechar(x, y)) return ITEM_FECHAR;
  for (int i = 0; i < NUM_ITENS; i++)
    if (dentro(x, y, ITEM_X, ITEM_Y0 + i * ITEM_PASSO, ITEM_L, ITEM_A)) return ITENS[i];
  return ITEM_NENHUM;
}

// ---------- Escolha do rosto ----------
// A área do rosto vai de x 56 a 303 e de y 18 a 207; os controles ficam fora dela.
constexpr int BARRA_Y = 208;

void escolhaDesenhaControles(Expressao e) {
  tela.fillTriangle(42, 82, 42, 126, 12, 104, C_TEXTO);       // seta para a esquerda
  tela.fillTriangle(307, 86, 307, 122, 318, 104, C_TEXTO);    // seta para a direita
  tela.fillRect(0, BARRA_Y, LARGURA, ALTURA - BARRA_Y, C_TEXTO);
  tela.setTextColor(C_DENTES);
  tela.setTextDatum(ML_DATUM);
  tela.drawString(rostoNome(e), 12, BARRA_Y + 16, 4);
  tela.fillRoundRect(LARGURA - 104, BARRA_Y + 4, 98, 24, 8, C_BOCA);
  tela.setTextDatum(MC_DATUM);
  tela.drawString("Escolher", LARGURA - 55, BARRA_Y + 16, 2);
  tela.setTextDatum(TL_DATUM);
}

void escolhaEnviaBarra() {
  tela.pushSprite(0, BARRA_Y, 0, BARRA_Y, LARGURA, ALTURA - BARRA_Y);
}

int escolhaToque(int x, int y) {
  if (y >= BARRA_Y - 4) return 2;
  if (x < LARGURA / 3) return -1;
  if (x > LARGURA * 2 / 3) return 1;
  return 0;
}
