#include <stdio.h>

#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

#include "moedas.h"

// Guardo um único som para todas as fases.
static ALLEGRO_SAMPLE *som_moeda = NULL;
static int audio_iniciado = 0;

int moedas_audio_iniciar(const char *caminho) {
    if (som_moeda != NULL) {
        return 1;
    }

    if (!al_install_audio()) {
        fprintf(
            stderr,
            "Audio indisponivel. Continuando sem som.\n"
        );
        return 0;
    }

    audio_iniciado = 1;

    if (!al_init_acodec_addon() || !al_reserve_samples(16)) {
        fprintf(
            stderr,
            "Erro ao preparar o audio. Continuando sem som.\n"
        );

        moedas_audio_finalizar();
        return 0;
    }

    som_moeda = al_load_sample(caminho);

    if (som_moeda == NULL) {
        fprintf(
            stderr,
            "Erro ao carregar %s. Continuando sem som.\n",
            caminho
        );

        moedas_audio_finalizar();
        return 0;
    }

    return 1;
}

void moedas_audio_finalizar(void) {
    if (audio_iniciado) {
        al_stop_samples();
    }

    if (som_moeda != NULL) {
        al_destroy_sample(som_moeda);
        som_moeda = NULL;
    }

    if (audio_iniciado) {
        al_uninstall_audio();
        audio_iniciado = 0;
    }
}

int coletar_moedas(
    Personagem personagem,
    Moeda moedas[],
    int quantidade
) {
    int novas = 0;

    // Verifico somente as moedas que ainda estão disponíveis.
    for (int i = 0; i < quantidade; i++) {
        if (moedas[i].coletada) {
            continue;
        }

        int encostando =
            personagem.x < moedas[i].x + moedas[i].tamanho &&
            personagem.x + personagem.largura > moedas[i].x &&
            personagem.y < moedas[i].y + moedas[i].tamanho &&
            personagem.y + personagem.altura > moedas[i].y;

        if (encostando) {
            // Marco a coleta para não contar a mesma moeda novamente.
            moedas[i].coletada = 1;
            novas++;
        }
    }

    // Toco uma vez para não sobrepor moedas coletadas juntas.
    if (novas > 0 && som_moeda != NULL) {
        al_play_sample(
            som_moeda,
            0.40f,
            0.0f,
            1.0f,
            ALLEGRO_PLAYMODE_ONCE,
            NULL
        );
    }

    return novas;
}