#ifndef BIOMAS_MOVIMENTO_H
#define BIOMAS_MOVIMENTO_H

#define ALTURA_MUNDO 600.0f
#define CHAO_Y 550.0f

// Guardo a posição, as dimensões e o movimento da personagem.
typedef struct {
    float x;
    float y;
    float largura;
    float altura;
    float velocidade_y;
    int apoiado;
} Personagem;

// Guardo a posição e as dimensões de cada obstáculo.
typedef struct {
    float x;
    float y;
    float largura;
    float altura;
} Objeto;

void atualizar_movimento(
    Personagem *p,
    const Objeto objetos[],
    int quantidade_objetos,
    int esquerda,
    int direita,
    float largura_mundo
);

int verificar_contato(
    Personagem p,
    Objeto objeto
);

#endif