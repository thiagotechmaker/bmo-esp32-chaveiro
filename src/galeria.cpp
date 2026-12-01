// As fotos ficam na pasta data/fotos do projeto e vão para a placa com
// "Upload Filesystem Image" (pio run -t uploadfs). O texto do QR code vem de
// data/qrcode.txt ou, se não existir, de QR_TEXTO no config.h. A frase embaixo
// do QR vem de data/qrlegenda.txt (opcional).
#include <Arduino.h>
#include <LittleFS.h>
#include <TJpg_Decoder.h>
#include "qrcode.h"                     // gerador de QR code que já vem no ESP32
#include "galeria.h"
#include "tela.h"
#include "config.h"

constexpr int MAX_FOTOS = 40;
static String fotos[MAX_FOTOS];
static int numFotos = 0;
static String textoQR, legendaQR;

static String leTexto(const char* caminho) {
  String s;
  File f = LittleFS.open(caminho);
  if (f) {
    s = f.readString();
    s.trim();
    f.close();
  }
  return s;
}

// A TJpg_Decoder entrega a foto em blocos; cada bloco vai direto para a tela
static bool desenhaBloco(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bloco) {
  if (y >= ALTURA) return false;
  tft.pushImage(x, y, w, h, bloco);
  return true;
}

void galeriaInicia() {
  textoQR = QR_TEXTO;
  if (!LittleFS.begin(false)) {
    Serial.println("Galeria: sem arquivos na placa (envie a pasta data com Upload Filesystem Image).");
    return;
  }
  File pasta = LittleFS.open("/fotos");
  if (pasta && pasta.isDirectory()) {
    for (File f = pasta.openNextFile(); f && numFotos < MAX_FOTOS; f = pasta.openNextFile()) {
      String nome = f.name();
      nome.toLowerCase();
      if (!f.isDirectory() && (nome.endsWith(".jpg") || nome.endsWith(".jpeg"))) fotos[numFotos++] = f.path();
    }
  }
  for (int i = 1; i < numFotos; i++)               // em ordem alfabética
    for (int j = i; j > 0 && fotos[j] < fotos[j - 1]; j--) {
      String tmp = fotos[j]; fotos[j] = fotos[j - 1]; fotos[j - 1] = tmp;
    }
  String s = leTexto("/qrcode.txt");
  if (s.length() > 0) textoQR = s;
  legendaQR = leTexto("/qrlegenda.txt");
  TJpgDec.setCallback(desenhaBloco);
  TJpgDec.setSwapBytes(true);
  Serial.printf("Galeria: %d foto(s)%s\n", numFotos, textoQR.length() ? " + QR code" : "");
}

int galeriaTotal() { return numFotos + (textoQR.length() > 0 ? 1 : 0); }

static void mensagem(const char* titulo, const char* l1, const char* l2, const char* l3) {
  tela.fillSprite(C_FUNDO);
  tela.setTextColor(C_TEXTO);
  tela.setTextDatum(MC_DATUM);
  tela.drawString(titulo, LARGURA / 2, 50, 4);
  tela.drawString(l1, LARGURA / 2, 105, 2);
  tela.drawString(l2, LARGURA / 2, 130, 2);
  tela.drawString(l3, LARGURA / 2, 155, 2);
  tela.drawString("Segure para voltar ao menu", LARGURA / 2, 215, 2);
  tela.setTextDatum(TL_DATUM);
  tela.pushSprite(0, 0);
}

static void mostraFoto(const String& caminho) {
  uint16_t w = 0, h = 0;
  if (TJpgDec.getFsJpgSize(&w, &h, caminho, LittleFS) != JDR_OK || w == 0) {
    mensagem("Foto invalida", caminho.c_str(), "Use JPEG comum (nao progressivo),", "de preferencia 320 x 240");
    return;
  }
  uint8_t escala = 1;                               // fotos grandes são reduzidas 2, 4 ou 8 vezes
  while (escala < 8 && (w / escala > LARGURA || h / escala > ALTURA)) escala *= 2;
  TJpgDec.setJpgScale(escala);
  tft.fillScreen(TFT_BLACK);
  TJpgDec.drawFsJpg((LARGURA - w / escala) / 2, (ALTURA - h / escala) / 2, caminho, LittleFS);
}

// Chamada pelo gerador assim que o QR code fica pronto
static void desenhaQR(esp_qrcode_handle_t qr) {
  const int n = esp_qrcode_get_size(qr);
  const int legenda = 24;
  const int margem = 2;                             // borda branca em volta (em quadradinhos)
  int lado = min(LARGURA - 20, ALTURA - legenda - 4);
  int mod = lado / (n + 2 * margem);
  if (mod < 1) mod = 1;
  lado = mod * (n + 2 * margem);
  const int x0 = (LARGURA - lado) / 2, y0 = (ALTURA - legenda - lado) / 2;
  tela.fillSprite(C_FUNDO);
  tela.fillRect(x0, y0, lado, lado, C_DENTES);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++)
      if (esp_qrcode_get_module(qr, x, y))
        tela.fillRect(x0 + (x + margem) * mod, y0 + (y + margem) * mod, mod, mod, C_CONTORNO);
  String legendaTxt = legendaQR;
  if (legendaTxt.length() == 0)                     // sem legenda: código Pix vira só "Pix"
    legendaTxt = textoQR.startsWith("000201") ? String("Pix") : textoQR;
  if (legendaTxt.length() > 40) legendaTxt = legendaTxt.substring(0, 37) + "...";
  tela.setTextColor(C_TEXTO);
  tela.setTextDatum(MC_DATUM);
  tela.drawString(legendaTxt, LARGURA / 2, ALTURA - legenda / 2, 2);
  tela.setTextDatum(TL_DATUM);
  tela.pushSprite(0, 0);
}

static void mostraQR() {
  esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
  cfg.display_func = desenhaQR;
  cfg.max_qrcode_version = 15;                      // até ~500 caracteres
  cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;        // tela é limpa: menos correção = quadradinhos maiores
  if (esp_qrcode_generate(&cfg, textoQR.c_str()) != ESP_OK)
    mensagem("QR code", "Texto grande demais para o QR code.", "Use ate uns 500 caracteres", "em data/qrcode.txt");
}

void galeriaMostra(int i) {
  if (galeriaTotal() == 0) {
    mensagem("Sem fotos nem QR code", "Coloque fotos JPEG em data/fotos", "e o texto do QR em data/qrcode.txt,", "depois envie com Upload Filesystem Image");
    return;
  }
  if (i < numFotos) mostraFoto(fotos[i]);
  else mostraQR();
}
