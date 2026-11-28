#include <stdio.h>

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

#include "fase.h"

#define DURACAO_BRILHO 0.40

// Arredondo as posições para reduzir as tremidas.
static int pixel(float valor) {
    return (int)(valor + 0.5f);
}

// Localizo a parte visível de cada textura.
static int carregar_textura(Textura *t, const char *caminho) {
    t->imagem = al_load_bitmap(caminho);

    if (t->imagem == NULL) {
        fprintf(stderr, "Erro ao carregar %s\n", caminho);
        return 0;
    }

    int largura = al_get_bitmap_width(t->imagem);
    int altura = al_get_bitmap_height(t->imagem);

    int esquerda = largura;
    int direita = -1;
    int cima = altura;
    int baixo = -1;

    if (al_lock_bitmap(
            t->imagem,
            ALLEGRO_PIXEL_FORMAT_ANY,
            ALLEGRO_LOCK_READONLY
        ) == NULL) {
        fprintf(stderr, "Erro ao acessar %s\n", caminho);
        return 0;
    }

    for (int y = 0; y < altura; y++) {
        for (int x = 0; x < largura; x++) {
            unsigned char r, g, b, a;

            al_unmap_rgba(
                al_get_pixel(t->imagem, x, y),
                &r, &g, &b, &a
            );

            if (a >= 128) {
                if (x < esquerda) esquerda = x;
                if (x > direita) direita = x;
                if (y < cima) cima = y;
                if (y > baixo) baixo = y;
            }
        }
    }

    al_unlock_bitmap(t->imagem);

    if (direita < esquerda || baixo < cima) {
        fprintf(stderr, "Imagem sem conteudo: %s\n", caminho);
        return 0;
    }

    t->x = esquerda;
    t->y = cima;
    t->largura = direita - esquerda + 1;
    t->altura = baixo - cima + 1;

    return 1;
}

// Desenho a textura dentro das dimensões do objeto.
static void desenhar_textura(
    const Textura *t,
    float x,
    float y,
    float largura,
    float altura,
    ALLEGRO_COLOR cor
) {
    al_draw_tinted_scaled_bitmap(
        t->imagem, cor,
        t->x, t->y,
        t->largura, t->altura,
        x, y,
        largura, altura,
        0
    );
}

// Mantenho a câmera dentro dos limites do cenário.
static float limitar_camera(
    float camera,
    float largura_fase,
    float largura_visivel
) {
    float limite = largura_fase - largura_visivel;

    if (limite < 0) limite = 0;
    if (camera < 0) camera = 0;
    if (camera > limite) camera = limite;

    return camera;
}

// Adiciono uma moeda sem ultrapassar o tamanho do vetor.
static void adicionar_moeda(
    Fase *f,
    float centro_x,
    float y
) {
    if (f->quantidade_moedas >= MAX_MOEDAS) return;

    Moeda *moeda = &f->moedas[f->quantidade_moedas];

    moeda->x = centro_x - TAMANHO_MOEDA / 2;
    moeda->y = y;
    moeda->tamanho = TAMANHO_MOEDA;
    moeda->coletada = 0;

    f->quantidade_moedas++;
}

// Desenho pequenos pixels dourados na posição original da moeda.
static void desenhar_brilhos(
    const Fase *f,
    float escala,
    int deslocamento,
    double agora
) {
    static const float direcoes[8][2] = {
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1},
        {-0.7f, -0.7f},
        {0.7f, -0.7f},
        {-0.7f, 0.7f},
        {0.7f, 0.7f}
    };

    for (int i = 0; i < f->quantidade_moedas; i++) {
        if (!f->brilho_ativo[i]) continue;

        float t = (float)(
            (agora - f->inicio_brilho[i]) / DURACAO_BRILHO
        );

        if (t < 0 || t >= 1) continue;

        float a = 1 - t;

        float centro_x =
            f->moedas[i].x + f->moedas[i].tamanho / 2;

        float centro_y =
            f->moedas[i].y + f->moedas[i].tamanho / 2;

        float distancia = 5 + 25 * t;
        float subida = 14 * t;

        int lado = pixel((4 - 2 * t) * escala);
        if (lado < 1) lado = 1;

        ALLEGRO_COLOR dourado = al_map_rgba_f(
            a, 0.76f * a, 0.12f * a, a
        );

        ALLEGRO_COLOR claro = al_map_rgba_f(
            a, 0.96f * a, 0.65f * a, a
        );

        // Espalho os pixels em oito direções.
        for (int j = 0; j < 8; j++) {
            int x = pixel(
                (centro_x + direcoes[j][0] * distancia) * escala
            ) - deslocamento - lado / 2;

            int y = pixel(
                (centro_y + direcoes[j][1] * distancia - subida)
                * escala
            ) - lado / 2;

            al_draw_filled_rectangle(
                x, y,
                x + lado, y + lado,
                j % 2 == 0 ? claro : dourado
            );
        }

        // Desenho uma estrela central na primeira metade do efeito.
        if (t < 0.5f) {
            int x = pixel(centro_x * escala) - deslocamento;
            int y = pixel((centro_y - subida) * escala);

            int raio = pixel((6 - 8 * t) * escala);
            int espessura = pixel(2 * escala);

            if (raio < 1) raio = 1;
            if (espessura < 1) espessura = 1;

            al_draw_filled_rectangle(
                x - raio, y - espessura,
                x + raio, y + espessura,
                claro
            );

            al_draw_filled_rectangle(
                x - espessura, y - raio,
                x + espessura, y + raio,
                claro
            );
        }
    }
}

// Desenho o contador fixo na tela.
static void desenhar_contador(const Fase *f, float escala) {
    ALLEGRO_TRANSFORM anterior, t;

    al_copy_transform(&anterior, al_get_current_transform());
    al_identity_transform(&t);
    al_scale_transform(&t, 2 * escala, 2 * escala);
    al_use_transform(&t);

    al_draw_filled_rectangle(
        6, 6, 164, 34,
        al_map_rgba(20, 35, 20, 230)
    );

    desenhar_textura(
        &f->textura_moeda,
        10, 11, 18, 18,
        al_map_rgb(255, 255, 255)
    );

    al_draw_textf(
        f->fonte,
        al_map_rgb(255, 230, 130),
        35, 16, 0,
        "Moedas: %d/%d",
        f->moedas_coletadas,
        f->quantidade_moedas
    );

    al_use_transform(&anterior);
}

// Mostro a conclusão do último bioma disponível.
static void desenhar_conclusao(
    const Fase *f,
    int largura,
    int altura,
    float escala
) {
    al_draw_filled_rectangle(
        0, 0, largura, altura,
        al_map_rgba(0, 0, 0, 180)
    );

    ALLEGRO_TRANSFORM anterior, t;
    al_copy_transform(&anterior, al_get_current_transform());

    float fator = 2 * escala;
    float cx = largura / fator / 2;
    float cy = altura / fator / 2;

    al_identity_transform(&t);
    al_scale_transform(&t, fator, fator);
    al_use_transform(&t);

    al_draw_filled_rectangle(
        cx - 210, cy - 65,
        cx + 210, cy + 65,
        al_map_rgb(245, 219, 160)
    );

    ALLEGRO_COLOR texto = al_map_rgb(65, 35, 15);
    const char *titulo;

    if (f->bioma == BIOMA_AMAZONIA) {
        titulo = "AMAZONIA CONCLUIDA!";
    } else if (f->bioma == BIOMA_CAATINGA) {
        titulo = "CAATINGA CONCLUIDA!";
    } else if (f->bioma == BIOMA_CERRADO) {
        titulo = "CERRADO CONCLUIDO!";
    } else {
        titulo = "PANTANAL CONCLUIDO!";
    }

    al_draw_text(
        f->fonte, texto,
        cx, cy - 45,
        ALLEGRO_ALIGN_CENTRE,
        titulo
    );

    al_draw_text(
        f->fonte, texto,
        cx, cy - 20,
        ALLEGRO_ALIGN_CENTRE,
        "Todas as moedas foram coletadas."
    );

    al_draw_text(
        f->fonte, texto,
        cx, cy - 5,
        ALLEGRO_ALIGN_CENTRE,
        "Desafio respondido corretamente."
    );

    al_draw_textf(
        f->fonte, texto,
        cx, cy + 15,
        ALLEGRO_ALIGN_CENTRE,
        "Moedas: %d/%d",
        f->moedas_coletadas,
        f->quantidade_moedas
    );

    al_use_transform(&anterior);
}

int fase_carregar(
    Fase *f,
    ALLEGRO_FONT *fonte,
    Bioma bioma
) {
    if (bioma != BIOMA_AMAZONIA &&
        bioma != BIOMA_CAATINGA &&
        bioma != BIOMA_PANTANAL &&
        bioma != BIOMA_CERRADO) {
        return 0;
    }

    *f = (Fase){0};

    f->fonte = fonte;
    f->bioma = bioma;
    f->estado = APRESENTACAO;

    // Preservo os índices dos biomas que já estavam funcionando.
    const char *titulos[] = {
        "Amazonia",
        "Caatinga",
        "Pantanal",
        "Cerrado"
    };

    const char *pastas[] = {
        "imagens/amazonia",
        "imagens/caatinga",
        "imagens/pantanal",
        "imagens/cerrado"
    };

    const char *nomes[4][3] = {
        {"selva.png", "floresta.png", "rio.png"},
        {"caatinga01.png", "caatinga02.png", "caatinga03.png"},
        {"pantanal1.png", "pantanal2.png", "pantanal3.png"},
        {"cerrado1.png", "cerrado2.png", "cerrado3.png"}
    };

    f->nome = titulos[bioma];
    const char *pasta = pastas[bioma];

    // Preservo os percursos existentes.
    const Objeto iniciais[4][12] = {
        {
            {380,  CHAO_Y - 60,  70,  60},
            {620,  CHAO_Y - 110, 130, 24},
            {840,  CHAO_Y - 160, 140, 24},
            {1080, CHAO_Y - 210, 150, 24},
            {1310, CHAO_Y - 90,  80,  90},
            {1510, CHAO_Y - 110, 140, 24},
            {1740, CHAO_Y - 160, 150, 24},
            {1990, CHAO_Y - 210, 160, 24},
            {2230, CHAO_Y - 110, 85,  110},
            {2420, CHAO_Y - 120, 140, 24},
            {2670, CHAO_Y - 180, 150, 24},
            {2920, CHAO_Y - 70,  90,  70}
        },
        {
            {380,  CHAO_Y - 60,  130, 60},
            {600,  CHAO_Y - 110, 140, 24},
            {840,  CHAO_Y - 160, 135, 24},
            {1080, CHAO_Y - 205, 130, 24},
            {1320, CHAO_Y - 140, 140, 24},
            {1560, CHAO_Y - 80,  130, 24},
            {1800, CHAO_Y - 65,  125, 65},
            {2030, CHAO_Y - 115, 135, 24},
            {2270, CHAO_Y - 165, 130, 24},
            {2510, CHAO_Y - 210, 125, 24},
            {2750, CHAO_Y - 145, 135, 24},
            {2980, CHAO_Y - 80,  130, 24}
        },
        {
            {420,  CHAO_Y - 65,  110, 65},
            {660,  CHAO_Y - 125, 110, 24},
            {900,  CHAO_Y - 185, 100, 24},
            {1140, CHAO_Y - 240, 100, 24},
            {1380, CHAO_Y - 175, 110, 24},
            {1620, CHAO_Y - 105, 100, 24},
            {1860, CHAO_Y - 70,  110, 70},
            {2090, CHAO_Y - 135, 100, 24},
            {2320, CHAO_Y - 195, 100, 24},
            {2550, CHAO_Y - 250, 100, 24},
            {2780, CHAO_Y - 185, 100, 24},
            {3000, CHAO_Y - 115, 110, 24}
        },
        {
            {380,  CHAO_Y - 60,  70,  60},
            {620,  CHAO_Y - 110, 130, 24},
            {840,  CHAO_Y - 160, 140, 24},
            {1080, CHAO_Y - 210, 150, 24},
            {1310, CHAO_Y - 90,  80,  90},
            {1510, CHAO_Y - 110, 140, 24},
            {1740, CHAO_Y - 160, 150, 24},
            {1990, CHAO_Y - 210, 160, 24},
            {2230, CHAO_Y - 110, 85,  110},
            {2420, CHAO_Y - 120, 140, 24},
            {2670, CHAO_Y - 180, 150, 24},
            {2920, CHAO_Y - 70,  90,  70}
        }
    };

    f->quantidade_objetos = 12;

    for (int i = 0; i < f->quantidade_objetos; i++) {
        f->objetos[i] = iniciais[bioma][i];
    }

    char caminho[256];

    // Carrego os três fundos do bioma atual.
    for (int i = 0; i < QUANTIDADE_FUNDOS; i++) {
        snprintf(
            caminho, sizeof(caminho),
            "%s/%s", pasta, nomes[bioma][i]
        );

        f->fundos[i] = al_load_bitmap(caminho);

        if (f->fundos[i] == NULL) {
            fprintf(stderr, "Erro ao carregar %s\n", caminho);
            goto erro;
        }

        f->larguras[i] =
            ALTURA_MUNDO *
            (float)al_get_bitmap_width(f->fundos[i]) /
            al_get_bitmap_height(f->fundos[i]);

        f->posicoes[i] = f->largura_fase;
        f->largura_fase += f->larguras[i];
    }

    // Carrego a personagem.
    snprintf(
        caminho, sizeof(caminho),
        "%s/personagem.png", pasta
    );

    f->sprite = al_load_bitmap(caminho);

    if (f->sprite == NULL) {
        fprintf(stderr, "Erro ao carregar %s\n", caminho);
        goto erro;
    }

    // Carrego o chão correspondente ao bioma.
    snprintf(
        caminho, sizeof(caminho),
        "%s/%s", pasta,
        bioma == BIOMA_PANTANAL
            ? "chaoPantanal.png"
            : bioma == BIOMA_CERRADO
                ? "chaoCerrado.png"
                : "chao.png"
    );

    f->chao = al_load_bitmap(caminho);

    if (f->chao == NULL) {
        fprintf(stderr, "Erro ao carregar %s\n", caminho);
        goto erro;
    }

    // Carrego a textura das pedras.
    snprintf(
        caminho, sizeof(caminho),
        "%s/pedra.png", pasta
    );

    if (!carregar_textura(&f->pedra, caminho)) goto erro;

    // Carrego a textura das plataformas.
    snprintf(
        caminho, sizeof(caminho),
        "%s/%s", pasta,
        bioma == BIOMA_PANTANAL
            ? "plataformaPantanal.png"
            : bioma == BIOMA_CERRADO
                ? "plataformaCerrado.png"
                : "plataforma.png"
    );

    if (!carregar_textura(&f->plataforma, caminho)) goto erro;

    // Carrego a textura das moedas.
    snprintf(
        caminho, sizeof(caminho),
        "%s/moeda.png", pasta
    );

    if (!carregar_textura(&f->textura_moeda, caminho)) goto erro;

    // Carrego o card inicial.
    snprintf(
        caminho, sizeof(caminho),
        "%s/%s", pasta,
        bioma == BIOMA_PANTANAL
            ? "cardPantanal.png"
            : bioma == BIOMA_CERRADO
                ? "cardCerrado.png"
                : "card.png"
    );

    if (!card_carregar(&f->card, caminho)) goto erro;

    // Carrego a pergunta final.
    snprintf(
        caminho, sizeof(caminho),
        "%s/%s", pasta,
        bioma == BIOMA_PANTANAL
            ? "perguntasPantanal.png"
            : bioma == BIOMA_CERRADO
                ? "perguntasCerrado.png"
                : "pergunta.png"
    );

    // Uso B na Amazônia, A no Cerrado e D nos outros dois biomas.
    if (!pergunta_carregar(
            &f->pergunta,
            caminho,
            bioma == BIOMA_AMAZONIA
                ? 1
                : (bioma == BIOMA_CERRADO ? 0 : 3),
            bioma == BIOMA_AMAZONIA
                ? "O clima equatorial e quente e umido,"
                : bioma == BIOMA_CAATINGA
                    ? "Clima semiarido e vegetacao adaptada a seca."
                    : bioma == BIOMA_CERRADO
                        ? "Vegetacao adaptada a seca e ao fogo,"
                        : "Planicie alagavel com cheias sazonais.",
            bioma == BIOMA_AMAZONIA
                ? "com chuvas abundantes."
                : bioma == BIOMA_CAATINGA
                    ? "A fauna inclui o tatu e o veado-catingueiro."
                    : bioma == BIOMA_CERRADO
                        ? "com troncos retorcidos, arbustos e gramineas."
                        : "A fauna inclui o tuiuiu, a capivara e o jacare.",
            (int)bioma
        )) {
        goto erro;
    }

    // Confiro se todos os obstáculos cabem no cenário.
    for (int i = 0; i < f->quantidade_objetos; i++) {
        if (f->objetos[i].x + f->objetos[i].largura >
            f->largura_fase) {
            fprintf(
                stderr,
                "O percurso de %s e curto para os obstaculos.\n",
                f->nome
            );
            goto erro;
        }
    }

    f->largura_sprite = al_get_bitmap_width(f->sprite);
    f->altura_sprite = al_get_bitmap_height(f->sprite);
    f->largura_chao = al_get_bitmap_width(f->chao);
    f->altura_chao = al_get_bitmap_height(f->chao);

    f->largura_peca_chao =
        (ALTURA_MUNDO - CHAO_Y) *
        (float)f->largura_chao / f->altura_chao;

    // Mantenho o tamanho e a posição inicial da personagem.
    f->personagem.altura = 80;

    f->personagem.largura =
        f->personagem.altura *
        (float)f->largura_sprite / f->altura_sprite;

    f->personagem.x = 150;
    f->personagem.y = CHAO_Y - f->personagem.altura;
    f->personagem.apoiado = 1;

    // Coloco duas moedas no início de cada percurso.
    adicionar_moeda(f, 260, CHAO_Y - TAMANHO_MOEDA - 8);
    adicionar_moeda(f, 320, CHAO_Y - TAMANHO_MOEDA - 8);

    // Coloco duas moedas em cada obstáculo, totalizando 26.
    for (int i = 0; i < f->quantidade_objetos; i++) {
        float y = f->objetos[i].y - TAMANHO_MOEDA - 8;

        adicionar_moeda(
            f,
            f->objetos[i].x + f->objetos[i].largura * 0.25f,
            y
        );

        adicionar_moeda(
            f,
            f->objetos[i].x + f->objetos[i].largura * 0.75f,
            y
        );
    }

    return 1;

erro:
    fase_destruir(f);
    return 0;
}

void fase_desenhar(
    Fase *f,
    int largura_janela,
    int altura_janela
) {
    if (largura_janela <= 0 || altura_janela <= 0) return;

    float escala = altura_janela / ALTURA_MUNDO;
    float largura_visivel = largura_janela / escala;

    f->camera_x = limitar_camera(
        f->personagem.x + f->personagem.largura / 2
            - largura_visivel / 2,
        f->largura_fase,
        largura_visivel
    );

    al_clear_to_color(al_map_rgb(0, 0, 0));

    int deslocamento = pixel(f->camera_x * escala);

    // Desenho os fundos preservando suas proporções.
    for (int i = 0; i < QUANTIDADE_FUNDOS; i++) {
        int x1 =
            pixel(f->posicoes[i] * escala) - deslocamento;

        int x2 =
            pixel((f->posicoes[i] + f->larguras[i]) * escala)
            - deslocamento;

        if (x1 < largura_janela && x2 > 0) {
            al_draw_scaled_bitmap(
                f->fundos[i],
                0, 0,
                al_get_bitmap_width(f->fundos[i]),
                al_get_bitmap_height(f->fundos[i]),
                x1, 0,
                x2 - x1, altura_janela,
                0
            );
        }
    }

    int topo_chao = pixel(CHAO_Y * escala);
    int primeira = (int)(f->camera_x / f->largura_peca_chao);

    int ultima = (int)(
        (f->camera_x + largura_visivel) / f->largura_peca_chao
    ) + 1;

    // Repito o chão ao longo do percurso.
    for (int i = primeira; i < ultima; i++) {
        float inicio = i * f->largura_peca_chao;
        float fim = (i + 1) * f->largura_peca_chao;

        if (inicio >= f->largura_fase) break;
        if (fim > f->largura_fase) fim = f->largura_fase;

        int x1 = pixel(inicio * escala) - deslocamento;
        int x2 = pixel(fim * escala) - deslocamento;

        float recorte =
            f->largura_chao * (fim - inicio) /
            f->largura_peca_chao;

        if (x2 > x1) {
            al_draw_scaled_bitmap(
                f->chao,
                0, 0,
                recorte, f->altura_chao,
                x1, topo_chao,
                x2 - x1, altura_janela - topo_chao,
                0
            );
        }
    }

    // Uso pedras no chão e plataformas nos obstáculos suspensos.
    for (int i = 0; i < f->quantidade_objetos; i++) {
        Objeto objeto = f->objetos[i];

        const Textura *textura =
            objeto.y + objeto.altura >= CHAO_Y - 0.1f
                ? &f->pedra
                : &f->plataforma;

        int x1 = pixel(objeto.x * escala) - deslocamento;

        int x2 =
            pixel((objeto.x + objeto.largura) * escala)
            - deslocamento;

        int y1 = pixel(objeto.y * escala);
        int y2 = pixel((objeto.y + objeto.altura) * escala);

        ALLEGRO_COLOR cor =
            verificar_contato(f->personagem, objeto)
                ? al_map_rgb(255, 180, 180)
                : al_map_rgb(255, 255, 255);

        if (x1 < largura_janela && x2 > 0) {
            desenhar_textura(
                textura,
                x1, y1,
                x2 - x1, y2 - y1,
                cor
            );
        }
    }

    // Desenho somente as moedas ainda disponíveis.
    for (int i = 0; i < f->quantidade_moedas; i++) {
        if (f->moedas[i].coletada) continue;

        int x = pixel(f->moedas[i].x * escala) - deslocamento;
        int y = pixel(f->moedas[i].y * escala);
        int tamanho = pixel(f->moedas[i].tamanho * escala);

        if (x < largura_janela && x + tamanho > 0) {
            desenhar_textura(
                &f->textura_moeda,
                x, y,
                tamanho, tamanho,
                al_map_rgb(255, 255, 255)
            );
        }
    }

    // Inverto a personagem quando caminho para a esquerda.
    al_draw_scaled_bitmap(
        f->sprite,
        0, 0,
        f->largura_sprite, f->altura_sprite,
        pixel(f->personagem.x * escala) - deslocamento,
        pixel(f->personagem.y * escala),
        pixel(f->personagem.largura * escala),
        pixel(f->personagem.altura * escala),
        f->olhando_esquerda ? ALLEGRO_FLIP_HORIZONTAL : 0
    );

    // Mantenho o brilho alinhado ao mundo enquanto a câmera se move.
    desenhar_brilhos(
        f,
        escala,
        deslocamento,
        al_get_time()
    );

    desenhar_contador(f, escala);

    if (f->estado == APRESENTACAO) {
        card_desenhar(
            &f->card,
            largura_janela,
            altura_janela
        );
    } else if (f->estado == DESAFIO) {
        pergunta_desenhar(
            &f->pergunta,
            f->card.imagem,
            f->fonte,
            largura_janela,
            altura_janela,
            al_get_time()
        );
    } else if (f->estado == FASE_CONCLUIDA) {
        desenhar_conclusao(
            f,
            largura_janela,
            altura_janela,
            escala
        );
    }
}

void fase_atualizar(Fase *f, double agora) {
    // Encerro os brilhos pelo tempo real, inclusive durante a pergunta.
    for (int i = 0; i < f->quantidade_moedas; i++) {
        if (f->brilho_ativo[i] &&
            agora - f->inicio_brilho[i] >= DURACAO_BRILHO) {
            f->brilho_ativo[i] = 0;
        }
    }

    if (f->estado == EXPLORANDO) {
        atualizar_movimento(
            &f->personagem,
            f->objetos,
            f->quantidade_objetos,
            f->esquerda,
            f->direita,
            f->largura_fase
        );

        // Guardo o estado anterior para identificar somente as novas coletas.
        int coletadas_antes[MAX_MOEDAS] = {0};

        for (int i = 0; i < f->quantidade_moedas; i++) {
            coletadas_antes[i] = f->moedas[i].coletada;
        }

        f->moedas_coletadas += coletar_moedas(
            f->personagem,
            f->moedas,
            f->quantidade_moedas
        );

        // Inicio um brilho por moeda, mesmo ao coletar várias de uma vez.
        for (int i = 0; i < f->quantidade_moedas; i++) {
            if (!coletadas_antes[i] && f->moedas[i].coletada) {
                f->inicio_brilho[i] = agora;
                f->brilho_ativo[i] = 1;
            }
        }

        if (f->quantidade_moedas > 0 &&
            f->moedas_coletadas == f->quantidade_moedas) {
            // Abro a pergunta após coletar todas as moedas.
            f->esquerda = 0;
            f->direita = 0;
            f->estado = DESAFIO;

            pergunta_iniciar(&f->pergunta, agora);
        }
    } else if (f->estado == DESAFIO) {
        pergunta_atualizar(&f->pergunta, agora);

        if (pergunta_deve_reiniciar(&f->pergunta, agora)) {
            // Reinicio somente o bioma atual após dois erros.
            f->personagem.x = 150;
            f->personagem.y = CHAO_Y - f->personagem.altura;
            f->personagem.velocidade_y = 0;
            f->personagem.apoiado = 1;

            for (int i = 0; i < f->quantidade_moedas; i++) {
                f->moedas[i].coletada = 0;
                f->brilho_ativo[i] = 0;
                f->inicio_brilho[i] = 0;
            }

            f->moedas_coletadas = 0;
            f->camera_x = 0;
            f->esquerda = 0;
            f->direita = 0;
            f->olhando_esquerda = 0;

            f->card.aberto = 1;
            pergunta_iniciar(&f->pergunta, agora);

            f->estado = APRESENTACAO;
        }
    }
}

// Reconheço o botão inicial conforme o card de cada bioma.
static int iniciar_expedicao(
    Fase *f,
    int mouse_x,
    int mouse_y,
    int largura,
    int altura
) {
    if (f->bioma == BIOMA_AMAZONIA) {
        return card_processar_clique(
            &f->card,
            mouse_x, mouse_y,
            largura, altura
        );
    }

    if (!f->card.aberto || largura <= 0 || altura <= 0) {
        return 0;
    }

    float w = al_get_bitmap_width(f->card.imagem);
    float h = al_get_bitmap_height(f->card.imagem);

    float sx = largura / w;
    float sy = altura / h;
    float escala = (sx < sy ? sx : sy) * 0.94f;

    float x = (largura - w * escala) / 2;
    float y = (altura - h * escala) / 2;

    float u = (mouse_x - x) / (w * escala);
    float v = (mouse_y - y) / (h * escala);

    float esquerda =
        f->bioma == BIOMA_PANTANAL ? 0.215f : 0.225f;

    float direita =
        f->bioma == BIOMA_PANTANAL ? 0.785f : 0.775f;

    float cima =
        f->bioma == BIOMA_PANTANAL ? 0.735f : 0.765f;

    float baixo =
        f->bioma == BIOMA_PANTANAL ? 0.860f : 0.900f;

    // Uso a área própria do card do Cerrado.
    if (f->bioma == BIOMA_CERRADO) {
        esquerda = 0.215f;
        direita = 0.780f;
        cima = 0.745f;
        baixo = 0.865f;
    }

    if (u >= esquerda && u <= direita &&
        v >= cima && v <= baixo) {
        f->card.aberto = 0;
        return 1;
    }

    return 0;
}

void fase_processar_evento(
    Fase *f,
    const ALLEGRO_EVENT *e,
    int largura,
    int altura
) {
    if (e->type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
        f->esquerda = 0;
        f->direita = 0;
    } else if (
        e->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
        e->mouse.button == 1
    ) {
        if (f->estado == APRESENTACAO) {
            if (iniciar_expedicao(
                    f,
                    e->mouse.x, e->mouse.y,
                    largura, altura
                )) {
                f->esquerda = 0;
                f->direita = 0;
                f->estado = EXPLORANDO;
            }
        } else if (f->estado == DESAFIO) {
            AcaoPergunta acao = pergunta_processar_clique(
                &f->pergunta,
                f->card.imagem,
                e->mouse.x, e->mouse.y,
                largura, altura,
                al_get_time()
            );

            if (acao == PERGUNTA_CONTINUAR) {
                f->estado = FASE_CONCLUIDA;
            }
        }
    } else if (
        e->type == ALLEGRO_EVENT_KEY_DOWN &&
        f->estado == EXPLORANDO
    ) {
        switch (e->keyboard.keycode) {
            case ALLEGRO_KEY_LEFT:
                f->esquerda = 1;
                f->olhando_esquerda = 1;
                break;

            case ALLEGRO_KEY_RIGHT:
                f->direita = 1;
                f->olhando_esquerda = 0;
                break;

            case ALLEGRO_KEY_UP:
                if (f->personagem.apoiado) {
                    f->personagem.velocidade_y = -15;
                    f->personagem.apoiado = 0;
                }
                break;

            default:
                break;
        }
    } else if (e->type == ALLEGRO_EVENT_KEY_UP) {
        if (e->keyboard.keycode == ALLEGRO_KEY_LEFT) {
            f->esquerda = 0;
        }

        if (e->keyboard.keycode == ALLEGRO_KEY_RIGHT) {
            f->direita = 0;
        }
    }
}

void fase_destruir(Fase *f) {
    // Libero os recursos do bioma antes de carregar o próximo.
    pergunta_destruir(&f->pergunta);
    card_destruir(&f->card);

    if (f->sprite != NULL) {
        al_destroy_bitmap(f->sprite);
    }

    if (f->chao != NULL) {
        al_destroy_bitmap(f->chao);
    }

    if (f->pedra.imagem != NULL) {
        al_destroy_bitmap(f->pedra.imagem);
    }

    if (f->plataforma.imagem != NULL) {
        al_destroy_bitmap(f->plataforma.imagem);
    }

    if (f->textura_moeda.imagem != NULL) {
        al_destroy_bitmap(f->textura_moeda.imagem);
    }

    for (int i = 0; i < QUANTIDADE_FUNDOS; i++) {
        if (f->fundos[i] != NULL) {
            al_destroy_bitmap(f->fundos[i]);
        }
    }

    *f = (Fase){0};
}