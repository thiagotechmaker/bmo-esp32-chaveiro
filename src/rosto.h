// Rosto do BMO: caras, animações e desenho
#pragma once
#include <stdint.h>
#include "config.h"

// Caras do BMO. DORMINDO fica por último (usada no cochilo).
enum Expressao : uint8_t {
  NORMAL, SORRISO, FELIZ, SURPRESO, PISCADELA, CONFUSO, TRISTE, BRAVO, NEUTRO,
  DORMINDO, NUM_EXPRESSOES
};

void rostoInicia(Expressao inicial);
void rostoMuda(Expressao e, uint32_t duracao = TEMPO_TRANSICAO, bool pulo = true);
Expressao rostoAtual();                  // cara de destino (mesmo durante a transição)
const char* rostoNome(Expressao e);      // nome para mostrar no menu

void rostoOlhaPara(int x, int y);        // olhos seguem um ponto da tela (o dedo)
void rostoParaDeOlhar();
void rostoPulinho();
void rostoPiscaDuplo(uint32_t daquiMs);
void rostoBateriaFraca(bool fraca);

bool rostoAtualiza(uint32_t agora);      // anima e desenha no sprite; true = mudou, precisa enviar
void rostoEnvia();                       // envia só a área do rosto para a tela
void rostoRedesenhaTudo(uint32_t agora); // limpa o sprite inteiro e desenha (para trocar de tela)
