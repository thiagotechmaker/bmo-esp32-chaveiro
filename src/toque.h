// Touch XPT2046: calibração e gestos
#pragma once
#include <stdint.h>

enum EventoToque : uint8_t {
  TOQUE_NADA,
  TOQUE_COMECOU,   // dedo encostou
  TOQUE_CURTO,     // tocou e soltou rápido
  TOQUE_LONGO,     // segurou parado
  TOQUE_CARINHO,   // arrastou o dedo (repete a cada DIST_CARINHO px)
  TOQUE_SOLTOU     // soltou depois de um gesto longo/carinho
};

struct EstadoToque { bool premido; int16_t x, y; };

// Calibra na primeira vez (ou se a tela estiver sendo tocada ao ligar).
// false = o touch não respondeu; o BMO segue só no modo automático.
bool toqueInicia();
EventoToque toqueLe(uint32_t agora, EstadoToque& t);
void toqueIgnoraAteSoltar();   // o gesto atual (ou o próximo) não gera mais eventos
