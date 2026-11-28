#include <stdio.h>

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

#include "cards.h"

// Uso o mesmo cálculo para desenhar o card e interpretar os cliques.
static int calcular_area(
    const CardInicial *card,
    int largura_janela,
    int altura_janela,
    float *x,
    float *y,
    float *largura,
    float *altura
) {
    if (card->imagem == NULL ||
        largura_janela <= 0 ||
        altura_janela <= 0) {
        return 0;
    }

    float w = al_get_bitmap_width(card->imagem);
    float h = al_get_bitmap_height(card->imagem);

    float sx = largura_janela / w;
    float sy = altura_janela / h;
    float escala = (sx < sy ? sx : sy) * 0.94f;

    *largura = w * escala;
    *altura = h * escala;

    *x = (largura_janela - *largura) / 2;
    *y = (altura_janela - *altura) / 2;

    return 1;
}

int card_carregar(CardInicial *card, const char *caminho) {
    *card = (CardInicial){0};

    card->imagem = al_load_bitmap(caminho);

    if (card->imagem == NULL) {
        fprintf(stderr, "Erro ao carregar %s\n", caminho);
        return 0;
    }

    card->aberto = 1;
    return 1;
}

void card_desenhar(
    const CardInicial *card,
    int largura_janela,
    int altura_janela
) {
    if (!card->aberto) return;

    float x, y, largura, altura;

    if (!calcular_area(
            card,
            largura_janela,
            altura_janela,
            &x, &y, &largura, &altura
        )) {
        return;
    }

    ALLEGRO_TRANSFORM anterior, identidade;

    al_copy_transform(&anterior, al_get_current_transform());
    al_identity_transform(&identidade);
    al_use_transform(&identidade);

    // Escureço o cenário antes de desenhar o card.
    al_draw_filled_rectangle(
        0, 0,
        largura_janela, altura_janela,
        al_map_rgba(0, 0, 0, 160)
    );

    al_draw_scaled_bitmap(
        card->imagem,
        0, 0,
        al_get_bitmap_width(card->imagem),
        al_get_bitmap_height(card->imagem),
        x, y,
        largura, altura,
        0
    );

    al_use_transform(&anterior);
}

int card_processar_clique(
    CardInicial *card,
    int mouse_x,
    int mouse_y,
    int largura_janela,
    int altura_janela
) {
    if (!card->aberto) return 0;

    float x, y, largura, altura;

    if (!calcular_area(
            card,
            largura_janela,
            altura_janela,
            &x, &y, &largura, &altura
        )) {
        return 0;
    }

    float u = (mouse_x - x) / largura;
    float v = (mouse_y - y) / altura;

    // Reconheço o botão Iniciar expedição do card do Cerrado.
    if (u >= 0.215f && u <= 0.780f &&
        v >= 0.745f && v <= 0.865f) {
        card->aberto = 0;
        return 1;
    }

    return 0;
}

void card_destruir(CardInicial *card) {
    if (card->imagem != NULL) {
        al_destroy_bitmap(card->imagem);
    }

    *card = (CardInicial){0};
}