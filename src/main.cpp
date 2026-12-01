// BMO (Hora de Aventura) - chaveiro
// ESP32 + TFT ILI9341 240x320 (SPI) + touch XPT2046
//
// No rosto:
//   - segurar           -> menu
//   - toque curto       -> próxima cara (no modo fixo: um pulinho)
//   - arrastar o dedo   -> carinho: fica feliz e pula
//   - dedo na tela      -> os olhos seguem o dedo
// Menu: rostos aleatórios, rosto fixo (escolher), relógio, fotos e QR code, data e hora.
// No modo aleatório ele vive sozinho: caretas, hora a cada minuto e cochilos.
// Se o touch não responder, ele segue no último modo escolhido.
//
// Configurações (cores, Wi-Fi, tempos, pinos opcionais): config.h
#include <Arduino.h>
#include "config.h"
#include "tela.h"
#include "rosto.h"
#include "relogio.h"
#include "toque.h"
#include "energia.h"
#include "ajustes.h"
#include "menu.h"
#include "datahora.h"
#include "galeria.h"

enum Tela : uint8_t { TELA_ROSTO, TELA_RELOGIO, TELA_MENU, TELA_ESCOLHA, TELA_DATA_HORA, TELA_GALERIA };
static Tela atual = TELA_ROSTO;
static EstadoToque toque = {false, 0, 0};
static uint32_t proxCareta = 0, voltaNormalEm = 0, proxRelogio = 0, inicioRelogio = 0;
static uint32_t proxCochilo = 0, acordaEm = 0, ultimoQuadro = 0, ultimaLeituraToque = 0, ultimoToqueMenu = 0;
static Expressao ultimaCareta = NORMAL, escolhido = NORMAL;
static int itemGaleria = 0;

static inline bool passou(uint32_t agora, uint32_t t) { return (int32_t)(agora - t) >= 0; }

// ------------------------------------------------------------------
// Modo aleatório
// ------------------------------------------------------------------

// Caretas sorteadas; as que aparecem duas vezes saem com mais frequência
static const Expressao CARETAS[] = {SORRISO, SORRISO, FELIZ, FELIZ, SURPRESO,
                                    PISCADELA, CONFUSO, NEUTRO, TRISTE, BRAVO};

static Expressao sorteiaCareta() {
  const int n = sizeof(CARETAS) / sizeof(CARETAS[0]);
  Expressao e;
  do e = CARETAS[random(n)]; while (e == ultimaCareta);   // não repete a anterior
  ultimaCareta = e;
  return e;
}

static void adiaRelogio(uint32_t agora, uint32_t ms) {   // um tempinho na cara normal antes da hora
  if (passou(agora + ms, proxRelogio)) proxRelogio = agora + ms;
}

static void adiaCochilo(uint32_t agora) {               // não cochila enquanto brincam com ele
  if (passou(agora + PAUSA_COCHILO, proxCochilo)) proxCochilo = agora + PAUSA_COCHILO;
}

static Expressao caraBase() { return ajustes.fixo ? ajustes.rosto : NORMAL; }

static void acorda(uint32_t agora) {
  rostoMuda(caraBase(), 650);
  rostoPiscaDuplo(750);
  energiaBrilho(BRILHO);
  proxCareta = agora + random(NORMAL_MIN, NORMAL_MAX);
  proxCochilo = agora + INTERVALO_COCHILO;
  adiaRelogio(agora, 3000);
}

static void comportamentoAleatorio(uint32_t agora) {
  const Expressao e = rostoAtual();
  if (e == DORMINDO) {                             // cochilando
    if (passou(agora, acordaEm)) acorda(agora);
    return;
  }
  if (e != NORMAL) {                               // fazendo careta
    if (passou(agora, voltaNormalEm)) {
      rostoMuda(NORMAL);
      proxCareta = agora + random(NORMAL_MIN, NORMAL_MAX);
      adiaRelogio(agora, 1500);
    }
    return;
  }
  if (toque.premido) return;                       // tem um dedo na tela: espera

  if (INTERVALO_RELOGIO > 0 && passou(agora, proxRelogio)) {
    atual = TELA_RELOGIO;
    inicioRelogio = agora;
    horaDesenha(true, energiaBateria());
    telaRevela();
  } else if (INTERVALO_COCHILO > 0 && passou(agora, proxCochilo)) {
    rostoMuda(DORMINDO, 900, false);               // fecha os olhos devagar
    energiaBrilho(BRILHO_SONO);
    acordaEm = agora + TEMPO_COCHILO;
  } else if (passou(agora, proxCareta)) {
    rostoMuda(sorteiaCareta());
    voltaNormalEm = agora + random(CARETA_MIN, CARETA_MAX);
  }
}

// ------------------------------------------------------------------
// Troca de telas
// ------------------------------------------------------------------
static void vaiParaRosto() {
  atual = TELA_ROSTO;
  rostoInicia(caraBase());
  rostoRedesenhaTudo(millis());
  energiaBrilho(BRILHO);
  telaRevela();
  uint32_t agora = millis();
  proxRelogio = agora + INTERVALO_RELOGIO;
  proxCareta = agora + random(NORMAL_MIN, NORMAL_MAX);
}

static void abreMenu() {
  atual = TELA_MENU;
  ultimoToqueMenu = millis();
  energiaBrilho(BRILHO);
  menuDesenha();
  telaRevela();
}

static void abreRelogio() {
  atual = TELA_RELOGIO;
  inicioRelogio = millis();
  horaDesenha(true, energiaBateria());
  telaRevela();
}

static void abreEscolha() {
  atual = TELA_ESCOLHA;
  ultimoToqueMenu = millis();
  escolhido = ajustes.fixo ? ajustes.rosto : NORMAL;
  rostoInicia(escolhido);
  rostoRedesenhaTudo(millis());
  escolhaDesenhaControles(escolhido);
  telaRevela();
}

static void abreDataHora() {
  atual = TELA_DATA_HORA;
  ultimoToqueMenu = millis();
  dataHoraAbre();
  dataHoraDesenha();
  telaRevela();
}

static void abreGaleria() {
  atual = TELA_GALERIA;
  itemGaleria = 0;
  galeriaMostra(itemGaleria);
}

// ------------------------------------------------------------------
// Toques em cada tela
// ------------------------------------------------------------------
static void toqueNoRosto(EventoToque ev, uint32_t agora) {
  if (toque.premido) rostoOlhaPara(toque.x, toque.y);
  switch (ev) {
    case TOQUE_COMECOU:
      if (!ajustes.fixo && rostoAtual() == DORMINDO) {   // o primeiro toque só acorda
        acorda(agora);
        toqueIgnoraAteSoltar();
      }
      break;
    case TOQUE_CURTO:
      rostoParaDeOlhar();
      if (ajustes.fixo) {
        rostoPulinho();
      } else {
        rostoMuda((Expressao)((rostoAtual() + 1) % DORMINDO));
        voltaNormalEm = agora + TEMPO_CARA_TOQUE;
        proxCareta = agora + random(NORMAL_MIN, NORMAL_MAX);
      }
      break;
    case TOQUE_LONGO:
      rostoParaDeOlhar();
      abreMenu();
      break;
    case TOQUE_CARINHO:
      if (!ajustes.fixo && rostoAtual() != FELIZ) {
        rostoMuda(FELIZ);
        voltaNormalEm = agora + TEMPO_CARA_TOQUE;
        proxCareta = agora + random(NORMAL_MIN, NORMAL_MAX);
      }
      rostoPulinho();
      break;
    case TOQUE_SOLTOU:
      rostoParaDeOlhar();
      break;
    default:
      break;
  }
}

static void toqueNoMenu(EventoToque ev) {
  if (ev != TOQUE_CURTO) return;
  switch (menuItemEm(toque.x, toque.y)) {
    case ITEM_ALEATORIO:
      ajustes.fixo = false;
      ajustesSalva();
      vaiParaRosto();
      break;
    case ITEM_FIXO:      abreEscolha(); break;
    case ITEM_RELOGIO:   abreRelogio(); break;
    case ITEM_GALERIA:   abreGaleria(); break;
    case ITEM_DATA_HORA: abreDataHora(); break;
    case ITEM_FECHAR:    vaiParaRosto(); break;
    default: break;
  }
}

static void toqueNaEscolha(EventoToque ev) {
  if (ev == TOQUE_LONGO) { abreMenu(); return; }
  if (ev != TOQUE_CURTO) return;
  int r = escolhaToque(toque.x, toque.y);
  if (r == 2) {
    ajustes.fixo = true;
    ajustes.rosto = escolhido;
    ajustesSalva();
    vaiParaRosto();
  } else if (r != 0) {
    escolhido = (Expressao)((escolhido + r + NUM_EXPRESSOES) % NUM_EXPRESSOES);
    rostoMuda(escolhido);
    escolhaDesenhaControles(escolhido);
    escolhaEnviaBarra();
  }
}

static void toqueNaGaleria(EventoToque ev) {
  const int total = galeriaTotal();
  if (ev == TOQUE_LONGO || (ev == TOQUE_CURTO && total == 0)) {
    abreMenu();
  } else if (ev == TOQUE_CURTO) {                   // metade esquerda volta, direita avança
    itemGaleria = (itemGaleria + (toque.x < LARGURA / 2 ? total - 1 : 1)) % total;
    galeriaMostra(itemGaleria);
  }
}

static void trataToque(uint32_t agora) {
  EventoToque ev = toqueLe(agora, toque);
  if (ev == TOQUE_NADA && !toque.premido) return;
  adiaCochilo(agora);
  ultimoToqueMenu = agora;
  switch (atual) {
    case TELA_ROSTO:     toqueNoRosto(ev, agora); break;
    case TELA_RELOGIO:   if (ev == TOQUE_CURTO || ev == TOQUE_LONGO) vaiParaRosto(); break;
    case TELA_MENU:      toqueNoMenu(ev); break;
    case TELA_ESCOLHA:   toqueNaEscolha(ev); break;
    case TELA_DATA_HORA: if (dataHoraToque(ev, toque, agora) != DH_CONTINUA) abreMenu(); break;
    case TELA_GALERIA:   toqueNaGaleria(ev); break;
  }
}

// ------------------------------------------------------------------
static void animaRosto(uint32_t agora) {
  int bat = energiaBateria();
  rostoBateriaFraca(bat >= 0 && bat <= 10);
  uint32_t intervalo = 1000 / (rostoAtual() == DORMINDO ? FPS_SONO : FPS);
  if (agora - ultimoQuadro >= intervalo) {
    ultimoQuadro = agora;
    if (rostoAtualiza(agora)) rostoEnvia();
  }
}

void setup() {
  setCpuFrequencyMhz(CPU_MHZ);
  Serial.begin(115200);
  energiaInicia();
  if (!telaInicia()) {
    Serial.println("ERRO: sem memoria para o sprite da tela");
    tft.fillScreen(TFT_RED);
    while (true) delay(1000);
  }
  energiaBrilho(BRILHO, true);                     // aceso para a calibração
  ajustesCarrega();
  toqueInicia();
  galeriaInicia();
  horaInicia();
  randomSeed(esp_random());

  // liga como uma TV, ainda dormindo, e então abre os olhos
  uint32_t agora = millis();
  rostoInicia(DORMINDO);
  rostoRedesenhaTudo(agora);
  telaRevela(350);
  agora = millis();
  acorda(agora);
  proxRelogio = agora + 20000;                     // primeira vez que mostra a hora
  Serial.printf("BMO pronto. Modo %s. CPU=%d MHz, RAM livre=%u bytes\n",
                ajustes.fixo ? "fixo" : "aleatorio", getCpuFrequencyMhz(), ESP.getFreeHeap());
}

void loop() {
  uint32_t agora = millis();
  if (agora - ultimaLeituraToque >= 20) {
    ultimaLeituraToque = agora;
    trataToque(agora);
  }
  energiaAtualiza(agora);
  agora = millis();                                // trocar de tela leva um tempinho
  const bool menuParado = (int32_t)(agora - ultimoToqueMenu) > (int32_t)TEMPO_MENU;

  switch (atual) {
    case TELA_ROSTO:
      if (!ajustes.fixo) comportamentoAleatorio(agora);
      if (atual == TELA_ROSTO) animaRosto(agora);  // o comportamento pode ter aberto o relógio
      break;
    case TELA_ESCOLHA:
      animaRosto(agora);
      if (menuParado) vaiParaRosto();
      break;
    case TELA_RELOGIO:
      if (horaDesenha(false, energiaBateria())) tela.pushSprite(0, 0);
      if ((int32_t)(agora - inicioRelogio) > (int32_t)TEMPO_RELOGIO) vaiParaRosto();
      break;
    case TELA_MENU:
      if (menuParado) vaiParaRosto();
      break;
    case TELA_DATA_HORA:
      if (dataHoraAtualiza(agora, toque)) {
        dataHoraDesenha();
        tela.pushSprite(0, 0);
      }
      if (menuParado) vaiParaRosto();
      break;
    case TELA_GALERIA:                             // fica na foto/QR até tocar
      break;
  }
  delay(2);
}
