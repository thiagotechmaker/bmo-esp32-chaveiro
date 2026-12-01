// Hora (NTP pelo Wi-Fi em segundo plano) e tela do relógio
#pragma once
#include <stdint.h>
#include <time.h>

void horaInicia();                               // acerta o fuso e sincroniza sem travar a animação
bool horaDesenha(bool forcar, int bateriaPct);   // desenha no sprite; true = mudou (enviar)
void horaLe(struct tm& t);                      // hora atual (fuso local)
void horaDefine(const struct tm& t);            // acerta na mão (vale até desligar)
