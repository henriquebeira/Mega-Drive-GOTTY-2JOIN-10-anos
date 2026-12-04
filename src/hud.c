#include "jogo.h"

static u16 tileHudBase = 0;

// Desenho dos números 0-9 usando apenas 'F' (índice 15 = branco puro)
static const u32 glyphsHUD[10][8] = {
    { 0x00FFFF00, 0x0FFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0x0FFFFFF0, 0x00FFFF00 },
    { 0x000FF000, 0x00FFFF00, 0x0FFFFF00, 0x00FFFF00, 0x00FFFF00, 0x00FFFF00, 0x0FFFFFF0, 0x0FFFFFF0 },
    { 0x0FFFFF00, 0xFFFFFFF0, 0x0F000FFF, 0x00FFFFF0, 0x0FFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0xFFFFFFF0 },
    { 0x0FFFFF00, 0xFFFFFFF0, 0x00000FFF, 0x00FFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    { 0x000FFF00, 0x00FFFF00, 0x0FFFFF00, 0xFFF0FF00, 0xFFFFFFF0, 0x0000FF00, 0x0000FF00, 0x0000FF00 },
    { 0xFFFFFFF0, 0xFFFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00000, 0xFFFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    { 0xFFFFFFF0, 0xFFFFFFF0, 0x00000FFF, 0x0000FFF0, 0x000FFF00, 0x00FFF000, 0x00FFF000, 0x00FF0000 },
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00FFF, 0x0FFFFF00, 0xFFF00FFF, 0xFFF00FFF, 0xFFFFFFF0, 0x0FFFFF00 },
    { 0x0FFFFF00, 0xFFFFFFF0, 0xFFF00FFF, 0xFFFFFFF0, 0x00000FFF, 0x0F000FFF, 0xFFFFFFF0, 0x0FFFFF00 }
};

// Desenho das letras 'J', 'O', 'I', 'N' usando apenas 'F' (índice 15 = branco puro)
static const u32 glyphsJOIN[4][8] = {
    { 0x000FFFF0, 0x0000FFF0, 0x0000FFF0, 0x0000FFF0, 0x0F00FFF0, 0xFFF0FFF0, 0x0FFFFF00, 0x00FFF000 },
    { 0x00FFFF00, 0x0FFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0x0FFFFFF0, 0x00FFFF00 },
    { 0x0FFFFF00, 0x0FFFFF00, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x0FFFFF00, 0x0FFFFF00 },
    { 0xFF000FF0, 0xFFF00FFF, 0xFFFF0FFF, 0xFFFFFFFF, 0xFFF0FFFF, 0xFFF00FFF, 0xFFF00FFF, 0xFF000FF0 }
};

// --- TILES EXPLÍCITOS DA BARRA DE COMBO (SEM FLIP, 100% SIMÉTRICOS) ---
static const u32 tileTopoEsq[8] = {
    0x00000DDD, 0x000DDDDD, 0x00DDFFFF, 0x0DDFFFFF,
    0x0DFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF
};

static const u32 tileTopoDir[8] = {
    0xDDD00000, 0xDDDDD000, 0xFFFFDD00, 0xFFFFFDD0,
    0xFFFFFFD0, 0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD
};

static const u32 tileBaseEsq[8] = {
    0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF, 0x0DFFFFFF,
    0x0DDFFFFF, 0x00DDFFFF, 0x000DDDDD, 0x00000DDD
};

static const u32 tileBaseDir[8] = {
    0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFD0,
    0xFFFFFDD0, 0xFFFFDD00, 0xDDDDD000, 0xDDD00000
};

static const u32 tileVazioEsq[8] = {
    0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF,
    0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF, 0xDDFFFFFF
};

static const u32 tileVazioDir[8] = {
    0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD,
    0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD, 0xFFFFFFDD
};

static const u32 tileCheio1Esq[8] = { 0xDD111111, 0xDD111111, 0xDD111111, 0xDD111111, 0xDD111111, 0xDD111111, 0xDD111111, 0xDD111111 };
static const u32 tileCheio1Dir[8] = { 0x111111DD, 0x111111DD, 0x111111DD, 0x111111DD, 0x111111DD, 0x111111DD, 0x111111DD, 0x111111DD };

static const u32 tileCheio2Esq[8] = { 0xDD222222, 0xDD222222, 0xDD222222, 0xDD222222, 0xDD222222, 0xDD222222, 0xDD222222, 0xDD222222 };
static const u32 tileCheio2Dir[8] = { 0x222222DD, 0x222222DD, 0x222222DD, 0x222222DD, 0x222222DD, 0x222222DD, 0x222222DD, 0x222222DD };

static const u32 tileCheio3Esq[8] = { 0xDD333333, 0xDD333333, 0xDD333333, 0xDD333333, 0xDD333333, 0xDD333333, 0xDD333333, 0xDD333333 };
static const u32 tileCheio3Dir[8] = { 0x333333DD, 0x333333DD, 0x333333DD, 0x333333DD, 0x333333DD, 0x333333DD, 0x333333DD, 0x333333DD };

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
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 1),  2, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 0),  3, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 0),  4, 1);
        VDP_setTileMapXY(BG_A, 0, 5, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 2),  6, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 10), 7, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 11), 8, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 12), 9, 1);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + 13), 10, 1);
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
    if (pontos > 9999) pontos = 9999;
    u32 temp = pontos;
    for (s8 i = 3; i >= 0; i--) {
        u8 digito = temp % 10;
        temp /= 10;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + digito), 34 + i, 1);
    }
}

void inicializarTilesBarraCombo(void) {
    u16 b = TILE_SYSTEM_INDEX - 36;

    VDP_loadTileData(tileTopoEsq,   b + 0,  1, CPU);
    VDP_loadTileData(tileTopoDir,   b + 1,  1, CPU);
    VDP_loadTileData(tileBaseEsq,   b + 2,  1, CPU);
    VDP_loadTileData(tileBaseDir,   b + 3,  1, CPU);
    VDP_loadTileData(tileVazioEsq,  b + 4,  1, CPU);
    VDP_loadTileData(tileVazioDir,  b + 5,  1, CPU);
    VDP_loadTileData(tileCheio1Esq, b + 6,  1, CPU);
    VDP_loadTileData(tileCheio1Dir, b + 7,  1, CPU);
    VDP_loadTileData(tileCheio2Esq, b + 8,  1, CPU);
    VDP_loadTileData(tileCheio2Dir, b + 9,  1, CPU);
    VDP_loadTileData(tileCheio3Esq, b + 10, 1, CPU);
    VDP_loadTileData(tileCheio3Dir, b + 11, 1, CPU);
}

void atualizarBarraCombo(Player* p) {
    u16 b = TILE_SYSTEM_INDEX - 36;

    u8 alturaTotal = 12;
    u8 blocosCheios = 0;

    if (p->multiplicador >= 8) {
        blocosCheios = alturaTotal;
    } else {
        blocosCheios = (p->killsNoNivel * alturaTotal) / p->metaProximoNivel;
    }

    // Topo e Base arredondados sem flip
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + 0), 36, 7);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + 1), 37, 7);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + 2), 36, 20);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + 3), 37, 20);

    for (u8 i = 0; i < alturaTotal; i++) {
        u8 linhaY = 19 - i;
        u16 offset = 4; // Vazio
        if (i < blocosCheios) {
            if (i < 4)      offset = 6;  // Base
            else if (i < 8) offset = 8;  // Meio
            else            offset = 10; // Topo
        }
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offset),     36, linhaY);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offset + 1), 37, linhaY);
    }

    if (p->multiplicador >= 2) {
        SPR_setPalette(p->spriteMult, PAL3);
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
            p->metaProximoNivel = 2 + p->multiplicador;
            XGM_startPlayPCM(SFX_TOASTY_ID, 15, SOUND_PCM_CH3);
            p->timerToasty = 65;
        }
    }
    atualizarBarraCombo(p);
}

void resetarCombo(Player* p) {
    p->multiplicador = 1;
    p->killsNoNivel = 0;
    p->metaProximoNivel = 3;
    atualizarBarraCombo(p);
}
