#include <Arduino.h>
#include <time.h>
#include "datahora.h"
#include "tela.h"
#include "relogio.h"

// Campos na ordem em que as setas < > passam por eles
enum Campo : uint8_t { DIA, MES, ANO, HORA, MINUTO, NUM_CAMPOS };
enum Botao : uint8_t { B_NADA, B_ANTERIOR, B_MENOS, B_MAIS, B_PROXIMO, B_SALVAR, B_FECHAR };

static int valor[NUM_CAMPOS];
static int campo = HORA;
static Botao segurado = B_NADA;
static uint32_t proxRepeticao = 0;
static bool precisaDesenhar = false;
static int caixaX[NUM_CAMPOS], caixaY[NUM_CAMPOS], caixaL[NUM_CAMPOS];

constexpr int CAIXA_A = 54;
constexpr int BOT_Y = 184, BOT_A = 50, BOT_L = 58, BOT_PASSO = 63;
static const char* const ROTULOS_BOT[] = {"<", "-", "+", ">", "OK"};

static int diasNoMes(int m, int a) {
  static const int DIAS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool bissexto = (a % 4 == 0 && a % 100 != 0) || a % 400 == 0;
  return (m == 2 && bissexto) ? 29 : DIAS[m - 1];
}

static int gira(int v, int min, int max, int delta) {   // passa do fim e volta ao começo
  int n = max - min + 1;
  return min + ((v - min + delta) % n + n) % n;
}

static void ajusta(int delta) {
  switch (campo) {
    case DIA:    valor[DIA] = gira(valor[DIA], 1, diasNoMes(valor[MES], valor[ANO]), delta); break;
    case MES:    valor[MES] = gira(valor[MES], 1, 12, delta); break;
    case ANO:    valor[ANO] = gira(valor[ANO], 2024, 2099, delta); break;
    case HORA:   valor[HORA] = gira(valor[HORA], 0, 23, delta); break;
    case MINUTO: valor[MINUTO] = gira(valor[MINUTO], 0, 59, delta); break;
    default: break;
  }
  int maxDia = diasNoMes(valor[MES], valor[ANO]);       // ex.: 31/01 -> fevereiro vira 28 ou 29
  if (valor[DIA] > maxDia) valor[DIA] = maxDia;
  precisaDesenhar = true;
}

static void salva() {
  struct tm t = {};
  t.tm_mday = valor[DIA];
  t.tm_mon = valor[MES] - 1;
  t.tm_year = valor[ANO] - 1900;
  t.tm_hour = valor[HORA];
  t.tm_min = valor[MINUTO];
  horaDefine(t);
}

void dataHoraAbre() {
  struct tm t;
  horaLe(t);
  valor[DIA] = t.tm_mday;
  valor[MES] = t.tm_mon + 1;
  valor[ANO] = constrain(t.tm_year + 1900, 2024, 2099);
  valor[HORA] = t.tm_hour;
  valor[MINUTO] = t.tm_min;
  campo = HORA;
  segurado = B_NADA;
  precisaDesenhar = true;
}

// Um campo numa caixinha; o selecionado fica verde escuro
static void desenhaCampo(int c, int x, int y, int largura, const char* texto) {
  caixaX[c] = x;
  caixaY[c] = y;
  caixaL[c] = largura;
  const bool sel = c == campo;
  tela.fillRoundRect(x, y, largura, CAIXA_A, 8, sel ? C_BOCA : C_LINGUA);
  tela.setTextColor(sel ? C_DENTES : C_TEXTO);
  tela.drawString(texto, x + largura / 2, y + CAIXA_A / 2 + 2, 4);
}

static void separador(const char* s, int x, int y) {
  tela.setTextColor(C_TEXTO);
  tela.drawString(s, x, y + CAIXA_A / 2 + 2, 4);
}

void dataHoraDesenha() {
  tela.fillSprite(C_FUNDO);
  telaTitulo("Data e hora");
  char txt[6];
  tela.setTextSize(2);                             // números grandes (fonte 4 em dobro)
  tela.setTextDatum(MC_DATUM);

  const int yData = TITULO_ALT + 10, yHora = yData + CAIXA_A + 8;
  snprintf(txt, sizeof(txt), "%02d", valor[DIA]);    desenhaCampo(DIA, 20, yData, 66, txt);
  separador("/", 93, yData);
  snprintf(txt, sizeof(txt), "%02d", valor[MES]);    desenhaCampo(MES, 100, yData, 66, txt);
  separador("/", 173, yData);
  snprintf(txt, sizeof(txt), "%04d", valor[ANO]);    desenhaCampo(ANO, 180, yData, 120, txt);
  snprintf(txt, sizeof(txt), "%02d", valor[HORA]);   desenhaCampo(HORA, 82, yHora, 66, txt);
  separador(":", 160, yHora);
  snprintf(txt, sizeof(txt), "%02d", valor[MINUTO]); desenhaCampo(MINUTO, 172, yHora, 66, txt);

  tela.setTextSize(1);
  tela.setTextDatum(TL_DATUM);
  for (int i = 0; i < 5; i++) telaBotao(4 + i * BOT_PASSO, BOT_Y, BOT_L, BOT_A, ROTULOS_BOT[i], i == 4);
  precisaDesenhar = false;
}

static Botao botaoEm(int x, int y) {
  if (telaToqueFechar(x, y)) return B_FECHAR;
  if (y >= BOT_Y && y < BOT_Y + BOT_A) {
    int i = (x - 4) / BOT_PASSO;
    if (i >= 0 && i < 5) return (Botao)(B_ANTERIOR + i);
  }
  return B_NADA;
}

ResultadoDataHora dataHoraToque(EventoToque ev, const EstadoToque& t, uint32_t agora) {
  if (ev == TOQUE_COMECOU) {
    for (int c = 0; c < NUM_CAMPOS; c++) {         // tocar num campo seleciona ele
      if (dentro(t.x, t.y, caixaX[c], caixaY[c], caixaL[c], CAIXA_A)) {
        campo = c;
        segurado = B_NADA;
        precisaDesenhar = true;
        return DH_CONTINUA;
      }
    }
    segurado = botaoEm(t.x, t.y);
    if (segurado == B_MENOS || segurado == B_MAIS) {  // + e - agem ao encostar e repetem segurando
      ajusta(segurado == B_MAIS ? 1 : -1);
      proxRepeticao = agora + 450;
    }
    return DH_CONTINUA;
  }

  if (ev == TOQUE_CURTO || ev == TOQUE_SOLTOU) {     // os outros botões agem ao soltar em cima deles
    Botao b = segurado;
    segurado = B_NADA;
    if (b != botaoEm(t.x, t.y)) return DH_CONTINUA;
    switch (b) {
      case B_ANTERIOR: campo = (campo + NUM_CAMPOS - 1) % NUM_CAMPOS; precisaDesenhar = true; break;
      case B_PROXIMO:  campo = (campo + 1) % NUM_CAMPOS; precisaDesenhar = true; break;
      case B_SALVAR:   salva(); return DH_SALVOU;
      case B_FECHAR:   return DH_CANCELOU;
      default: break;
    }
  }
  return DH_CONTINUA;
}

bool dataHoraAtualiza(uint32_t agora, const EstadoToque& t) {
  if ((segurado == B_MENOS || segurado == B_MAIS) && t.premido && (int32_t)(agora - proxRepeticao) >= 0) {
    ajusta(segurado == B_MAIS ? 1 : -1);
    proxRepeticao = agora + 110;
  }
  return precisaDesenhar;
}
