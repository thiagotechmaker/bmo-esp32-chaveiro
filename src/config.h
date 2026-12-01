// ===================================================================
//  BMO chaveiro - CONFIGURAÇÃO (edite aqui)
//  Pinos da tela e do touch ficam no platformio.ini (build_flags).
// ===================================================================
#pragma once
#include <stdint.h>

// ---------- Wi-Fi (só para acertar a hora; desliga logo depois) ----------
constexpr const char* WIFI_SSID    = "";        // vazio = sem Wi-Fi (usa a hora da compilação)
constexpr const char* WIFI_SENHA   = "";
constexpr const char* FUSO_HORARIO = "<-03>3";  // Brasília (UTC-3)

// ---------- Pinos opcionais (-1 = não usado) ----------
constexpr int   PINO_BACKLIGHT  = -1;   // PWM do backlight; escurece no cochilo (sugestão: 32)
constexpr int   PINO_BATERIA    = -1;   // bateria por divisor 100k/100k (sugestão: 35)
constexpr float DIVISOR_BATERIA = 2.0f; // (R1 + R2) / R2

// ---------- Tela ----------
constexpr int  ROTACAO        = 1;      // 1 ou 3 = paisagem 320x240
constexpr bool INVERTER_CORES = false;  // cores em "negativo"? mude para true
// Vermelho e azul trocados? adicione -D TFT_RGB_ORDER=TFT_RGB (ou TFT_BGR) no platformio.ini

// ---------- Energia ----------
constexpr int     CPU_MHZ       = 80;     // 80 economiza bateria; 160 deixa a animação mais lisa
constexpr int     FPS           = 25;     // quadros por segundo acordado
constexpr int     FPS_SONO      = 8;      // quadros por segundo dormindo
constexpr uint8_t BRILHO        = 200;    // 0-255 acordado
constexpr uint8_t BRILHO_SONO   = 25;     // 0-255 cochilando
constexpr bool    PWM_INVERTIDO = false;  // true se o transistor inverter o sinal (ex.: PNP)

// ---------- Cores (R, G, B) ----------
struct RGB { uint8_t r, g, b; };
constexpr RGB COR_FUNDO    = {160, 225, 195};  // verde-água da tela do BMO
constexpr RGB COR_CONTORNO = {  0,   0,   0};  // olhos e contorno da boca
constexpr RGB COR_BOCA     = { 55, 165, 105};  // interior da boca
constexpr RGB COR_LINGUA   = {120, 215, 150};
constexpr RGB COR_DENTES   = {255, 255, 255};
constexpr RGB COR_TEXTO    = { 10,  70,  50};  // relógio e "zZ"
constexpr RGB COR_BOCHECHA = {245, 150, 170};
constexpr RGB COR_LAGRIMA  = { 90, 170, 245};
constexpr RGB COR_ALERTA   = {220,  50,  50};  // bateria fraca

// ---------- Posição do rosto (tela 320x240) ----------
constexpr int OLHO_X_ESQ = 95, OLHO_X_DIR = 225, OLHO_Y = 95;
constexpr int BOCA_X = 160, BOCA_Y = 145;       // BOCA_Y = linha de cima da boca

// ---------- Tempos e comportamento (ms) ----------
constexpr uint32_t PISCA_MIN = 2500, PISCA_MAX = 5500;
constexpr uint32_t FALA_MIN  = 7000, FALA_MAX  = 14000;
constexpr uint32_t TEMPO_TRANSICAO   = 280;     // troca de cara
constexpr uint32_t NORMAL_MIN = 6000, NORMAL_MAX = 15000;  // na cara normal entre uma careta e outra
constexpr uint32_t CARETA_MIN = 3000, CARETA_MAX = 6000;   // quanto tempo cada careta dura
constexpr uint32_t INTERVALO_RELOGIO = 60000;   // mostra a hora a cada 1 min (0 = nunca)
constexpr uint32_t TEMPO_RELOGIO     = 5000;    // quanto tempo a hora fica na tela
constexpr uint32_t INTERVALO_COCHILO = 600000;  // tira um cochilo a cada 10 min (0 = nunca)
constexpr uint32_t TEMPO_COCHILO     = 40000;   // duração do cochilo

// ---------- Touch ----------
constexpr uint32_t TEMPO_TOQUE_LONGO = 700;     // segurar = menu
constexpr uint32_t TEMPO_CARA_TOQUE  = 10000;   // cara escolhida no toque dura isso
constexpr uint32_t PAUSA_COCHILO     = 120000;  // não cochila até 2 min depois do último toque
constexpr int      DIST_CARINHO      = 60;      // px arrastando o dedo = carinho

// ---------- Menu, fotos e QR code ----------
constexpr uint32_t TEMPO_MENU = 30000;          // menu parado sem toque volta ao rosto
constexpr const char* QR_TEXTO = "";            // texto do QR se não houver data/qrcode.txt (vazio = sem QR)
