#include <stdio.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include "menu.h"
#include "fase.h"
#include "transicao.h"
#include "moedas.h"

typedef enum {
    TELA_MENU,
    TELA_FASE,
    TELA_TRANSICAO,
    TELA_FINAL
} TelaJogo;

typedef struct {
    float x;
    float y;
    float largura;
    float altura;
    float escala;
} AreaFinal;

typedef enum {
    FINAL_NENHUMA,
    FINAL_MENU,
    FINAL_SAIR
} AcaoFinal;

// Calculo a entrada e a saída suaves da placa do bioma.
static float opacidade_nome(double inicio, double agora) {
    if (inicio < 0) return 0;

    double tempo = agora - inicio;

    if (tempo < 0 || tempo >= 2.0) return 0;

    float a = 1;

    if (tempo < 0.20) {
        a = (float)(tempo / 0.20);
    } else if (tempo > 1.65) {
        a = (float)((2.0 - tempo) / 0.35);
    }

    return a * a * (3 - 2 * a);
}

// Aplico transparência compatível com o desenho da Allegro.
static ALLEGRO_COLOR cor_nome(
    int r,
    int g,
    int b,
    float a
) {
    return al_map_rgba_f(
        r / 255.0f * a,
        g / 255.0f * a,
        b / 255.0f * a,
        a
    );
}

// Uso a mesma área para desenhar a imagem final e reconhecer os botões.
static int calcular_area_final(
    ALLEGRO_BITMAP *imagem,
    int largura,
    int altura,
    AreaFinal *area
) {
    if (imagem == NULL || largura <= 0 || altura <= 0) {
        return 0;
    }

    float w = al_get_bitmap_width(imagem);
    float h = al_get_bitmap_height(imagem);

    float sx = largura / w;
    float sy = altura / h;

    area->escala = sx < sy ? sx : sy;
    area->largura = w * area->escala;
    area->altura = h * area->escala;
    area->x = (largura - area->largura) / 2;
    area->y = (altura - area->altura) / 2;

    return 1;
}

// Desenho a tela final com entrada suave e a contagem real.
static void desenhar_final(
    ALLEGRO_BITMAP *imagem,
    ALLEGRO_FONT *fonte,
    int largura,
    int altura,
    int coletadas,
    int quantidade,
    double inicio,
    double agora
) {
    AreaFinal area;

    al_clear_to_color(al_map_rgb(12, 24, 18));

    if (!calcular_area_final(imagem, largura, altura, &area)) {
        return;
    }

    float a = (float)((agora - inicio) / 0.35);

    if (a < 0) a = 0;
    if (a > 1) a = 1;

    a = a * a * (3 - 2 * a);

    ALLEGRO_TRANSFORM anterior, identidade, t;

    al_copy_transform(&anterior, al_get_current_transform());
    al_identity_transform(&identidade);
    al_use_transform(&identidade);

    al_draw_tinted_scaled_bitmap(
        imagem,
        al_map_rgba_f(a, a, a, a),
        0, 0,
        al_get_bitmap_width(imagem),
        al_get_bitmap_height(imagem),
        area.x,
        area.y,
        area.largura,
        area.altura,
        0
    );

    // Centralizo a contagem no espaço vazio ao lado da moeda.
    float fator = 3 * area.escala;

    float x =
        (area.x + area.largura * 0.520f) / fator;

    float y =
        (area.y + area.altura * 0.680f) / fator
        - al_get_font_line_height(fonte) / 2.0f;

    al_identity_transform(&t);
    al_scale_transform(&t, fator, fator);
    al_use_transform(&t);

    al_draw_textf(
        fonte,
        cor_nome(255, 232, 145, a),
        x, y,
        ALLEGRO_ALIGN_CENTRE,
        "Moedas: %d/%d",
        coletadas,
        quantidade
    );

    al_use_transform(&anterior);
}

// Converto o clique para as proporções da imagem, incluindo as margens.
static AcaoFinal processar_clique_final(
    ALLEGRO_BITMAP *imagem,
    int mouse_x,
    int mouse_y,
    int largura,
    int altura
) {
    AreaFinal area;

    if (!calcular_area_final(imagem, largura, altura, &area)) {
        return FINAL_NENHUMA;
    }

    float u = (mouse_x - area.x) / area.largura;
    float v = (mouse_y - area.y) / area.altura;

    if (v >= 0.745f && v <= 0.835f) {
        if (u >= 0.260f && u <= 0.560f) {
            return FINAL_MENU;
        }

        if (u >= 0.580f && u <= 0.720f) {
            return FINAL_SAIR;
        }
    }

    return FINAL_NENHUMA;
}

// Desenho o nome abaixo do contador e separado da câmera.
static void desenhar_nome_bioma(
    const Fase *fase,
    ALLEGRO_FONT *fonte,
    int largura,
    int altura,
    double inicio,
    double agora
) {
    if (fase->estado != EXPLORANDO ||
        largura <= 0 ||
        altura <= 0) {
        return;
    }

    float a = opacidade_nome(inicio, agora);

    if (a <= 0) return;

    const char *nome;

    switch (fase->bioma) {
        case BIOMA_AMAZONIA:
            nome = "AMAZONIA";
            break;

        case BIOMA_CAATINGA:
            nome = "CAATINGA";
            break;

        case BIOMA_CERRADO:
            nome = "CERRADO";
            break;

        case BIOMA_PANTANAL:
            nome = "PANTANAL";
            break;

        default:
            return;
    }

    float fator = 2 * altura / ALTURA_MUNDO;
    float cx = largura / fator / 2;

    ALLEGRO_TRANSFORM anterior, t;

    al_copy_transform(&anterior, al_get_current_transform());
    al_identity_transform(&t);
    al_scale_transform(&t, fator, fator);
    al_use_transform(&t);

    // Desenho uma sombra discreta atrás da placa.
    al_draw_filled_rectangle(
        cx - 123, 46,
        cx + 127, 79,
        cor_nome(0, 0, 0, 0.25f * a)
    );

    al_draw_filled_rectangle(
        cx - 125, 43,
        cx + 125, 76,
        cor_nome(65, 39, 20, 0.92f * a)
    );

    al_draw_rectangle(
        cx - 125, 43,
        cx + 125, 76,
        cor_nome(238, 190, 75, a),
        1
    );

    al_draw_filled_rectangle(
        cx - 115, 50,
        cx - 111, 54,
        cor_nome(155, 205, 45, a)
    );

    al_draw_filled_rectangle(
        cx + 111, 50,
        cx + 115, 54,
        cor_nome(155, 205, 45, a)
    );

    al_draw_text(
        fonte,
        cor_nome(255, 228, 135, a),
        cx, 49,
        ALLEGRO_ALIGN_CENTRE,
        nome
    );

    al_draw_text(
        fonte,
        cor_nome(246, 230, 195, a),
        cx, 64,
        ALLEGRO_ALIGN_CENTRE,
        "Explore e colete as moedas."
    );

    al_use_transform(&anterior);
}

// Inicio a placa somente quando o card é fechado para explorar.
static void atualizar_inicio_nome(
    TelaJogo tela_antes,
    EstadoFase estado_antes,
    TelaJogo tela_atual,
    EstadoFase estado_atual,
    double agora,
    double *inicio
) {
    if (tela_atual == TELA_FASE &&
        estado_atual == APRESENTACAO) {
        *inicio = -1;
    } else if (
        tela_antes == TELA_FASE &&
        tela_atual == TELA_FASE &&
        estado_antes == APRESENTACAO &&
        estado_atual == EXPLORANDO
    ) {
        *inicio = agora;
    }
}

int main(void) {
    ALLEGRO_DISPLAY *janela = NULL;
    ALLEGRO_EVENT_QUEUE *fila = NULL;
    ALLEGRO_TIMER *timer = NULL;
    ALLEGRO_FONT *fonte = NULL;
    ALLEGRO_BITMAP *imagem_final = NULL;

    Menu menu = {0};
    Fase fase = {0};
    Transicao transicao = {0};

    TelaJogo tela = TELA_MENU;
    Bioma destino = BIOMA_AMAZONIA;

    int origem_menu = 1;

    double inicio_nome = -1;
    double inicio_final = -1;

    int total_coletadas = 0;
    int total_disponiveis = 0;

    int rodando = 1;
    int redesenhar = 1;
    int resultado = 1;

    int imagens = 0;
    int primitivas = 0;
    int fontes = 0;
    int teclado = 0;
    int mouse = 0;

    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    if (!al_init()) {
        fprintf(stderr, "Erro ao inicializar a Allegro.\n");
        return 1;
    }

    imagens = al_init_image_addon();
    primitivas = al_init_primitives_addon();
    fontes = al_init_font_addon();
    teclado = al_install_keyboard();
    mouse = al_install_mouse();

    if (!imagens || !primitivas || !fontes || !teclado || !mouse) {
        fprintf(stderr, "Erro ao inicializar os recursos.\n");
        goto finalizar;
    }

    // Preservo a mesma janela e os pixels sem suavização.
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);

    al_set_new_display_flags(
        ALLEGRO_WINDOWED |
        ALLEGRO_OPENGL |
        ALLEGRO_RESIZABLE
    );

    al_set_new_display_option(
        ALLEGRO_VSYNC,
        1,
        ALLEGRO_SUGGEST
    );

    janela = al_create_display(1000, 600);

    if (janela == NULL) {
        fprintf(stderr, "Erro ao criar a janela.\n");
        goto finalizar;
    }

    al_set_window_title(
        janela,
        "BIOMAS - Desafio Selvagem"
    );

    fila = al_create_event_queue();
    timer = al_create_timer(1.0 / 60.0);
    fonte = al_create_builtin_font();

    if (fila == NULL || timer == NULL || fonte == NULL) {
        fprintf(stderr, "Erro ao criar fila, timer ou fonte.\n");
        goto finalizar;
    }

    // Carrego somente o efeito sonoro das moedas.
    moedas_audio_iniciar("sons/moeda.wav");

    if (!menu_carregar(
            &menu,
            "imagens/menu/menu.png",
            "imagens/menu/instrucoes.png"
        )) {
        goto finalizar;
    }

    if (!transicao_carregar(&transicao)) {
        goto finalizar;
    }

    // Carrego a tela final uma única vez.
    imagem_final = al_load_bitmap("imagens/final/final.png");

    if (imagem_final == NULL) {
        fprintf(
            stderr,
            "Erro ao carregar imagens/final/final.png\n"
        );
        goto finalizar;
    }

    al_register_event_source(
        fila,
        al_get_display_event_source(janela)
    );

    al_register_event_source(
        fila,
        al_get_keyboard_event_source()
    );

    al_register_event_source(
        fila,
        al_get_mouse_event_source()
    );

    al_register_event_source(
        fila,
        al_get_timer_event_source(timer)
    );

    if (!al_toggle_display_flag(
            janela,
            ALLEGRO_FULLSCREEN_WINDOW,
            true
        )) {
        fprintf(stderr, "Continuando em modo janela.\n");
    }

    al_start_timer(timer);

    while (rodando) {
        if (redesenhar && al_is_event_queue_empty(fila)) {
            int largura = al_get_display_width(janela);
            int altura = al_get_display_height(janela);

            if (largura > 0 && altura > 0) {
                if (tela == TELA_MENU) {
                    menu_desenhar(
                        &menu,
                        largura,
                        altura
                    );
                } else if (tela == TELA_FASE) {
                    fase_desenhar(
                        &fase,
                        largura,
                        altura
                    );

                    desenhar_nome_bioma(
                        &fase,
                        fonte,
                        largura,
                        altura,
                        inicio_nome,
                        al_get_time()
                    );
                } else if (tela == TELA_FINAL) {
                    desenhar_final(
                        imagem_final,
                        fonte,
                        largura,
                        altura,
                        total_coletadas,
                        total_disponiveis,
                        inicio_final,
                        al_get_time()
                    );
                } else {
                    // Escureço a origem e revelo o card de destino.
                    if (
                        transicao.etapa ==
                        TRANSICAO_ESCURECENDO
                    ) {
                        if (origem_menu) {
                            menu_desenhar(
                                &menu,
                                largura,
                                altura
                            );
                        } else {
                            fase_desenhar(
                                &fase,
                                largura,
                                altura
                            );
                        }
                    } else if (
                        transicao.etapa ==
                        TRANSICAO_REVELANDO
                    ) {
                        fase_desenhar(
                            &fase,
                            largura,
                            altura
                        );
                    } else {
                        al_clear_to_color(
                            al_map_rgb(0, 0, 0)
                        );
                    }

                    transicao_desenhar(
                        &transicao,
                        largura,
                        altura,
                        al_get_time()
                    );
                }

                al_flip_display();

                if (tela == TELA_TRANSICAO) {
                    transicao_confirmar_quadro(
                        &transicao,
                        al_get_time()
                    );
                }
            }

            redesenhar = 0;
        }

        // Mostro a arte antes de carregar os recursos da próxima fase.
        if (tela == TELA_TRANSICAO &&
            transicao_precisa_carregar(&transicao)) {
            fase_destruir(&fase);

            if (!fase_carregar(
                    &fase,
                    fonte,
                    destino
                )) {
                fprintf(
                    stderr,
                    "Nao consegui carregar a proxima fase.\n"
                    "Confira os caminhos das imagens.\n"
                );
                goto finalizar;
            }

            inicio_nome = -1;

            char titulo[80];

            snprintf(
                titulo,
                sizeof(titulo),
                "BIOMAS - %s",
                fase.nome
            );

            al_set_window_title(janela, titulo);

            transicao_fase_carregada(
                &transicao,
                al_get_time()
            );

            redesenhar = 1;
        }

        ALLEGRO_EVENT evento;
        al_wait_for_event(fila, &evento);

        int largura = al_get_display_width(janela);
        int altura = al_get_display_height(janela);

        TelaJogo tela_antes = tela;
        EstadoFase estado_antes = fase.estado;

        switch (evento.type) {
            case ALLEGRO_EVENT_DISPLAY_CLOSE:
                rodando = 0;
                break;

            case ALLEGRO_EVENT_DISPLAY_RESIZE:
                al_acknowledge_resize(janela);
                redesenhar = 1;
                break;

            case ALLEGRO_EVENT_DISPLAY_EXPOSE:
            case ALLEGRO_EVENT_DISPLAY_SWITCH_IN:
                redesenhar = 1;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
                if (tela == TELA_MENU &&
                    evento.mouse.button == 1) {
                    MenuAcao acao = menu_processar_clique(
                        &menu,
                        evento.mouse.x,
                        evento.mouse.y,
                        largura,
                        altura
                    );

                    if (acao == MENU_SAIR) {
                        rodando = 0;
                    } else if (acao == MENU_JOGAR) {
                        // Zero os totais ao iniciar uma nova expedição.
                        total_coletadas = 0;
                        total_disponiveis = 0;
                        inicio_final = -1;

                        origem_menu = 1;
                        destino = BIOMA_AMAZONIA;

                        transicao_iniciar(
                            &transicao,
                            1,
                            al_get_time()
                        );

                        tela = TELA_TRANSICAO;
                    }
                } else if (tela == TELA_FASE) {
                    fase_processar_evento(
                        &fase,
                        &evento,
                        largura,
                        altura
                    );
                } else if (
                    tela == TELA_FINAL &&
                    evento.mouse.button == 1 &&
                    al_get_time() - inicio_final >= 0.35
                ) {
                    AcaoFinal acao = processar_clique_final(
                        imagem_final,
                        evento.mouse.x,
                        evento.mouse.y,
                        largura,
                        altura
                    );

                    if (acao == FINAL_MENU) {
                        // Libero a última fase e preparo uma nova expedição.
                        fase_destruir(&fase);

                        total_coletadas = 0;
                        total_disponiveis = 0;
                        inicio_nome = -1;
                        inicio_final = -1;

                        destino = BIOMA_AMAZONIA;
                        origem_menu = 1;

                        menu.tela = MENU_TELA_INICIAL;
                        tela = TELA_MENU;

                        al_set_window_title(
                            janela,
                            "BIOMAS - Desafio Selvagem"
                        );
                    } else if (acao == FINAL_SAIR) {
                        rodando = 0;
                    }
                }

                redesenhar = 1;
                break;

            case ALLEGRO_EVENT_KEY_DOWN:
                if (evento.keyboard.keycode == ALLEGRO_KEY_F11) {
                    int cheia =
                        (al_get_display_flags(janela)
                         & ALLEGRO_FULLSCREEN_WINDOW) != 0;

                    if (!al_toggle_display_flag(
                            janela,
                            ALLEGRO_FULLSCREEN_WINDOW,
                            !cheia
                        )) {
                        fprintf(
                            stderr,
                            "Erro ao alternar a tela cheia.\n"
                        );
                    }
                } else if (
                    evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE
                ) {
                    if (al_get_display_flags(janela)
                        & ALLEGRO_FULLSCREEN_WINDOW) {
                        if (!al_toggle_display_flag(
                                janela,
                                ALLEGRO_FULLSCREEN_WINDOW,
                                false
                            )) {
                            fprintf(
                                stderr,
                                "Erro ao sair da tela cheia.\n"
                            );
                        }
                    }
                } else if (tela == TELA_MENU) {
                    menu_processar_tecla(
                        &menu,
                        evento.keyboard.keycode
                    );
                } else if (tela == TELA_FASE) {
                    fase_processar_evento(
                        &fase,
                        &evento,
                        largura,
                        altura
                    );
                }

                redesenhar = 1;
                break;

            case ALLEGRO_EVENT_KEY_UP:
            case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
                if (tela == TELA_FASE) {
                    fase_processar_evento(
                        &fase,
                        &evento,
                        largura,
                        altura
                    );
                }
                break;

            case ALLEGRO_EVENT_TIMER:
                if (tela == TELA_FASE) {
                    fase_atualizar(
                        &fase,
                        al_get_time()
                    );
                } else if (tela == TELA_TRANSICAO) {
                    transicao_atualizar(
                        &transicao,
                        al_get_time()
                    );

                    if (
                        transicao.etapa ==
                        TRANSICAO_FINALIZADA
                    ) {
                        tela = TELA_FASE;
                    }
                }

                redesenhar = 1;
                break;

            default:
                break;
        }

        atualizar_inicio_nome(
            tela_antes,
            estado_antes,
            tela,
            fase.estado,
            al_get_time(),
            &inicio_nome
        );

        if (rodando &&
            tela == TELA_FASE &&
            fase.estado == FASE_CONCLUIDA) {
            // Somo cada bioma somente depois de concluí-lo.
            total_coletadas += fase.moedas_coletadas;
            total_disponiveis += fase.quantidade_moedas;

            if (fase.bioma == BIOMA_PANTANAL) {
                // Mostro o resultado depois do último bioma.
                inicio_final = al_get_time();
                inicio_nome = -1;
                tela = TELA_FINAL;

                al_set_window_title(
                    janela,
                    "BIOMAS - Expedicao concluida!"
                );
            } else {
                // Preservo a pergunta durante o fade de saída.
                fase.estado = DESAFIO;
                origem_menu = 0;

                if (fase.bioma == BIOMA_AMAZONIA) {
                    destino = BIOMA_CAATINGA;
                } else if (fase.bioma == BIOMA_CAATINGA) {
                    destino = BIOMA_CERRADO;
                } else {
                    destino = BIOMA_PANTANAL;
                }

                transicao_iniciar(
                    &transicao,
                    0,
                    al_get_time()
                );

                tela = TELA_TRANSICAO;
            }

            redesenhar = 1;
        }
    }

    resultado = 0;

finalizar:
    // Libero os recursos antes da fonte e da janela compartilhadas.
    if (timer != NULL) al_stop_timer(timer);
    if (fila != NULL) al_destroy_event_queue(fila);
    if (timer != NULL) al_destroy_timer(timer);

    transicao_destruir(&transicao);
    fase_destruir(&fase);
    menu_destruir(&menu);

    moedas_audio_finalizar();

    if (imagem_final != NULL) al_destroy_bitmap(imagem_final);
    if (fonte != NULL) al_destroy_font(fonte);
    if (janela != NULL) al_destroy_display(janela);

    if (mouse) al_uninstall_mouse();
    if (teclado) al_uninstall_keyboard();
    if (fontes) al_shutdown_font_addon();
    if (primitivas) al_shutdown_primitives_addon();
    if (imagens) al_shutdown_image_addon();

    al_uninstall_system();

    return resultado;
}