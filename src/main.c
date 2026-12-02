#include "jogo.h"

int main(bool hard)
{
    JOY_init();
    SPR_init();
    XGM2_loadDriver(TRUE);

    while(TRUE)
    {    
        executarTelaInicial();
        executarTelaTutorial();
        SPR_reset();
        inicializarFonteHUD();

        // Desenha o fundo do galpão no plano BG_B usando a PAL0
        VDP_clearPlane(BG_B, TRUE);
        PAL_setPalette(PAL0, bg_gameplay.palette->data, CPU);
        VDP_setBackgroundColor(0);
        VDP_drawImageEx(BG_B, &bg_gameplay, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);
        SPR_initEx(260);

        Inimigo n64[MAX_N64];
        Inimigo aranha[MAX_ARANHA];
        Inimigo disjuntor[MAX_DISJUNTOR];
        Inimigo pneu;
        Tiro tirosInimigo[MAX_TIROS_INIMIGO];
        inicializarInimigos(n64, aranha, disjuntor, &pneu, tirosInimigo);

        // --- INÍCIO DA FASE ---
        u32 pontos = 0;
        u16 edicao = 1;
        u16 timerEdicao = 0;

        PAL_setPalette(PAL1, spr_idle.palette->data, CPU);
        PAL_setPalette(PAL2, spr_aranha.palette->data, DMA);
        PAL_setPalette(PAL3, spr_disjuntor.palette->data, DMA);
        PAL_setColor(49, RGB24_TO_VDPCOLOR(0xEE1111));

        SYS_setHIntCallback(onHBlankToasty);
        VDP_setHIntCounter(164);
        VDP_setHInterrupt(TRUE);

        VDP_setTextPalette(PAL1);
        PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));

        atualizarContadorEdicao(edicao);
        atualizarPlacar(pontos);

        Player player;
        Tiro tiros[MAX_TIROS];
        inicializarTilesBarraCombo();
        inicializarPlayer(&player, tiros);
        Estilhaco estilhacos[MAX_ESTILHACOS];
        inicializarEstilhacos(estilhacos);
        atualizarBarraCombo(&player);
        XGM2_playPCM(bgm_jogo, sizeof(bgm_jogo), SOUND_PCM_CH2, 1);

        while(TRUE)
        {
            // Atalho de debug: segurar X + Y + Z + START avança direto para a tela de Score
            u16 joyDebug = JOY_readJoypad(JOY_1);
            if ((joyDebug & (BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_START)) ==
                (BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_START)) {
                XGM2_stopPCM(SOUND_PCM_CH2);
                break;
            }

            // Encerra a fase somente quando a música acabar por completo
            if (edicao > 2 && !XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
                break;
            }

            timerEdicao++;
            // Meio segundo (30 frames) antes do 50 2JOIN, escurece apenas o fundo (PAL0)
            if (edicao == 49 && timerEdicao == 30) {
                PAL_fadeOut(0, 15, 30, TRUE);
            }

            if (timerEdicao >= 60) {
                timerEdicao = 0;
                if (edicao < 100) {
                    edicao++;
                    atualizarContadorEdicao(edicao);

                    // Ao atingir 50 2JOIN, troca o cenário e faz o fade in garantido de 0,5s
                    if (edicao == 50) {
                        VDP_setHInterrupt(FALSE);
                        VDP_clearPlane(BG_B, TRUE);
                        VDP_drawImageEx(BG_B, &bg_gameplay2, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, CPU);
                        PAL_fadeIn(0, 15, bg_gameplay2.palette->data, 30, FALSE);
                        PAL_setPalette(PAL0, bg_gameplay2.palette->data, CPU);
                        PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));
                        VDP_setHInterrupt(TRUE);
                    }
                }
            }

            // Congela movimento, lógica e animações dos sprites ao atingir 100 2JOIN
            if (edicao < 100) {
                atualizarPlayerETiros(&player, tiros, n64, aranha, disjuntor, &pneu, estilhacos, &pontos);
                atualizarInimigosETiros(n64, aranha, disjuntor, &pneu, tirosInimigo, &player, edicao);
                atualizarEstilhacos(estilhacos);

                atualizarSomDanoPSG();
                PAL_setPalette(PAL0, (edicao >= 50) ? bg_gameplay2.palette->data : bg_gameplay.palette->data, DMA);
                PAL_setPalette(PAL3, spr_disjuntor.palette->data, DMA);
                PAL_setColor(49, RGB24_TO_VDPCOLOR(0xEE1111));
                PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));
                SPR_update();
            }

            SYS_doVBlankProcess();
        }

        VDP_setHInterrupt(FALSE);
        PSG_setEnvelope(3, PSG_ENVELOPE_MIN);
        PSG_setEnvelope(2, PSG_ENVELOPE_MIN);
        PSG_setEnvelope(1, PSG_ENVELOPE_MIN);
        PSG_setEnvelope(0, PSG_ENVELOPE_MIN);

        while (XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
            SYS_doVBlankProcess();
        }

        executarTelaFinal(pontos);
    }

    return 0;
}
