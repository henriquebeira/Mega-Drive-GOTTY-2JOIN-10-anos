#include "jogo.h"

void inicializarTirosInimigo(Tiro tirosInimigo[]) {
    for (u8 i = 0; i < MAX_TIROS_INIMIGO; i++) {
        tirosInimigo[i].sprite = SPR_addSprite(&spr_tiros, 0, -16, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        tirosInimigo[i].ativo = FALSE;
        SPR_setVisibility(tirosInimigo[i].sprite, HIDDEN);
    }
}

void dispararTiroInimigo(Inimigo* inimigo, Tiro tirosInimigo[], s16 playerX, s16 playerY) {
    for (u8 i = 0; i < MAX_TIROS_INIMIGO; i++) {
        if (!tirosInimigo[i].ativo) {
            tirosInimigo[i].ativo = TRUE;
            SPR_setVFlip(tirosInimigo[i].sprite, FALSE);
            SPR_setHFlip(tirosInimigo[i].sprite, FALSE);

            if (inimigo->tipo == TIPO_N64) {
                SPR_setPalette(tirosInimigo[i].sprite, PAL1);
                SPR_setAnim(tirosInimigo[i].sprite, 1);
                tirosInimigo[i].x = inimigo->x + 4;
                tirosInimigo[i].y = inimigo->y + 20;
                tirosInimigo[i].vx = 0;
                tirosInimigo[i].vy = 2;
            } else {
                SPR_setPalette(tirosInimigo[i].sprite, PAL0);
                SPR_setAnim(tirosInimigo[i].sprite, 2);
                tirosInimigo[i].x = inimigo->x + 8;
                tirosInimigo[i].y = inimigo->y + 24;

                s16 centroAlvoX = playerX + 24;
                s16 centroAlvoY = playerY + 24;
                s16 centroTiroX = tirosInimigo[i].x + 8;
                s16 centroTiroY = tirosInimigo[i].y + 8;

                s16 dx = centroAlvoX - centroTiroX;
                s16 dy = centroAlvoY - centroTiroY;
                if (dy < 16) dy = 16;

                s16 dist = abs(dx) + abs(dy);
                s16 velocidade = 2;

                tirosInimigo[i].vx = (dx * velocidade) / dist;
                tirosInimigo[i].vy = (dy * velocidade) / dist;

                // Mantém o movimento diagonal mesmo quando a velocidade é 2
                if (tirosInimigo[i].vx == 0 && abs(dx) > 24) {
                    tirosInimigo[i].vx = (dx > 0) ? 1 : -1;
                }
                if (tirosInimigo[i].vy < 1) tirosInimigo[i].vy = 1;
            }

            SPR_setPosition(tirosInimigo[i].sprite, tirosInimigo[i].x, tirosInimigo[i].y);
            SPR_setVisibility(tirosInimigo[i].sprite, VISIBLE);
            break;
        }
    }
}

void atualizarTirosInimigo(Tiro tirosInimigo[], Player* player) {
    for (u8 i = 0; i < MAX_TIROS_INIMIGO; i++) {
        if (tirosInimigo[i].ativo) {
            tirosInimigo[i].x += tirosInimigo[i].vx;
            tirosInimigo[i].y += tirosInimigo[i].vy;

            if (tirosInimigo[i].x < -16 || tirosInimigo[i].x > 320 || tirosInimigo[i].y < -16 || tirosInimigo[i].y > 224) {
                tirosInimigo[i].ativo = FALSE;
                SPR_setVisibility(tirosInimigo[i].sprite, HIDDEN);
            } else {
                SPR_setPosition(tirosInimigo[i].sprite, tirosInimigo[i].x, tirosInimigo[i].y);
                if (player->timerPiscaDano == 0 &&
                    tirosInimigo[i].x + 12 > player->x + 8 && tirosInimigo[i].x + 4 < player->x + 24 &&
                    tirosInimigo[i].y + 12 > player->y + 8 && tirosInimigo[i].y + 4 < player->y + 32) {
                    tirosInimigo[i].ativo = FALSE;
                    SPR_setVisibility(tirosInimigo[i].sprite, HIDDEN);
                    player->timerPiscaDano = 60;
                    tocarSomDanoPSG();
                    resetarCombo(player);
                }
            }
        }
    }
}
