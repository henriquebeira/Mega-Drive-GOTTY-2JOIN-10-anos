#include "jogo.h"

// 4 tiles (16x16 total) da chama inclinada a 45 graus (apontando para baixo-direita)
// Cores: 0 = transparente, 15 (F) = branco/núcleo, 13 (D) = amarelo, 9 (9) = laranja
static const u32 tileTiroDiagonal[32] = {
    // Tile 0 (superior esquerdo - cauda da chama)
    0x00000000, 0x09000000, 0x09D00000, 0x009D0000,
    0x0009D900, 0x00009DD9, 0x000009DD, 0x0000009D,
    // Tile 1 (superior direito)
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x90000000, 0xD9000000,
    // Tile 2 (inferior esquerdo)
    0x00000009, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    // Tile 3 (inferior direito - ponta brilhante da chama)
    0xFD900000, 0xFFD90000, 0xFFFD9000, 0xDFFFD000,
    0x9DFFD900, 0x09DD9000, 0x00990000, 0x00000000
};

static u16 tileTiroDiagBase = 0;

void inicializarTirosInimigo(Tiro tirosInimigo[]) {
    tileTiroDiagBase = TILE_SYSTEM_INDEX - 28;
    VDP_loadTileData(tileTiroDiagonal, tileTiroDiagBase, 4, CPU);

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

            if (inimigo->tipo == TIPO_N64) {
                SPR_setAutoTileUpload(tirosInimigo[i].sprite, TRUE);
                SPR_setAnim(tirosInimigo[i].sprite, 0);
                SPR_setVFlip(tirosInimigo[i].sprite, TRUE);
                SPR_setHFlip(tirosInimigo[i].sprite, FALSE);
                tirosInimigo[i].x = inimigo->x + 4;
                tirosInimigo[i].y = inimigo->y + 20;
                tirosInimigo[i].vx = 0;
                tirosInimigo[i].vy = 3;
            } else {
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
                s16 velocidade = 3;

                tirosInimigo[i].vx = (dx * velocidade) / dist;
                tirosInimigo[i].vy = (dy * velocidade) / dist;
                if (tirosInimigo[i].vy < 1) tirosInimigo[i].vy = 1;

                // Usa o sprite inclinado a 45 graus desenhado por software na VRAM
                SPR_setAutoTileUpload(tirosInimigo[i].sprite, FALSE);
                SPR_setVRAMTileIndex(tirosInimigo[i].sprite, tileTiroDiagBase);
                SPR_setVFlip(tirosInimigo[i].sprite, FALSE);
                SPR_setHFlip(tirosInimigo[i].sprite, (tirosInimigo[i].vx < 0));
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
