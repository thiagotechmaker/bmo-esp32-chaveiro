// Tela, quadro fora da tela (sprite de 4 bits = 16 cores, 38 KB de RAM) e peças do menu
#pragma once
#include <TFT_eSPI.h>

constexpr int LARGURA = 320, ALTURA = 240;
constexpr int TITULO_ALT = 34;              // altura da barra de título dos menus

// No sprite de 4 bits as cores são índices desta paleta
enum Cor : uint8_t { C_FUNDO, C_CONTORNO, C_BOCA, C_LINGUA, C_DENTES, C_TEXTO, C_BOCHECHA, C_LAGRIMA, C_ALERTA };

extern TFT_eSPI tft;
extern TFT_eSprite tela;   // tudo é desenhado aqui e enviado de uma vez (sem piscar)

bool telaInicia();                          // false = faltou memória para o sprite
void telaRevela(uint32_t duracao = 220);    // mostra o sprite abrindo do centro (efeito de TV ligando)

// Peças dos menus (desenham no sprite)
void telaTitulo(const char* texto);                                     // barra com "X" para fechar
void telaBotao(int x, int y, int w, int h, const char* texto, bool ativo);
bool telaToqueFechar(int x, int y);                                     // tocou no "X"?
bool dentro(int px, int py, int x, int y, int w, int h);
