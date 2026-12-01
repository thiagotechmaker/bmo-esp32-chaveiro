// Fotos (JPEG em /fotos na memória flash) e QR code
#pragma once

void galeriaInicia();        // monta o sistema de arquivos e procura as fotos e o texto do QR
int  galeriaTotal();         // quantidade de fotos + 1 se houver QR code
void galeriaMostra(int i);   // mostra o item i (ou instruções se não houver nada)
