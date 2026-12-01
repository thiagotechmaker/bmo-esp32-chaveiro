#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include "relogio.h"
#include "tela.h"
#include "config.h"

static bool horaDefinida = false;   // já tem alguma hora
static bool horaCerta = false;      // veio da internet
static volatile bool sincronizando = false;
static int ultimoSegundo = -1;

// Sem internet: usa a data/hora em que o firmware foi compilado (aproximada)
static void horaDaCompilacao() {
  const char* meses = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char m[4] = {0};
  int d, a, h, mi, s;
  sscanf(__DATE__, "%3s %d %d", m, &d, &a);
  sscanf(__TIME__, "%d:%d:%d", &h, &mi, &s);
  struct tm t = {};
  t.tm_year = a - 1900;
  t.tm_mon = (strstr(meses, m) - meses) / 3;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  t.tm_sec = s;
  t.tm_isdst = -1;
  struct timeval tv = {mktime(&t), 0};
  settimeofday(&tv, nullptr);
}

// Roda numa tarefa separada: o BMO continua animado enquanto conecta
static void tarefaSincroniza(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  uint32_t inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000) vTaskDelay(pdMS_TO_TICKS(200));
  if (WiFi.status() == WL_CONNECTED) {
    configTzTime(FUSO_HORARIO, "pool.ntp.org", "time.google.com");
    struct tm t;
    if (getLocalTime(&t, 10000)) horaCerta = horaDefinida = true;
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);                             // Wi-Fi gasta muita bateria
  Serial.printf("Hora pela internet: %s\n", horaCerta ? "ok" : "falhou");
  sincronizando = false;
  vTaskDelete(nullptr);
}

void horaInicia() {
  setenv("TZ", FUSO_HORARIO, 1);
  tzset();
  if (!horaDefinida) {
    horaDaCompilacao();
    horaDefinida = true;
  }
  if (!horaCerta && strlen(WIFI_SSID) > 0) {
    sincronizando = true;
    xTaskCreate(tarefaSincroniza, "hora", 6144, nullptr, 1, nullptr);
  }
}

static void desenhaBateria(int pct) {
  const int x = 272, y = 12;
  tela.drawRect(x, y, 28, 14, C_TEXTO);
  tela.fillRect(x + 28, y + 4, 3, 6, C_TEXTO);
  int w = (24 * pct + 50) / 100;
  if (w > 0) tela.fillRect(x + 2, y + 2, w, 10, pct <= 15 ? C_ALERTA : C_TEXTO);
  char txt[6];
  snprintf(txt, sizeof(txt), "%d%%", pct);
  tela.setTextDatum(MR_DATUM);
  tela.drawString(txt, x - 6, y + 7, 2);
}

bool horaDesenha(bool forcar, int bateriaPct) {
  static const char* DIAS[]  = {"dom", "seg", "ter", "qua", "qui", "sex", "sab"};
  static const char* MESES[] = {"jan", "fev", "mar", "abr", "mai", "jun",
                                "jul", "ago", "set", "out", "nov", "dez"};
  time_t agora = time(nullptr);
  struct tm t;
  localtime_r(&agora, &t);
  if (!forcar && t.tm_sec == ultimoSegundo) return false;
  ultimoSegundo = t.tm_sec;

  tela.fillSprite(C_FUNDO);
  tela.setTextColor(C_TEXTO);

  // horas e minutos em 7 segmentos, com os dois-pontos piscando
  char hh[3], mm[3];
  snprintf(hh, sizeof(hh), "%02d", t.tm_hour);
  snprintf(mm, sizeof(mm), "%02d", t.tm_min);
  const int cy = 100, folga = 14;
  tela.setTextSize(2);
  if (2 * tela.textWidth("00", 7) + 2 * folga > LARGURA - 10) tela.setTextSize(1);
  tela.setTextDatum(MR_DATUM);
  tela.drawString(hh, LARGURA / 2 - folga, cy, 7);
  tela.setTextDatum(ML_DATUM);
  tela.drawString(mm, LARGURA / 2 + folga, cy, 7);
  tela.setTextSize(1);
  if (t.tm_sec % 2 == 0) {
    tela.fillRect(LARGURA / 2 - 4, cy - 22, 8, 8, C_TEXTO);
    tela.fillRect(LARGURA / 2 - 4, cy + 14, 8, 8, C_TEXTO);
  }

  char linha[24];
  snprintf(linha, sizeof(linha), "%s, %d de %s", DIAS[t.tm_wday], t.tm_mday, MESES[t.tm_mon]);
  tela.setTextDatum(MC_DATUM);
  tela.drawString(linha, LARGURA / 2, 182, 4);
  if (!horaCerta) tela.drawString(sincronizando ? "acertando a hora..." : "hora aproximada", LARGURA / 2, 216, 2);
  if (bateriaPct >= 0) desenhaBateria(bateriaPct);
  tela.setTextDatum(TL_DATUM);
  return true;
}

void horaLe(struct tm& t) {
  time_t agora = time(nullptr);
  localtime_r(&agora, &t);
}

void horaDefine(const struct tm& t) {
  struct tm copia = t;
  copia.tm_isdst = -1;
  struct timeval tv = {mktime(&copia), 0};
  settimeofday(&tv, nullptr);
  horaDefinida = horaCerta = true;               // acertada pela pessoa: não é mais "aproximada"
  ultimoSegundo = -1;
}
