// Menu principal e tela de escolher o rosto fixo
#pragma once
#include "rosto.h"

enum ItemMenu : uint8_t {
  ITEM_NENHUM, ITEM_ALEATORIO, ITEM_FIXO, ITEM_RELOGIO, ITEM_GALERIA, ITEM_DATA_HORA, ITEM_FECHAR
};

void menuDesenha();                          // no sprite; destaca o modo atual
ItemMenu menuItemEm(int x, int y);

// Escolha do rosto: o próprio BMO aparece animado no meio, com setas dos lados
// e uma barra embaixo com o nome. Tudo fora da área do rosto, que é redesenhada sozinha.
void escolhaDesenhaControles(Expressao e);
void escolhaEnviaBarra();                    // manda só a barra do nome para a tela
int  escolhaToque(int x, int y);             // -1 anterior, +1 próximo, 2 escolher, 0 nada
