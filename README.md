# BMO chaveiro (ESP32)

Um BMO de **Hora de Aventura** do tamanho de um chaveiro: uma telinha de 2,4" com o rosto dele animado, que faz caretas, mostra a hora, guarda fotos e um QR code. Feito com um ESP32 e uma tela TFT touch ILI9341.

> Projeto de fã, sem relação oficial com Hora de Aventura ou Cartoon Network.

<p align="center">
  <img src="docs/bmo.gif" width="280" alt="BMO ligado: rosto animado, relógio, toque na tela e o menu abrindo">
</p>

O BMO montado numa [caixa impressa em 3D](#caixa-impressa-em-3d) (o arquivo está aqui para baixar):

| Relógio | Lateral | Menu | USB-C |
|:---:|:---:|:---:|:---:|
| <img src="docs/frente-relogio.jpg" width="180" alt="Frente do BMO mostrando o relógio"> | <img src="docs/lateral.jpg" width="180" alt="Lateral da caixa com BMO escrito"> | <img src="docs/menu.jpg" width="180" alt="Menu na tela do BMO"> | <img src="docs/usb-c.jpg" width="180" alt="Entrada USB-C no topo, ao lado da argola"> |

## O que ele faz

- **Rosto animado sem piscar a tela:** pisca, olha em volta, respira e fala. As caras se transformam uma na outra com uma animação.
- **9 caras** baseadas nas expressões do BMO da série: normal, sorriso, feliz, surpreso, piscadela, confuso, triste, bravo e neutro. Ainda tem a de dormindo.
- **Modo aleatório:** ele vive sozinho. Faz caretas, mostra a hora a cada minuto e tira cochilos com "zZ".
- **Modo rosto fixo:** você escolhe uma cara e ela fica, ainda animada.
- **Touch:** toque troca a cara, arrastar o dedo é carinho (ele fica feliz e pula) e os olhos seguem o dedo.
- **Menu:** rostos aleatórios, rosto fixo, relógio, fotos e QR code, data e hora.
- **Fotos e QR code:** mostra suas fotos JPEG e um QR code, que pode ser um link ou um Pix.
- **Hora:** pelo Wi-Fi (só ao ligar, depois desliga o Wi-Fi), ajustada pelo menu ou, sem nenhum dos dois, aproximada a partir da hora da compilação.

## Peças

| Peça | Observação |
|---|---|
| ESP32 DevKit (ESP-WROOM-32) | O projeto usa a placa `esp32dev` |
| Tela TFT 2,4" SPI ILI9341 240x320 com touch XPT2046 | Lógica de 3,3 V (ex.: módulo MSP2401) |
| Bateria Li-ion 1 célula (3,7 V) | |
| Módulo carregador TP4056 com proteção | |
| Regulador 3,3 V de baixa queda (HT7333, MCP1700, ME6211) ou boost 5 V | Veja "Alimentação" |
| Chave liga/desliga | |
| Caixa impressa em 3D | [Veja abaixo](#caixa-impressa-em-3d) |

## Caixa impressa em 3D

<p align="center">
  <img src="docs/caixa-3d.png" width="640" alt="Prévia das peças do STL: a frente com os botões em relevo, o corpo com BMO na lateral e quatro peças pequenas de canto">
</p>

### [⬇️ Baixar o STL](https://github.com/thiagotechmaker/bmo-esp32-chaveiro/raw/main/3d/bmo-chaveiro.stl)

Também dá para [girar o modelo em 3D aqui no GitHub](3d/bmo-chaveiro.stl) antes de baixar.

| Peça | Medidas (mm) | Detalhes |
|---|---|---|
| Frente | 85 x 110 x 4 | Janela da tela e botões em relevo |
| Corpo | 90,2 x 114,7 x 42,5 | Argola do chaveiro, nome BMO e furos nas laterais, abertura do USB-C e um recorte retangular no topo |
| 4 peças pequenas | 4,7 x 4,7 x 3 cada | Peças de canto |

- As medidas estão em milímetros.
- **Todas as peças vêm no mesmo arquivo, lado a lado.** O conjunto tem 272 mm de largura, maior que a mesa de muitas impressoras. No fatiador, use **Dividir em objetos** (*Split to objects*) e organize as peças em quantas mesas precisar.

## Ligações

### Tela e touch

| Pino do módulo | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO 5 |
| RESET | GPIO 4 |
| DC (RS) | GPIO 2 |
| SDI (MOSI) | GPIO 23 |
| SCK | GPIO 18 |
| SDO (MISO) | GPIO 19 |
| LED | 3V3 (ou GPIO 32 com PWM, veja abaixo) |
| T_CLK | GPIO 18 (mesmo fio do SCK) |
| T_DIN | GPIO 23 (mesmo fio do MOSI) |
| T_DO | GPIO 19 (mesmo fio do MISO) |
| T_CS | GPIO 21 |
| T_IRQ | sem ligação |

Os pinos ficam no [`platformio.ini`](platformio.ini) (`build_flags`).

### Opcionais

Ative no [`src/config.h`](src/config.h) trocando o `-1` pelo número do pino.

| Função | Pino sugerido | Constante |
|---|---|---|
| Brilho por PWM (escurece no cochilo) | GPIO 32 → pino LED da tela | `PINO_BACKLIGHT` |
| Nível da bateria (aparece no relógio) | GPIO 35, com divisor 100k + 100k | `PINO_BATERIA` |

### Alimentação

- **Não ligue a bateria direto no pino 3V3.** Com a bateria cheia são 4,2 V, e isso queima o ESP32.
- **Não ligue no VIN da DevKit.** O regulador dela precisa de uns 4,5 V para funcionar.
- Os caminhos que funcionam são:
  - TP4056 → chave → regulador de 3,3 V de baixa queda → pino 3V3.
  - Ou TP4056 → chave → boost de 5 V → pino VIN.
- Ao gravar pelo USB, desligue a chave da bateria.

## Como compilar e gravar

Use o [PlatformIO](https://platformio.org/) (extensão do VS Code). As bibliotecas (TFT_eSPI e TJpg_Decoder) são baixadas sozinhas.

```bash
pio run -t upload      # firmware
pio run -t uploadfs    # fotos e QR code (pasta data)
```

Se a gravação travar em `Connecting...`, segure o botão **BOOT** da placa até começar a gravar. Depois, se ela não iniciar, aperte **EN**.

## Fotos e QR code

- **Fotos:** coloque arquivos `.jpg` em [`data/fotos`](data/fotos). O ideal é 320x240, em JPEG comum (não progressivo). Elas aparecem em ordem alfabética.
- **QR code:** o texto do QR fica em [`data/qrcode.txt`](data/qrcode.txt). Pode ser um link ou um código Pix "copia e cola".
  - O QR deste repositório é o **Pix do autor**. Troque pelo seu.
- **Legenda:** a frase embaixo do QR fica em [`data/qrlegenda.txt`](data/qrlegenda.txt), que é opcional.
- **Enviar:** depois de mudar a pasta `data`, rode `pio run -t uploadfs`.

## Como usar

| No rosto | O que acontece |
|---|---|
| Segurar | Abre o menu |
| Toque curto | Próxima cara (no modo fixo: um pulinho) |
| Arrastar o dedo | Carinho: fica feliz e pula |
| Dedo na tela | Os olhos seguem o dedo |
| Tocar durante o cochilo | Acorda |

No menu:
- **Rostos aleatórios:** liga o modo automático.
- **Rosto fixo:** toque nas laterais para trocar e em **Escolher** para confirmar.
- **Relógio:** mostra a hora.
- **Fotos e QR code:** toque à direita para avançar, à esquerda para voltar e segure para sair.
- **Data e hora:** escolha o campo e mude com `-` e `+` (segurar repete rápido). **OK** salva.
- O "X" fecha o menu. Ele também fecha sozinho depois de 30 s sem toque.

O modo e o rosto escolhidos ficam salvos mesmo desligando.

### Calibrar o touch

Na primeira vez que liga, ele pede a calibração: toque na tela com uma caneta e depois em cada canto marcado.

Para refazer:
1. Encoste o **dedo** na tela e reinicie a placa (botão EN).
2. Quando aparecer "Calibrar o touch", solte.
3. Toque com a caneta e siga os cantos.

## Configuração

Tudo fica em [`src/config.h`](src/config.h):

- **Wi-Fi:** `WIFI_SSID` e `WIFI_SENHA`, só para acertar a hora.
- **Fuso:** `FUSO_HORARIO`.
- **Cores e posição do rosto.**
- **Tempos:** caretas, relógio e cochilo.
- **Bateria e animação:** `CPU_MHZ` (80 economiza bateria, 160 deixa a animação mais lisa), `FPS` e brilho.
- **Tela:** `ROTACAO` e `INVERTER_CORES`.

Para mudar uma cara, edite a linha dela na tabela `POSES` em [`src/rosto.cpp`](src/rosto.cpp).

## Problemas comuns

| Sintoma | O que fazer |
|---|---|
| Tela toda branca | Fiação: confira CS, DC, RESET, MOSI e SCK |
| Cores em negativo | `INVERTER_CORES = true` |
| Vermelho e azul trocados | Adicione `-D TFT_RGB_ORDER=TFT_RGB` no `platformio.ini` |
| Rosto de cabeça para baixo | `ROTACAO = 3` |
| "Touch travado" ao ligar | O touch está apertando sozinho: veja se nada pressiona a tela e se o T_CS está no GPIO 21. Se continuar, desligue o SDO da tela e deixe só o T_DO no GPIO 19 |
| Toques fora do lugar | Refaça a calibração |
| A hora volta errada ao religar | Sem bateria de relógio, a hora se perde. Configure o Wi-Fi ou use um módulo DS3231 |

A serial (115200) mostra um diagnóstico ao ligar: se a tela responde, se o touch está ok e quantas fotos foram encontradas.

## Estrutura do código

| Arquivo | O que faz |
|---|---|
| `src/main.cpp` | Telas, comportamento e o que cada toque faz |
| `src/rosto.cpp` | Caras, animações e desenho do rosto |
| `src/tela.cpp` | Tela, paleta de cores, efeito de "TV ligando" e botões |
| `src/toque.cpp` | Touch: calibração e gestos |
| `src/menu.cpp` | Menu e escolha do rosto fixo |
| `src/datahora.cpp` | Ajuste de data e hora |
| `src/galeria.cpp` | Fotos e QR code |
| `src/relogio.cpp` | Hora (Wi-Fi) e tela do relógio |
| `src/energia.cpp` | Brilho e bateria |
| `src/ajustes.cpp` | Modo e rosto salvos na memória |
| `src/config.h` | Tudo o que dá para configurar |

O rosto é desenhado num sprite de 4 bits (16 cores, 38 KB de RAM) e só a área que mudou vai para a tela, por isso a animação não pisca.
