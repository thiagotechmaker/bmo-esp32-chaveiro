#include <Preferences.h>
#include "ajustes.h"

Ajustes ajustes = {false, NORMAL};

void ajustesCarrega() {
  Preferences p;
  p.begin("bmo", false);
  ajustes.fixo = p.getBool("fixo", false);
  uint8_t r = p.getUChar("rosto", NORMAL);
  ajustes.rosto = r < NUM_EXPRESSOES ? (Expressao)r : NORMAL;
  p.end();
}

void ajustesSalva() {
  Preferences p;
  p.begin("bmo", false);
  p.putBool("fixo", ajustes.fixo);
  p.putUChar("rosto", ajustes.rosto);
  p.end();
}
