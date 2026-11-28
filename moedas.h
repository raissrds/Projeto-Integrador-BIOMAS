#ifndef MOEDAS_H
#define MOEDAS_H

#include "movimento.h"

#define TAMANHO_MOEDA 24.0f

typedef struct {
    float x;
    float y;
    float tamanho;
    int coletada;
} Moeda;

// Inicializo e libero o som compartilhado pelas fases.
int moedas_audio_iniciar(const char *caminho);
void moedas_audio_finalizar(void);

// Retorno quantas moedas foram coletadas nesta atualização.
int coletar_moedas(
    Personagem personagem,
    Moeda moedas[],
    int quantidade
);

#endif