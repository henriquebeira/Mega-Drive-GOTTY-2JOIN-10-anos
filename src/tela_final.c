#include "jogo.h"

static u32 hiScore = 0;

void executarTelaFinal(u32 pontos) {
    XGM2_stopPCM(SOUND_PCM_CH2);

    SPR_reset();
    SPR_update();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);

    // Limita a 4 dígitos (9999) e atualiza o Hi-Score
    if (pontos > 9999) pontos = 9999;
    if (pontos > hiScore) {
        hiScore = pontos;
    }

    // Inicia a música da tela inicial na tela de Score e créditos
    XGM2_playPCM(FAR_SAFE(bgm_menu, sizeof(bgm_menu)), sizeof(bgm_menu), SOUND_PCM_CH2);

    // Carrega a paleta e a arte da tela final (Gotty à esquerda + logo à direita)
    PAL_setPalette(PAL0, img_final.palette->data, CPU);
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFAA00));
    VDP_setTextPalette(PAL1);

    VDP_drawImageEx(BG_B, &img_final, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);

    char txtScore[12];
    char txtHiScore[12];
    sprintf(txtScore, "%04lu", pontos);
    sprintf(txtHiScore, "%04lu", hiScore);

    VDP_drawText("Score!",     25, 17);
    VDP_drawText(txtScore,   26, 18);

    VDP_drawText("Hi-Score",   24, 21);
    VDP_drawText(txtHiScore, 26, 22);

    // Pisca "PRESS START / TO CONTINUE"
    u8 timerPisca = 0;
    bool mostra = TRUE;

    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        if (!XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM2_playPCM(FAR_SAFE(bgm_menu, sizeof(bgm_menu)), sizeof(bgm_menu), SOUND_PCM_CH2);
        }
        SYS_doVBlankProcess();
    }

    while (TRUE) {
        if (!XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM2_playPCM(FAR_SAFE(bgm_menu, sizeof(bgm_menu)), sizeof(bgm_menu), SOUND_PCM_CH2);
        }

        timerPisca++;
        if (timerPisca >= 25) {
            timerPisca = 0;
            mostra = !mostra;
            if (mostra) {
                VDP_drawText("PRESS START", 22, 25);
                VDP_drawText("TO CONTINUE", 22, 26);
            } else {
                VDP_clearText(22, 25, 11);
                VDP_clearText(22, 26, 11);
            }
        }

        if (JOY_readJoypad(JOY_1) & BUTTON_START) break;
        SYS_doVBlankProcess();
    }

    // Aguarda soltar START antes de iniciar a sequência de curiosidades
    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        if (!XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM2_playPCM(FAR_SAFE(bgm_menu, sizeof(bgm_menu)), sizeof(bgm_menu), SOUND_PCM_CH2);
        }
        SYS_doVBlankProcess();
    }

    // Carrega as paletas dos sprites mantendo a cor dourada do texto (índice 31)
    PAL_setPalette(PAL1, spr_idle.palette->data, CPU);
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFAA00));
    PAL_setPalette(PAL2, spr_aranha.palette->data, CPU);
    PAL_setPalette(PAL3, spr_disjuntor.palette->data, CPU);

    Sprite* sprCuriosidade = NULL;
    bool pularCreditos = FALSE;

    for (u8 tela = 0; tela < 7 && !pularCreditos; tela++) {
        VDP_clearTextArea(15, 16, 25, 11);

        if (sprCuriosidade != NULL) {
            SPR_releaseSprite(sprCuriosidade);
            sprCuriosidade = NULL;
        }

        VDP_setTextPalette(PAL1);
        PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFAA00));

        switch (tela) {
            case 0: // Curiosidade 1: Aranha
                PAL_setPalette(PAL2, spr_aranha.palette->data, CPU);
                sprCuriosidade = SPR_addSprite(&spr_aranha, 90, 168, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
                VDP_drawText("CURIOSIDADE:",            17, 19);
                VDP_drawText("Visio faltou no 2JOIN",   17, 21);
                VDP_drawText("com a desculpa de que",   17, 22);
                VDP_drawText("foi picado por uma",      17, 23);
                VDP_drawText("aranha!",                 17, 24);
                break;

            case 1: // Curiosidade 2: Disjuntor
                sprCuriosidade = SPR_addSprite(&spr_disjuntor, 82, 168, TILE_ATTR(PAL3, TRUE, FALSE, FALSE));
                VDP_drawText("CURIOSIDADE:",            17, 19);
                VDP_drawText("Algumas gambiarras",      17, 21);
                VDP_drawText("podem derrubar a rede",   17, 22);
                VDP_drawText("eletrica varias vezes!",  17, 23);
                break;

            case 2: // Curiosidade 3: N64
                PAL_setPalette(PAL2, spr_n64.palette->data, CPU);
                sprCuriosidade = SPR_addSprite(&spr_n64, 94, 170, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
                VDP_drawText("CURIOSIDADE:",            17, 19);
                VDP_drawText("O controle nao presta",   17, 21);
                VDP_drawText("(mas so o VISIO GOSTA)!", 17, 22);
                break;

            case 3: // Curiosidade 4: Narebinha (Gotty)
                sprCuriosidade = SPR_addSprite(&spr_idle, 90, 162, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
                VDP_drawText("CURIOSIDADE:",            17, 19);
                VDP_drawText("O Narebinha foi",         17, 21);
                VDP_drawText("inspirado no cara que",   17, 22);
                VDP_drawText("apertou o START pela",    17, 23);
                VDP_drawText("primeira vez!",           17, 24);
                break;

            case 4: // Créditos
                VDP_drawText("CREDITOS:",               22, 18);
                VDP_drawText("Programacao:",            21, 20);
                VDP_drawText("Henrique Beira",          20, 21);
                VDP_drawText("Arte:",                   24, 23);
                VDP_drawText("Thiago Gualtieri",        19, 24);
                break;

            case 5: // Playtesters
                VDP_drawText("PLAYTESTERS:",            21, 19);
                VDP_drawText("Joci, Stakowian",         20, 21);
                VDP_drawText("e Seba.",                 24, 22);
                break;

            case 6: // Obrigado
                VDP_drawText("OBRIGADO POR FAZER",      18, 20);
                VDP_drawText("PARTE DA NOSSA",          20, 21);
                VDP_drawText("HISTORIA!",               23, 22);
                break;
        }

        // Espera 5 segundos (300 frames a 60Hz) ou sai direto ao apertar A, B ou C
        for (u16 f = 0; f < 300; f++) {
            if (!XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
                XGM2_playPCM(FAR_SAFE(bgm_menu, sizeof(bgm_menu)), sizeof(bgm_menu), SOUND_PCM_CH2);
            }

            if (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C)) {
                pularCreditos = TRUE;
                break;
            }

            SPR_update();
            SYS_doVBlankProcess();
        }
    }

    // Fade out suave para preto no encerramento antes de voltar à tela inicial
    PAL_fadeOutAll(60, FALSE);

    if (sprCuriosidade != NULL) {
        SPR_releaseSprite(sprCuriosidade);
    }
    SPR_update();

    XGM2_stopPCM(SOUND_PCM_CH2);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);
    VDP_setTextPalette(PAL0);
}
