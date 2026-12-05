#include "jogo.h"

void executarTelaInicial(void) {
    // 1. Mantém todas as paletas pretas enquanto desenha o fundo e o texto
    PAL_setColors(0, palette_black, 64, CPU);

    VDP_setTextPalette(PAL1);
    VDP_drawImageEx(BG_B, &img_titulo, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);
    XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);

    u8 timerPisca = 0;
    bool mostraTexto = TRUE;
    VDP_drawText("PRESS START 2 JOIN", 11, 15);

    // 2. Monta a paleta completa (PAL0 = img_titulo + índice 31 = branco do texto) para o fade in
    u16 paletaTelaInicial[64];
    memset(paletaTelaInicial, 0, sizeof(paletaTelaInicial));
    memcpy(paletaTelaInicial, img_titulo.palette->data, 16 * sizeof(u16));
    paletaTelaInicial[31] = RGB24_TO_VDPCOLOR(0xFFFFFF);

    // 3. Fade in suave de 60 frames (1 segundo) do preto até a tela iluminada
    PAL_fadeInAll(paletaTelaInicial, 60, FALSE);

    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        SYS_doVBlankProcess();
    }

    // 0 = Música padrão PCM | 1 = Jazz FM (X) | 2 = Synth 80s (Y) | 3 = Secreta Z
    u8 modoMusica = 0;

    while (TRUE) {
        random();
        u16 joy = JOY_readJoypad(JOY_1);

        if ((joy & BUTTON_X) && modoMusica != 1) {
            modoMusica = 1;
            iniciarMusicaSecretaJazz();
        } else if ((joy & BUTTON_Y) && modoMusica != 2) {
            modoMusica = 2;
            iniciarMusicaSecretaSynth80();
        } else if ((joy & BUTTON_Z) && modoMusica != 3) {
            if (modoMusica == 1 || modoMusica == 2) {
                pararMusicaSecreta();
            }
            modoMusica = 3;
            XGM_stopPlayPCM(SOUND_PCM_CH2);
            XGM_startPlay(bgm_secreta_z);
        }

        if (modoMusica == 1) {
            atualizarMusicaSecretaJazz();
        } else if (modoMusica == 2) {
            atualizarMusicaSecretaSynth80();
        } else if (modoMusica == 0 && !XGM_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);
        }  

        timerPisca++;
        if (timerPisca >= 25) {
            timerPisca = 0;
            mostraTexto = !mostraTexto;

            if (mostraTexto) {
                VDP_drawText("PRESS START 2 JOIN", 11, 15);
            } else {
                VDP_clearText(11, 15, 18);
            }
        }

        if (joy & BUTTON_START) break;
        SYS_doVBlankProcess();
    }

    if (modoMusica == 1 || modoMusica == 2) {
        pararMusicaSecreta();
    } else if (modoMusica == 3) {
        XGM_stopPlay();
    }

    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);
    VDP_setTextPalette(PAL0);
}

void executarTelaTutorial(void) {
    // Limpa os planos de forma síncrona (TRUE) antes de desenhar qualquer coisa
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);

    // Usa CPU em vez de DMA imediato para não corromper a CRAM/VRAM no meio do frame
    PAL_setPalette(PAL0, img_final.palette->data, CPU);
    VDP_setBackgroundColor(0);
    VDP_drawImageEx(BG_B, &img_final, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);

    VDP_setTextPalette(PAL0);
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFCC00));

    VDP_drawText("N64:   1 tiro = 1 ponto", 16, 17);
    VDP_drawText("Aranha:    2t = 2 pts  ", 16, 18);
    VDP_drawText("Disjuntor: 3t = 3 pts  ", 16, 19);
    VDP_drawText("Pneu:      1t = 4 pts  ", 16, 20);
    VDP_drawText("2X: dobra os pontos    ", 16, 21);

    // Aguarda soltar START sem reiniciar a música
    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        SYS_doVBlankProcess();
    }

    // Só redesenha/apaga o texto quando o estado mudar (evita escrita desnecessária na VRAM todo frame)
    u16 blinkTimer = 0;
    bool mostraTexto = TRUE;
    VDP_drawText("APERTE START PARA JOGAR!", 15, 23);

    while (TRUE) {
        u16 joy = JOY_readJoypad(JOY_1);
        if (joy & BUTTON_START) {
            break;
        }

        blinkTimer++;
        if (blinkTimer >= 25) {
            blinkTimer = 0;
            mostraTexto = !mostraTexto;
            if (mostraTexto) {
                VDP_drawText("APERTE START PARA JOGAR!", 15, 23);
            } else {
                VDP_clearText(15, 23, 24);
            }
        }

        SYS_doVBlankProcess();
    }

    XGM_stopPlayPCM(SOUND_PCM_CH2_MSK);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);
}
