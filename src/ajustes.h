// Ajustes guardados na memória flash (continuam depois de desligar)
#pragma once
#include "rosto.h"

struct Ajustes {
  bool fixo;          // false = rostos aleatórios, true = rosto fixo
  Expressao rosto;    // qual rosto no modo fixo
};

extern Ajustes ajustes;
void ajustesCarrega();
void ajustesSalva();
