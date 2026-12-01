// Rosto do BMO: poses, animações e desenho.
// Cada quadro é desenhado no sprite (fora da tela) e só a área do rosto é enviada,
// então nada pisca. Se nada mudou desde o último quadro, nada é enviado (poupa bateria).
#include <Arduino.h>
#include "rosto.h"
#include "tela.h"

// ------------------------------------------------------------------
// Poses: como cada cara é desenhada
// ------------------------------------------------------------------
enum TipoOlho : uint8_t { OLHO_BOLINHA, OLHO_ARCO, OLHO_X, OLHO_SONO };
enum TipoBoca : uint8_t { BOCA_D, BOCA_CURVA, BOCA_O, BOCA_DENTES, BOCA_ONDA };

struct Pose {
  TipoOlho olho[2];      // esquerdo, direito
  float raio[2];         // raio das bolinhas
  TipoBoca boca;
  float bw, bh;          // meia-largura e altura da boca (CURVA: bh = curvatura, + sorri, - triste)
  bool dentes;           // dentes na boca D
  float bochecha;        // 0 = sem, 1 = bochecha rosada
  float olharX, olharY;  // para onde a cara olha
};

static const Pose POSES[NUM_EXPRESSOES] = {
  //               olhos                         raios     boca         bw   bh   dentes boch  olhar
  /* NORMAL    */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {8, 8},   BOCA_D,      44,  38, false, 0,    0,  0},
  /* SORRISO   */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {8, 8},   BOCA_CURVA,  34,  12, false, 0,    0,  0},
  /* FELIZ     */ {{OLHO_ARCO,    OLHO_ARCO},    {8, 8},   BOCA_D,      46,  40, true,  1,    0,  0},
  /* SURPRESO  */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {11, 11}, BOCA_O,      14,  20, false, 0,    0, -2},
  /* PISCADELA */ {{OLHO_BOLINHA, OLHO_ARCO},    {8, 8},   BOCA_O,      10,  12, false, 0.6f, 0,  0},
  /* CONFUSO   */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {8, 5},   BOCA_ONDA,   26,   4, false, 0,    6, -4},
  /* TRISTE    */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {7, 7},   BOCA_CURVA,  28, -10, false, 0,    0,  5},
  /* BRAVO     */ {{OLHO_X,       OLHO_X},       {8, 8},   BOCA_DENTES, 36,  30, false, 0,    0,  0},
  /* NEUTRO    */ {{OLHO_BOLINHA, OLHO_BOLINHA}, {8, 8},   BOCA_CURVA,  30,   0, false, 0,    0,  0},
  /* DORMINDO  */ {{OLHO_SONO,    OLHO_SONO},    {8, 8},   BOCA_O,       7,   6, false, 0,    0,  0},
};

// Área da tela ocupada pelo rosto (só ela é enviada a cada quadro)
constexpr int AREA_X = 56, AREA_Y = 18, AREA_L = 248, AREA_A = 190;
constexpr int POS_OLHO_X[2] = {OLHO_X_ESQ, OLHO_X_DIR};

// ------------------------------------------------------------------
// Utilidades de animação
// ------------------------------------------------------------------
static inline float limita01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static inline float mistura(float a, float b, float t) { return a + (b - a) * t; }
static inline float entrada(float t) { return t * t; }                       // começa devagar
static inline float saida(float t) { return 1 - (1 - t) * (1 - t); }         // termina devagar
static inline float suave(float t) { return t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t); }
static inline float mola(float t) {                                          // passa do alvo e volta
  const float c1 = 1.70158f, c3 = c1 + 1;
  float u = t - 1;
  return 1 + c3 * u * u * u + c1 * u * u;
}
static inline bool passou(uint32_t agora, uint32_t t) { return (int32_t)(agora - t) >= 0; }

// ------------------------------------------------------------------
// Estado da animação
// ------------------------------------------------------------------
static Expressao exprDe = NORMAL, exprPara = NORMAL;   // transição de -> para
static uint32_t transInicio = 0, transDur = 1;
static bool transPulo = false;

static bool piscando = false, piscaDupla = false, forcaDupla = false;
static uint32_t piscaInicio = 0, proxPisca = 0;

static float olhX = 0, olhY = 0, alvoX = 0, alvoY = 0;   // olhar (suavizado)
static uint32_t proxOlhar = 0;
static bool seguindo = false;                            // olhando para o dedo

static bool falando = false;
static uint32_t falaFim = 0, proxSilaba = 0, proxFala = 0;
static float falaAlvo = 38, falaAlt = 38;

static bool pulando = false, tremendo = false, lagrimando = false;
static uint32_t puloInicio = 0, proxPulo = 0;
static uint32_t tremorInicio = 0, proxTremor = 0;
static uint32_t lagrimaInicio = 0, proxLagrima = 0;

static bool bateriaFraca = false;
static uint32_t ultimoT = 0;

// Tudo o que é desenhado num quadro, em números inteiros.
// Se for igual ao quadro anterior, não precisa redesenhar nem enviar.
struct Quadro {
  int16_t ox[2], oy[2], oa[2], orr[2];   // olhos: centro, abertura (x100), raio (x10)
  uint8_t ot[2];                         // tipo do olho
  uint8_t bt, dentes;                    // tipo da boca
  int16_t bx, by, bw, bh, onda;          // boca
  int16_t bochecha;                      // x100
  int16_t lx, ly, lr;                    // lágrima (lr = 0: nenhuma)
  int16_t z;                             // fase do "zZ" (-1: nenhum)
  uint8_t bateria;
};
static Quadro ultimo;
static bool forcar = true;

// Pose no meio de uma transição
struct Estado {
  TipoOlho olho[2];
  float abre[2], raio[2];
  TipoBoca boca;
  float bw, bh, escala;
  bool dentes;
  float bochecha, olharX, olharY, pulo;
};

// Tempo desde 'inicio' com sinal: 'inicio' pode ser alguns ms depois de 'agora'
// (rostoMuda usa millis(), que pode estar à frente do "agora" do loop), e sem sinal a conta daria a volta.
static inline int32_t desde(uint32_t agora, uint32_t inicio) {
  int32_t d = (int32_t)(agora - inicio);
  return d < 0 ? 0 : d;
}

static float progresso(uint32_t agora) {
  if (exprDe == exprPara) return 1;
  return limita01(desde(agora, transInicio) / (float)transDur);
}

// Mistura a pose de origem com a de destino.
// Olhos ou bocas do mesmo tipo se transformam suavemente; de tipos diferentes,
// o olho fecha, troca e reabre com um "pulo", e a boca encolhe, troca e cresce.
static Estado interpola(float p) {
  const Pose& A = POSES[exprDe];
  const Pose& B = POSES[exprPara];
  const bool mudando = exprDe != exprPara;
  const float ps = suave(p);
  Estado s;
  for (int i = 0; i < 2; i++) {
    if (A.olho[i] == B.olho[i]) {
      s.olho[i] = B.olho[i];
      s.raio[i] = mistura(A.raio[i], B.raio[i], ps);
      s.abre[i] = mudando ? 1 + 0.12f * sinf(PI * p) : 1;
    } else if (p < 0.5f) {
      s.olho[i] = A.olho[i];
      s.raio[i] = A.raio[i];
      s.abre[i] = 1 - entrada(p / 0.5f);
    } else {
      s.olho[i] = B.olho[i];
      s.raio[i] = B.raio[i];
      s.abre[i] = mola((p - 0.5f) / 0.5f);
    }
  }
  if (A.boca == B.boca) {
    s.boca = B.boca;
    s.bw = mistura(A.bw, B.bw, ps);
    s.bh = mistura(A.bh, B.bh, ps);
    s.dentes = p < 0.5f ? A.dentes : B.dentes;
    s.escala = mudando ? 1 + 0.08f * sinf(PI * p) : 1;
  } else if (p < 0.5f) {
    s.boca = A.boca; s.bw = A.bw; s.bh = A.bh; s.dentes = A.dentes;
    s.escala = 1 - 0.7f * entrada(p / 0.5f);
  } else {
    s.boca = B.boca; s.bw = B.bw; s.bh = B.bh; s.dentes = B.dentes;
    s.escala = 0.3f + 0.7f * mola((p - 0.5f) / 0.5f);
  }
  s.bochecha = mistura(A.bochecha, B.bochecha, ps);
  s.olharX = mistura(A.olharX, B.olharX, ps);
  s.olharY = mistura(A.olharY, B.olharY, ps);
  s.pulo = (mudando && transPulo) ? -6 * sinf(PI * p) : 0;
  return s;
}

// ------------------------------------------------------------------
// Desenho (no sprite; cores são índices da paleta)
// ------------------------------------------------------------------

// Pílula: círculo quando w == h, traço arredondado quando um lado é maior
static void capsula(int cx, int cy, int w, int h, uint8_t cor) {
  if (w < 2) w = 2;
  if (h < 2) h = 2;
  if (w >= h) {
    int r = h / 2, d = (w - h) / 2;
    tela.fillCircle(cx - d, cy, r, cor);
    tela.fillCircle(cx + d, cy, r, cor);
    if (d > 0) tela.fillRect(cx - d, cy - r, 2 * d + 1, 2 * r + 1, cor);
  } else {
    int r = w / 2, d = (h - w) / 2;
    tela.fillCircle(cx, cy - d, r, cor);
    tela.fillCircle(cx, cy + d, r, cor);
    if (d > 0) tela.fillRect(cx - r, cy - d, 2 * r + 1, 2 * d + 1, cor);
  }
}

// Linha grossa e arredondada de (x0,y0) a (x1,y1)
static void traco(float x0, float y0, float x1, float y1, int r, uint8_t cor) {
  float dx = x1 - x0, dy = y1 - y0;
  int n = (int)fmaxf(fabsf(dx), fabsf(dy));
  if (n < 1) n = 1;
  for (int i = 0; i <= n; i++) {
    float t = i / (float)n;
    tela.fillCircle(lroundf(x0 + dx * t), lroundf(y0 + dy * t), r, cor);
  }
}

// Curva y = base + k * (1 - t²): k > 0 o meio desce (sorriso), k < 0 o meio sobe (^)
static void curva(int cx, int base, int meiaLarg, float k, int r, uint8_t cor) {
  if (meiaLarg < 1) meiaLarg = 1;
  for (int dx = -meiaLarg; dx <= meiaLarg; dx++) {
    float t = dx / (float)meiaLarg;
    tela.fillCircle(cx + dx, base + lroundf(k * (1 - t * t)), r, cor);
  }
}

static int meiaLargura(int dy, int W, int H) {   // meia elipse de baixo
  float f = dy / (float)H;
  return lroundf(W * sqrtf(fmaxf(0, 1 - f * f)));
}

// Boca em D: topo reto, contorno preto, interior verde, dentes e língua encaixados
static void bocaD(int cx, int cy, int W, int H, bool dentes) {
  if (W < 8 || H < 7) {                          // quase fechada: vira um traço
    capsula(cx, cy + 2, max(2 * W, 8), 5, C_CONTORNO);
    return;
  }
  for (int dy = 0; dy <= H; dy++) {
    int m = meiaLargura(dy, W, H);
    tela.drawFastHLine(cx - m, cy + dy, 2 * m + 1, C_CONTORNO);
  }
  const int Wi = W - 4, Hi = H - 4;
  for (int dy = 4; dy < Hi; dy++) {
    int m = meiaLargura(dy, Wi, Hi);
    tela.drawFastHLine(cx - m, cy + dy, 2 * m + 1, C_BOCA);
  }
  if (dentes && H > 20) {
    for (int dy = 4; dy < 13 && dy < Hi; dy++) {
      int m = meiaLargura(dy, Wi, Hi) - 3;
      if (m > 0) tela.drawFastHLine(cx - m, cy + dy, 2 * m + 1, C_DENTES);
    }
  }
  if (H > 22) {                                  // língua apoiada no fundo da boca
    float tw = Wi * 0.55f, th = Hi * 0.45f;
    for (int dy = lroundf(Hi - th); dy < Hi; dy++) {
      float u = (dy - Hi) / th;
      int m = min((int)lroundf(tw * sqrtf(fmaxf(0, 1 - u * u))), meiaLargura(dy, Wi, Hi));
      if (m > 0) tela.drawFastHLine(cx - m, cy + dy, 2 * m + 1, C_LINGUA);
    }
  }
}

static void bocaO(int cx, int cy, int rx, int ry) {
  if (rx < 3 || ry < 3) { tela.fillCircle(cx, cy, 3, C_CONTORNO); return; }
  tela.fillEllipse(cx, cy, rx, ry, C_CONTORNO);
  if (rx > 6 && ry > 6) tela.fillEllipse(cx, cy, rx - 4, ry - 4, C_BOCA);
}

static void bocaDentes(int cx, int topo, int W, int H) {
  if (W < 8 || H < 10) { capsula(cx, topo + H / 2, max(2 * W, 8), 5, C_CONTORNO); return; }
  tela.fillRoundRect(cx - W, topo, 2 * W + 1, H, 6, C_CONTORNO);
  int ri = min(4, (H - 6) / 2);
  tela.fillRoundRect(cx - W + 3, topo + 3, 2 * W - 5, H - 6, ri, C_DENTES);
  for (int i = -1; i <= 1; i++)
    tela.fillRect(cx + lroundf(i * W * 0.45f) - 1, topo + 3, 3, H - 6, C_CONTORNO);
  tela.fillRect(cx - W + 3, topo + H / 2 - 1, 2 * W - 5, 3, C_CONTORNO);
}

static void bocaOnda(int cx, int cy, int W, int A, float fase) {
  if (W < 2) W = 2;
  for (int dx = -W; dx <= W; dx++) {
    float y = A * sinf(dx * (3 * PI / (2 * W)) + fase);   // 1,5 onda na largura
    tela.fillCircle(cx + dx, cy + lroundf(y), 2, C_CONTORNO);
  }
}

static void desenhaOlho(const Quadro& q, int i) {
  const int x = q.ox[i], y = q.oy[i];
  const float a = q.oa[i] / 100.0f;
  const float af = limita01(a);           // 0 = fechado, 1 = aberto
  const float extra = a > 1 ? a : 1;      // "pulo" ao abrir
  const float r = q.orr[i] / 10.0f;
  switch (q.ot[i]) {
    case OLHO_BOLINHA: {                  // fecha virando um traço
      int w = lroundf(mistura(20, 2 * r, af) * extra);
      int h = lroundf(mistura(4, 2 * r, af) * extra);
      capsula(x, y, w, h, C_CONTORNO);
      break;
    }
    case OLHO_ARCO: {                     // ^ fechado sorrindo
      float k = -9 * af * extra;
      curva(x, y - lroundf(k / 2), 12, k, 2, C_CONTORNO);
      break;
    }
    case OLHO_X: {
      float h = 9 * af * extra;
      traco(x - 9, y - h, x + 9, y + h, 2, C_CONTORNO);
      traco(x - 9, y + h, x + 9, y - h, 2, C_CONTORNO);
      break;
    }
    case OLHO_SONO: {                     // ‿ dormindo
      float k = 4 * af;
      curva(x, y - lroundf(k / 2), 11, k, 2, C_CONTORNO);
      break;
    }
  }
}

static void desenhaBoca(const Quadro& q) {
  switch (q.bt) {
    case BOCA_D:      bocaD(q.bx, q.by, q.bw, q.bh, q.dentes); break;
    case BOCA_CURVA:  curva(q.bx, q.by + 12 - q.bh / 2, q.bw, q.bh, 2, C_CONTORNO); break;
    case BOCA_O:      bocaO(q.bx, q.by + 4 + q.bh, q.bw, q.bh); break;
    case BOCA_DENTES: bocaDentes(q.bx, q.by + 4, q.bw, q.bh); break;
    case BOCA_ONDA:   bocaOnda(q.bx, q.by + 14, q.bw, q.bh, q.onda * 0.1f); break;
  }
}

static void desenhaZ(int fase) {           // "z" subindo e crescendo
  uint32_t base = fase * 30;
  tela.setTextFont(1);
  tela.setTextColor(C_TEXTO);
  tela.setTextDatum(MC_DATUM);
  for (int i = 0; i < 3; i++) {
    float t = ((base + i * 1100) % 3300) / 3300.0f;
    if (t > 0.92f) continue;
    tela.setTextSize(2 + (int)(t * 2.99f));
    tela.drawString("z", 236 + lroundf(t * 34 + 3 * sinf(t * 9)), 112 - lroundf(t * 80));
  }
  tela.setTextSize(1);
  tela.setTextDatum(TL_DATUM);
}

static void desenhaQuadro(const Quadro& q) {
  tela.fillRect(AREA_X, AREA_Y, AREA_L, AREA_A, C_FUNDO);
  desenhaBoca(q);
  if (q.bochecha > 5) {                    // bochechas acompanham a boca
    float b = q.bochecha / 100.0f;
    tela.fillEllipse(q.bx - 79, q.by - 24, lroundf(12 * b), lroundf(6 * b), C_BOCHECHA);
    tela.fillEllipse(q.bx + 79, q.by - 24, lroundf(12 * b), lroundf(6 * b), C_BOCHECHA);
  }
  for (int i = 0; i < 2; i++) desenhaOlho(q, i);
  if (q.lr > 0) {
    tela.fillCircle(q.lx, q.ly, q.lr, C_LAGRIMA);
    tela.fillTriangle(q.lx - q.lr, q.ly - 1, q.lx + q.lr, q.ly - 1, q.lx, q.ly - 2 * q.lr - 2, C_LAGRIMA);
  }
  if (q.z >= 0) desenhaZ(q.z);
  if (q.bateria) {                         // pilha vazia no canto
    tela.drawRect(272, 22, 22, 12, C_CONTORNO);
    tela.fillRect(294, 25, 3, 6, C_CONTORNO);
    tela.fillRect(274, 24, 4, 8, C_ALERTA);
  }
}

// ------------------------------------------------------------------
// API
// ------------------------------------------------------------------
void rostoInicia(Expressao inicial) {
  uint32_t agora = millis();
  exprDe = exprPara = inicial;
  proxPisca = agora + random(PISCA_MIN, PISCA_MAX);
  proxOlhar = agora + random(1500, 3500);
  proxFala = agora + random(FALA_MIN, FALA_MAX);
  ultimoT = agora;
  forcar = true;
}

void rostoMuda(Expressao e, uint32_t duracao, bool pulo) {
  uint32_t agora = millis();
  if (progresso(agora) >= 0.5f) exprDe = exprPara;   // já está mostrando a cara de destino
  exprPara = e;
  transInicio = agora;
  transDur = duracao > 0 ? duracao : 1;
  transPulo = pulo;
  falando = false;
  falaAlvo = falaAlt = POSES[NORMAL].bh;
  proxFala = agora + random(2500, 6000);
  tremendo = lagrimando = false;
  proxPulo = agora + random(1200, 2200);
  proxTremor = agora + 500;
  proxLagrima = agora + 1000;
}

Expressao rostoAtual() { return exprPara; }

void rostoOlhaPara(int x, int y) {
  seguindo = true;
  alvoX = constrain((x - LARGURA / 2) / (LARGURA / 2.0f) * 10, -10, 10);
  alvoY = constrain((y - ALTURA / 2) / (ALTURA / 2.0f) * 7, -7, 7);
}

void rostoParaDeOlhar() {
  seguindo = false;
  proxOlhar = millis() + 700;
}

void rostoPulinho() {
  pulando = true;
  puloInicio = millis();
}

void rostoPiscaDuplo(uint32_t daquiMs) {
  forcaDupla = true;
  proxPisca = millis() + daquiMs;
}

void rostoBateriaFraca(bool fraca) { bateriaFraca = fraca; }

bool rostoAtualiza(uint32_t agora) {
  float dt = desde(agora, ultimoT) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  ultimoT = agora;

  const float p = progresso(agora);
  Estado s = interpola(p);
  if (p >= 1) exprDe = exprPara;
  const bool parado = p >= 1;              // sem transição em andamento
  const Expressao e = exprPara;
  const bool dormindo = e == DORMINDO;

  // --- piscar (às vezes duas vezes seguidas) ---
  if (!piscando && !dormindo && passou(agora, proxPisca)) {
    piscando = true;
    piscaInicio = agora;
    if (forcaDupla || (!piscaDupla && random(100) < 20)) {
      piscaDupla = true;
      forcaDupla = false;
      proxPisca = agora + 280;
    } else {
      piscaDupla = false;
      proxPisca = agora + random(PISCA_MIN, PISCA_MAX);
    }
  }
  float pisca = 1;
  if (piscando) {
    int32_t d = desde(agora, piscaInicio);
    if (d < 70) pisca = 1 - entrada(d / 70.0f);         // fecha rápido
    else if (d < 100) pisca = 0;
    else if (d < 210) pisca = saida((d - 100) / 110.0f); // abre um pouco mais devagar
    else piscando = false;
  }

  // --- olhar: movimentos rápidos para um ponto e parada ---
  if (dormindo) {
    alvoX = alvoY = 0;
  } else if (!seguindo && passou(agora, proxOlhar)) {
    if (random(100) < 45) { alvoX = 0; alvoY = 0; }
    else { alvoX = random(-8, 9); alvoY = random(-4, 5); }
    proxOlhar = agora + random(1200, 4000);
  }
  const float k = 1 - expf(-dt / 0.045f);
  olhX += (alvoX - olhX) * k;
  olhY += (alvoY - olhY) * k;
  const float gx = constrain(olhX + s.olharX, -10, 10);
  const float gy = constrain(olhY + s.olharY, -7, 7);

  // --- falar: sílabas de tamanhos diferentes (só na cara normal) ---
  if (e == NORMAL && parado) {
    if (!falando && passou(agora, proxFala)) {
      falando = true;
      falaFim = agora + random(1200, 2600);
      proxSilaba = agora;
    }
    if (falando) {
      if (passou(agora, falaFim)) {
        falando = false;
        falaAlvo = POSES[NORMAL].bh;
        proxFala = agora + random(FALA_MIN, FALA_MAX);
      } else if (passou(agora, proxSilaba)) {
        falaAlvo = random(8, 43);
        proxSilaba = agora + random(80, 160);
      }
    }
    falaAlt += (falaAlvo - falaAlt) * (1 - expf(-dt / 0.035f));
    s.bh = falaAlt;
  }

  // --- pulinho (feliz pula sozinho; carinho também) ---
  float puloY = s.pulo;
  if (parado && e == FELIZ && !pulando && passou(agora, proxPulo)) rostoPulinho();
  if (pulando) {
    int32_t d = desde(agora, puloInicio);
    if (d < 320) puloY += -7 * sinf(PI * d / 320.0f);
    else { pulando = false; proxPulo = agora + random(1800, 3200); }
  }

  // --- tremedeira (bravo) ---
  float tremX = 0;
  if (parado && e == BRAVO && !tremendo && passou(agora, proxTremor)) {
    tremendo = true;
    tremorInicio = agora;
  }
  if (tremendo) {
    int32_t d = desde(agora, tremorInicio);
    if (d < 400) tremX = 4 * sinf(2 * PI * 9 * d / 1000.0f) * (1 - d / 400.0f);
    else { tremendo = false; proxTremor = agora + random(1500, 3200); }
  }

  // --- respiração: o rosto sobe e desce bem de leve ---
  float resp;
  if (dormindo) {
    float fase = 2 * PI * (agora % 4500) / 4500.0f;
    resp = 2.5f * sinf(fase);
    if (parado) s.escala *= 1 + 0.25f * sinf(fase);    // ronco: a boquinha abre e fecha
  } else {
    resp = 1.5f * sinf(2 * PI * (agora % 3200) / 3200.0f);
  }
  const float baseY = resp + puloY;

  // --- monta o quadro ---
  Quadro q;
  memset(&q, 0, sizeof(q));
  for (int i = 0; i < 2; i++) {
    float a = s.abre[i];
    if (s.olho[i] == OLHO_BOLINHA || s.olho[i] == OLHO_X) a *= pisca;
    q.ot[i] = s.olho[i];
    q.ox[i] = lroundf(POS_OLHO_X[i] + gx + tremX);
    q.oy[i] = lroundf(OLHO_Y + gy + baseY);
    q.oa[i] = lroundf(a * 100);
    q.orr[i] = lroundf(s.raio[i] * 10);
  }
  q.bt = s.boca;
  q.dentes = s.dentes;
  q.bx = lroundf(BOCA_X + gx * 0.35f + tremX);
  q.by = lroundf(BOCA_Y + gy * 0.3f + baseY);
  q.bw = lroundf(s.bw * s.escala);
  q.bh = lroundf(s.bh * s.escala);
  q.onda = s.boca == BOCA_ONDA ? (agora / 40) % 63 : 0;
  q.bochecha = lroundf(s.bochecha * 100);

  // --- lagriminha (triste) ---
  if (parado && e == TRISTE && !lagrimando && passou(agora, proxLagrima)) {
    lagrimando = true;
    lagrimaInicio = agora;
  }
  if (lagrimando) {
    int32_t d = desde(agora, lagrimaInicio);
    if (d < 1600 && e == TRISTE) {
      float t = d / 1600.0f;
      q.lr = lroundf(4 * fminf(1, t / 0.15f));
      q.lx = q.ox[0] - 3;
      q.ly = lroundf(q.oy[0] + 12 + 55 * entrada(t));
    } else {
      lagrimando = false;
      proxLagrima = agora + random(2500, 5000);
    }
  }

  q.z = (dormindo && parado) ? (int16_t)((agora % 3300) / 30) : -1;
  q.bateria = bateriaFraca;

  if (!forcar && memcmp(&q, &ultimo, sizeof(q)) == 0) return false;
  forcar = false;
  ultimo = q;
  desenhaQuadro(q);
  return true;
}

void rostoEnvia() {
  tela.pushSprite(AREA_X, AREA_Y, AREA_X, AREA_Y, AREA_L, AREA_A);
}

void rostoRedesenhaTudo(uint32_t agora) {
  tela.fillSprite(C_FUNDO);
  forcar = true;
  rostoAtualiza(agora);
}

const char* rostoNome(Expressao e) {
  static const char* const NOMES[NUM_EXPRESSOES] = {
    "Normal", "Sorriso", "Feliz", "Surpreso", "Piscadela",
    "Confuso", "Triste", "Bravo", "Neutro", "Dormindo"};
  return e < NUM_EXPRESSOES ? NOMES[e] : "";
}
