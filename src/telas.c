#include "jogo.h"

static u16 tileHudBase = 0;

// Desenho dos números 0-9 usando apenas 'F' (índice 15 = branco puro)
static const u32 glyphsHUD[10][8] = {
    // '0'
    { 0x00FFFF00, 0x0FFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0x0FFFFFF0, 0x00FFFF00 },
    // '1'
    { 0x000FF000, 0x00FFFF00, 0x0FFFFF00, 0x00FFFF00, 0x00FFFF00, 0x00FFFF00, 0x0FFFFFF0, 0x0FFFFFF0 },
    // '2'
    { 0x0FFFFF00, 0xFFFFFFF0, 0x0F000FFF, 0x00FFFFF0, 0x0FFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0xFFFFFFF0 },
    // '3'
    { 0x0FFFFF00, 0xFFFFFFF0, 0x00000FFF, 0x00FFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    // '4'
    { 0x000FFF00, 0x00FFFF00, 0x0FFFFF00, 0xFFF0FF00, 0xFFFFFFF0, 0x0000FF00, 0x0000FF00, 0x0000FF00 },
    // '5'
    { 0xFFFFFFF0, 0xFFFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    // '6'
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    // '7'
    { 0xFFFFFFF0, 0xFFFFFFF0, 0x00000FFF, 0x0000FFF0, 0x000FFF00, 0x00FFF000, 0x00FFF000, 0x00FF0000 },
    // '8'
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00FFF, 0x0FFFFF00, 0xFFF00FFF, 0xFFF00FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    // '9'
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00FFF, 0xFFFFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 }
};

// Desenho das letras 'J', 'O', 'I', 'N' usando apenas 'F' (índice 15 = branco puro)
static const u32 glyphsJOIN[4][8] = {
    // 'J'
    { 0x000FFFF0, 0x0000FFF0, 0x0000FFF0, 0x0000FFF0, 0x0F00FFF0, 0xFFF0FFF0, 0x0FFFFF00, 0x00FFF000 },
    // 'O'
    { 0x00FFFF00, 0x0FFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0x0FFFFFF0, 0x00FFFF00 },
    // 'I'
    { 0x0FFFFF00, 0x0FFFFF00, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x0FFFFF00, 0x0FFFFF00 },
    // 'N'
    { 0xFF000FF0, 0xFFF00FFF, 0xFFFF0FFF, 0xFFFFFFFF, 0xFFF0FFFF, 0xFFF00FFF, 0xFFF00FFF, 0xFF000FF0 }
};

// Interior vazio da barra usando 'E' (índice 14 = escuro) e borda 'F' (índice 15 = branco)
static const u32 tileVazio[8] = {
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF,
    0xFEEEEEEF
};

void inicializarFonteHUD(void) {
    tileHudBase = TILE_SYSTEM_INDEX - 16;

    for (u8 d = 0; d < 10; d++) {
        VDP_loadTileData(glyphsHUD[d], tileHudBase + d, 1, CPU);
    }
    for (u8 c = 0; c < 4; c++) {
        VDP_loadTileData(glyphsJOIN[c], tileHudBase + 10 + c, 1, CPU);
    }
}

void atualizarContadorEdicao(u16 edicao) {
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));

    if (edicao >= 100) {
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 1),  2, 1); // '1'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 0),  3, 1); // '0'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 0),  4, 1); // '0'
        VDP_setTileMapXY(BG_A, 0, 5, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 2),  6, 1); // '2'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 10), 7, 1); // 'J'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 11), 8, 1); // 'O'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 12), 9, 1); // 'I'
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 13), 10, 1); // 'N'
    } else {
        u8 dez = (edicao / 10) % 10;
        u8 uni = edicao % 10;

        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + dez), 2, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + uni), 3, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 2),   5, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 10),  6, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 11),  7, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 12),  8, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 13),  9, 1);
    }
}

void atualizarPlacar(u32 pontos) {
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));

    u32 temp = pontos;
    for (s8 i = 4; i >= 0; i--) {
        u8 digito = temp % 10;
        temp /= 10;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + digito), 33 + i, 1);
    }
}

void executarTelaInicial(void) {
    PAL_setPalette(PAL0, img_titulo.palette->data, CPU);
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));
    VDP_setTextPalette(PAL1);
    VDP_drawImageEx(BG_B, &img_titulo, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);
    XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);

    u8 timerPisca = 0;
    bool mostraTexto = TRUE;
    VDP_drawText("PRESS START 2 JOIN", 11, 15);

    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        SYS_doVBlankProcess();
    }

    // 0 = Música padrão PCM | 1 = Jazz FM (X) | 2 = Synth 80s (Y)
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
    } else {
        //XGM_stopPlayPCM(SOUND_PCM_CH2);
    }

    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);
    VDP_setTextPalette(PAL0);
}

static u32 hiScore = 0;

void executarTelaFinal(u32 pontos) {
    XGM_stopPlayPCM(SOUND_PCM_CH2);

    SPR_reset();
    SPR_update();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);

    // Atualiza o Hi-Score se a pontuação atual for maior
    if (pontos > hiScore) {
        hiScore = pontos;
    }

    // Inicia a música da tela inicial na tela de Score e créditos
    XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);

    // Carrega a paleta e a arte da tela final (Gotty à esquerda + logo à direita)
    PAL_setPalette(PAL0, img_final.palette->data, CPU);
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFAA00));
    VDP_setTextPalette(PAL1);

    VDP_drawImageEx(BG_B, &img_final, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);

    char txtScore[12];
    char txtHiScore[12];
    sprintf(txtScore, "%05lu", pontos);
    sprintf(txtHiScore, "%05lu", hiScore);

    VDP_drawText("Score",      25, 17);
    VDP_drawText(txtScore,   25, 18);

    VDP_drawText("Hi-Score",   24, 21);
    VDP_drawText(txtHiScore, 25, 22);

    // Pisca "PRESS START / TO CONTINUE"
    u8 timerPisca = 0;
    bool mostra = TRUE;

    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        if (!XGM_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);
        }
        SYS_doVBlankProcess();
    }

    while (TRUE) {
        if (!XGM_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);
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
        if (!XGM_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);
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
        // Limpa apenas as linhas 16 a 26 da área de texto (colunas 15 a 39)
        VDP_clearTextArea(15, 16, 25, 11);

        if (sprCuriosidade != NULL) {
            SPR_releaseSprite(sprCuriosidade);
            sprCuriosidade = NULL;
        }

        // Garante que a cor dourada da fonte (índice 31) continue ativa em todas as telas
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
                VDP_drawText("CREDITOS:",               23, 18);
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
            if (!XGM_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
                XGM_startPlayPCM(BGM_MENU_ID, 1, SOUND_PCM_CH2);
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

    XGM_stopPlayPCM(SOUND_PCM_CH2);
    VDP_clearPlane(BG_B, TRUE);
    VDP_clearTextArea(0, 0, 40, 28);
    VDP_setTextPalette(PAL0);
}

void executarTelaTutorial(void) {
    VDP_clearPlane(BG_A, FALSE);
    VDP_clearPlane(BG_B, FALSE);

    PAL_setPalette(PAL0, img_final.palette->data, DMA);
    VDP_drawImageEx(BG_B, &img_final, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, DMA);

    VDP_setTextPalette(PAL0);
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFCC00));

    VDP_drawText("Pneu:  1 tiro = 1 ponto", 16, 17);
    VDP_drawText("N64:       1t = 1 pt  ", 16, 18);
    VDP_drawText("Aranha:    2t = 2 pts ", 16, 19);
    VDP_drawText("Disjuntor: 3t = 3 pts ", 16, 20);
    VDP_drawText("2X: dobra os pontos   ", 16, 21);

    // Aguarda soltar START sem reiniciar a música
    while (JOY_readJoypad(JOY_1) & BUTTON_START) {
        SYS_doVBlankProcess();
    }

    u16 blinkTimer = 0;
    while (TRUE) {
        u16 joy = JOY_readJoypad(JOY_1);
        if (joy & BUTTON_START) {
            break;
        }

        blinkTimer++;
        if ((blinkTimer % 40) < 25) {
            VDP_drawText("APERTE START PARA JOGAR!", 15, 23);
        } else {
            VDP_clearText(15, 23, 24);
        }

        SYS_doVBlankProcess();
    }

    XGM_stopPlayPCM(SOUND_PCM_CH2_MSK);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
}

// Tiles sólidos coloridos para desenhar a barra vertical no BG_A
static const u32 tileMoldura[8] = {
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF
};

static const u32 tileCheio[8] = {
    0xF999999F, 0xF999999F, 0xF999999F, 0xF999999F,
    0xF999999F, 0xF999999F, 0xF999999F, 0xF999999F
};

void inicializarTilesBarraCombo(void) {
    u16 tileBarraBase = TILE_SYSTEM_INDEX - 20;

    // Carrega os 3 blocos logo abaixo do HUD sem colidir com o fundo (TILE_USER_INDEX)
    VDP_loadTileData(tileMoldura, tileBarraBase,     1, CPU);
    VDP_loadTileData(tileVazio,   tileBarraBase + 1, 1, CPU);
    VDP_loadTileData(tileCheio,   tileBarraBase + 2, 1, CPU);

    // PAL1: índice 17 (1) = cinza escuro | índice 30 (14) = fundo vazio | índice 25 (9) = roxo
    PAL_setColor(17, RGB24_TO_VDPCOLOR(0x111122));
    PAL_setColor(30, RGB24_TO_VDPCOLOR(0x222233));
    PAL_setColor(25, RGB24_TO_VDPCOLOR(0xCC33FF));
}

void atualizarBarraCombo(Player* p) {
    u16 tileBarraBase = TILE_SYSTEM_INDEX - 20;

    PAL_setColor(17, RGB24_TO_VDPCOLOR(0x111122));
    PAL_setColor(30, RGB24_TO_VDPCOLOR(0x222233));
    PAL_setColor(25, RGB24_TO_VDPCOLOR(0xCC33FF)); // Preenchimento roxo da barra

    u8 alturaTotal = 12;
    u8 blocosCheios = 0;

    if (p->multiplicador >= 8) {
        blocosCheios = alturaTotal;
    } else {
        blocosCheios = (p->killsNoNivel * alturaTotal) / p->metaProximoNivel;
    }

    // Topo e base da moldura branca na coluna 37
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tileBarraBase), 37, 8);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tileBarraBase), 37, 21);

    // Preenche de baixo para cima (y = 20 até y = 9)
    for (u8 i = 0; i < alturaTotal; i++) {
        u8 linhaY = 20 - i;
        u16 tileIdx = (i < blocosCheios) ? (tileBarraBase + 2) : (tileBarraBase + 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tileIdx), 37, linhaY);
    }

    // Atualiza o ícone 2X..8X acima da barra (x = 288, y = 44)
    if (p->multiplicador >= 2) {
        SPR_setAnim(p->spriteMult, p->multiplicador - 2);
        SPR_setVisibility(p->spriteMult, VISIBLE);
    } else {
        SPR_setVisibility(p->spriteMult, HIDDEN);
    }
}

void registrarAbateCombo(Player* p) {
    if (p->multiplicador < 8) {
        p->killsNoNivel++;
        if (p->killsNoNivel >= p->metaProximoNivel) {
            p->multiplicador++;
            p->killsNoNivel = 0;
            // Meta sobe de 2 em 2: 4 (para 2x), 6 (para 3x), 8 (para 4x)...
            p->metaProximoNivel = 4 + (p->multiplicador - 1) * 2;
            // Toca o "Toasty!" no canal 3 (prioridade 15) sem interromper música ou tiros
            XGM_startPlayPCM(SFX_TOASTY_ID, 15, SOUND_PCM_CH3);
            p->timerToasty = 65; // Faz o Visio_Toasty subir no canto direito!
        }
    }
    atualizarBarraCombo(p);
}

void resetarCombo(Player* p) {
    p->multiplicador = 1;
    p->killsNoNivel = 0;
    p->metaProximoNivel = 4;
    atualizarBarraCombo(p);
}

// Interrupção horizontal na linha 164: troca a PAL3 para o Toasty apenas na parte inferior da tela
HINTERRUPT_CALLBACK onHBlankToasty(void) {
    PAL_setPalette(PAL3, spr_toasty.palette->data, CPU);
}

void atualizarAnimacaoToasty(Player* p) {
    if (p->timerToasty > 0) {
        p->timerToasty--;

        s16 posY = 224;
        if (p->timerToasty > 50) {
            posY = 160 + ((p->timerToasty - 50) * 4);
        } else if (p->timerToasty > 15) {
            posY = 160;
        } else {
            posY = 160 + ((15 - p->timerToasty) * 4);
        }

        SPR_setPosition(p->spriteToasty, 248, posY);
        SPR_setVisibility(p->spriteToasty, VISIBLE);
    } else {
        SPR_setVisibility(p->spriteToasty, HIDDEN);
    }
}
static u8 timerSomDanoPSG = 0;

void tocarSomDanoPSG(void) {
    timerSomDanoPSG = 9; // Impacto rápido e com volume máximo

    // Soma os 3 canais de onda quadrada (0, 1 e 2) + ruído (3) no volume máximo (0)
    PSG_setFrequency(0, 380);
    PSG_setFrequency(1, 385);
    PSG_setFrequency(2, 190); // Uma oitava abaixo para dar peso

    PSG_setEnvelope(0, PSG_ENVELOPE_MAX);
    PSG_setEnvelope(1, PSG_ENVELOPE_MAX);
    PSG_setEnvelope(2, PSG_ENVELOPE_MAX);

    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK4);
    PSG_setEnvelope(3, PSG_ENVELOPE_MAX);
}

void atualizarSomDanoPSG(void) {
    if (timerSomDanoPSG > 0) {
        timerSomDanoPSG--;

        u16 freq = 50;
        if (timerSomDanoPSG == 8)      freq = 280;
        else if (timerSomDanoPSG == 7) freq = 200;
        else if (timerSomDanoPSG == 6) freq = 140;
        else if (timerSomDanoPSG == 5) freq = 100;
        else if (timerSomDanoPSG == 4) freq = 75;
        else if (timerSomDanoPSG == 3) freq = 55;

        PSG_setFrequency(0, freq);
        PSG_setFrequency(1, freq + 4);
        PSG_setFrequency(2, freq / 2);

        // Mantém o volume máximo nos primeiros frames e atenua no final
        u8 env = (timerSomDanoPSG > 4) ? 0 : ((4 - timerSomDanoPSG) * 3);
        if (env > 15) env = 15;

        PSG_setEnvelope(0, env);
        PSG_setEnvelope(1, env);
        PSG_setEnvelope(2, env);

        if (timerSomDanoPSG <= 4) {
            PSG_setEnvelope(3, PSG_ENVELOPE_MIN);
        } else {
            PSG_setEnvelope(3, env);
        }

        if (timerSomDanoPSG == 0) {
            PSG_setEnvelope(0, PSG_ENVELOPE_MIN);
            PSG_setEnvelope(1, PSG_ENVELOPE_MIN);
            PSG_setEnvelope(2, PSG_ENVELOPE_MIN);
            PSG_setEnvelope(3, PSG_ENVELOPE_MIN);
        }
    }
}

// 4 tiles seguidos (16x16 total): 1º tile tem o fragmento 8x8, os outros 3 ficam transparentes (0)
static const u32 tileEstilhaco[32] = {
    // Tile 0 (canto superior esquerdo - o único visível!)
    0x00111000, 0x01223100, 0x12332210, 0x13223310,
    0x01232100, 0x00121000, 0x00010000, 0x00000000,
    // Tiles 1, 2 e 3 (transparentes para não aparecer lixo ao lado)
    0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0
};

static u8 timerEstilhacos = 0;

void inicializarEstilhacos(Estilhaco estilhacos[]) {
    u16 tileEstilhacoBase = TILE_SYSTEM_INDEX - 24;
    VDP_loadTileData(tileEstilhaco, tileEstilhacoBase, 4, CPU);

    for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
        estilhacos[i].sprite = SPR_addSpriteEx(&spr_tiros, 0, -16, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, tileEstilhacoBase), SPR_FLAG_AUTO_VISIBILITY);
        SPR_setVRAMTileIndex(estilhacos[i].sprite, tileEstilhacoBase);
        SPR_setVisibility(estilhacos[i].sprite, HIDDEN);
    }
}

void dispararEstilhacos(Estilhaco estilhacos[], const SpriteDefinition* spriteDef, u8 paleta, s16 centroX, s16 centroY) {
    static const s8 velX[] = { -3,  3, -2,  2 };
    static const s8 velY[] = { -3, -3,  1,  1 };
    static const bool hFlip[] = { FALSE, TRUE, FALSE, TRUE };
    static const bool vFlip[] = { FALSE, FALSE, TRUE, TRUE };
    u16 tileEstilhacoBase = TILE_SYSTEM_INDEX - 24;

    timerEstilhacos = 14;

    for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
        estilhacos[i].x = centroX - 4;
        estilhacos[i].y = centroY - 4;
        estilhacos[i].vx = velX[i];
        estilhacos[i].vy = velY[i];

        SPR_setPalette(estilhacos[i].sprite, paleta);
        SPR_setVRAMTileIndex(estilhacos[i].sprite, tileEstilhacoBase);
        SPR_setHFlip(estilhacos[i].sprite, hFlip[i]);
        SPR_setVFlip(estilhacos[i].sprite, vFlip[i]);
        SPR_setPosition(estilhacos[i].sprite, estilhacos[i].x, estilhacos[i].y);
        SPR_setVisibility(estilhacos[i].sprite, VISIBLE);
    }
}

void atualizarEstilhacos(Estilhaco estilhacos[]) {
    if (timerEstilhacos > 0) {
        timerEstilhacos--;

        for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
            estilhacos[i].x += estilhacos[i].vx;
            estilhacos[i].y += estilhacos[i].vy;
            estilhacos[i].vy++;

            SPR_setPosition(estilhacos[i].sprite, estilhacos[i].x, estilhacos[i].y);
            if (timerEstilhacos < 6) {
                SPR_setVisibility(estilhacos[i].sprite, (timerEstilhacos % 2 == 0) ? VISIBLE : HIDDEN);
            }
        }

        if (timerEstilhacos == 0) {
            for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
                SPR_setVisibility(estilhacos[i].sprite, HIDDEN);
            }
        }
    }
}
