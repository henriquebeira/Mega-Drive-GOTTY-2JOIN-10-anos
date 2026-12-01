#include "jogo.h"

// 4 tiles (16x16) do tiro vertical apontando para baixo (cores reais da PAL0 do img_final: 3=vermelho, 5=laranja, 6=amarelo, 15=branco)
static const u32 tileTiroVertical[32] = {
    // Tile 0 (superior esquerdo - cauda)
    0x00000300, 0x00003530, 0x00035653, 0x00035653,
    0x00356F65, 0x00356F65, 0x0356FF65, 0x0356FF65,
    // Tile 1 (superior direito)
    0x00300000, 0x03530000, 0x35653000, 0x35653000,
    0x56F65300, 0x56F65300, 0x6FF65300, 0x6FF65300,
    // Tile 2 (inferior esquerdo - ponta de fogo)
    0x0356FF65, 0x0356FF65, 0x00356F65, 0x00356F65,
    0x00035653, 0x00035653, 0x00003530, 0x00000300,
    // Tile 3 (inferior direito)
    0x6FF65300, 0x6FF65300, 0x56F65300, 0x56F65300,
    0x35653000, 0x35653000, 0x03530000, 0x00300000
};

// 4 tiles (16x16) da chama inclinada a 45 graus apontando para baixo-direita
static const u32 tileTiroDiagonal[32] = {
    // Tile 0 (superior esquerdo - cauda inclinada)
    0x00000000, 0x03000000, 0x03530000, 0x00353000,
    0x00035630, 0x00003565, 0x00000356, 0x00000035,
    // Tile 1 (superior direito)
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x30000000, 0x53000000,
    // Tile 2 (inferior esquerdo)
    0x00000003, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    // Tile 3 (inferior direito - ponta brilhante inclinada)
    0xF6530000, 0xFF653000, 0xFFF65300, 0x6FFF6300,
    0x56FFF630, 0x03566530, 0x00355300, 0x00033000
};

static u16 tileTiroVertBase = 0;
static u16 tileTiroDiagBase = 0;

void inicializarTirosInimigo(Tiro tirosInimigo[]) {
    tileTiroVertBase = TILE_SYSTEM_INDEX - 28;
    tileTiroDiagBase = TILE_SYSTEM_INDEX - 32;

    VDP_loadTileData(tileTiroVertical, tileTiroVertBase, 4, CPU);
    VDP_loadTileData(tileTiroDiagonal, tileTiroDiagBase, 4, CPU);

    for (u8 i = 0; i < MAX_TIROS_INIMIGO; i++) {
        tirosInimigo[i].sprite = SPR_addSprite(&spr_tiros, 0, -16, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        SPR_setAutoTileUpload(tirosInimigo[i].sprite, FALSE);
        SPR_setVRAMTileIndex(tirosInimigo[i].sprite, tileTiroVertBase);
        tirosInimigo[i].ativo = FALSE;
        SPR_setVisibility(tirosInimigo[i].sprite, HIDDEN);
    }
}

void dispararTiroInimigo(Inimigo* inimigo, Tiro tirosInimigo[], s16 playerX, s16 playerY) {
    for (u8 i = 0; i < MAX_TIROS_INIMIGO; i++) {
        if (!tirosInimigo[i].ativo) {
            tirosInimigo[i].ativo = TRUE;

            if (inimigo->tipo == TIPO_N64) {
                SPR_setVRAMTileIndex(tirosInimigo[i].sprite, tileTiroVertBase);
                SPR_setVFlip(tirosInimigo[i].sprite, FALSE);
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

                // Usa o sprite inclinado a 45 graus na diagonal (↘ ou ↙)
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
