// Brilho do backlight e bateria
#pragma once
#include <stdint.h>

void energiaInicia();
void energiaBrilho(uint8_t alvo, bool imediato = false);  // muda o brilho suavemente
void energiaAtualiza(uint32_t agora);
int  energiaBateria();                                    // 0-100, ou -1 sem PINO_BATERIA
