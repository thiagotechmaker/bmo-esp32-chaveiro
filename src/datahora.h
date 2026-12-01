// Tela para acertar a data e a hora pelo touch
#pragma once
#include <stdint.h>
#include "toque.h"

enum ResultadoDataHora : uint8_t { DH_CONTINUA, DH_SALVOU, DH_CANCELOU };

void dataHoraAbre();                                          // começa a partir da hora atual
void dataHoraDesenha();                                       // no sprite
ResultadoDataHora dataHoraToque(EventoToque ev, const EstadoToque& t, uint32_t agora);
bool dataHoraAtualiza(uint32_t agora, const EstadoToque& t);  // repete o +/- segurado; true = redesenhar
