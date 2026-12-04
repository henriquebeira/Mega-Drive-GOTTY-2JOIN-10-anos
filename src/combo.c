#include "jogo.h"

static u8 ultimoMultVisivel = 0;

// --- BARRA FINA (12px de largura total: 6px à esquerda + 6px à direita) ---
static const u32 tileTopoVazioEsq[8] = { 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFE000, 0xFFFEE000, 0xFFEEE000, 0xEEE00000, 0x00000000 };
static const u32 tileTopoVazioDir[8] = { 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x000EFFFF, 0x000EEFFF, 0x000EEEFF, 0x00000EEE, 0x00000000 };

static const u32 tileTopoCheioEsq[8] = { 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666E000, 0x666EE000, 0x66EEE000, 0xEEE00000, 0x00000000 };
static const u32 tileTopoCheioDir[8] = { 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x000E6666, 0x000EE666, 0x000EEE66, 0x00000EEE, 0x00000000 };

static const u32 tileBaseVazioEsq[8] = { 0x00000000, 0xEEE00000, 0xFFEEE000, 0xFFFEE000, 0xFFFFE000, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00 };
static const u32 tileBaseVazioDir[8] = { 0x00000000, 0x00000EEE, 0x000EEEFF, 0x000EEFFF, 0x000EFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF };

static const u32 tileBaseCheioEsq[8] = { 0x00000000, 0xEEE00000, 0x44EEE000, 0x444EE000, 0x4444E000, 0x4444EE00, 0x4444EE00, 0x4444EE00 };
static const u32 tileBaseCheioDir[8] = { 0x00000000, 0x00000EEE, 0x000EEE44, 0x000EE444, 0x000E4444, 0x00EE4444, 0x00EE4444, 0x00EE4444 };

static const u32 tileVazioEsq[8] = { 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00, 0xFFFFEE00 };
static const u32 tileVazioDir[8] = { 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF, 0x00EEFFFF };

static const u32 tileCheio1Esq[8] = { 0x4444EE00, 0x4444EE00, 0x4444EE00, 0x4444EE00, 0x4444EE00, 0x4444EE00, 0x4444EE00, 0x4444EE00 };
static const u32 tileCheio1Dir[8] = { 0x00EE4444, 0x00EE4444, 0x00EE4444, 0x00EE4444, 0x00EE4444, 0x00EE4444, 0x00EE4444, 0x00EE4444 };

static const u32 tileCheio2Esq[8] = { 0x5555EE00, 0x5555EE00, 0x5555EE00, 0x5555EE00, 0x5555EE00, 0x5555EE00, 0x5555EE00, 0x5555EE00 };
static const u32 tileCheio2Dir[8] = { 0x00EE5555, 0x00EE5555, 0x00EE5555, 0x00EE5555, 0x00EE5555, 0x00EE5555, 0x00EE5555, 0x00EE5555 };

static const u32 tileCheio3Esq[8] = { 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666EE00, 0x6666EE00 };
static const u32 tileCheio3Dir[8] = { 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x00EE6666, 0x00EE6666 };

void inicializarTilesBarraCombo(void) {
    u16 b = TILE_SYSTEM_INDEX - 40;
    ultimoMultVisivel = 0;

    VDP_loadTileData(tileTopoVazioEsq, b + 0,  1, CPU);
    VDP_loadTileData(tileTopoVazioDir, b + 1,  1, CPU);
    VDP_loadTileData(tileTopoCheioEsq, b + 2,  1, CPU);
    VDP_loadTileData(tileTopoCheioDir, b + 3,  1, CPU);
    VDP_loadTileData(tileBaseVazioEsq, b + 4,  1, CPU);
    VDP_loadTileData(tileBaseVazioDir, b + 5,  1, CPU);
    VDP_loadTileData(tileBaseCheioEsq, b + 6,  1, CPU);
    VDP_loadTileData(tileBaseCheioDir, b + 7,  1, CPU);
    VDP_loadTileData(tileVazioEsq,     b + 8,  1, CPU);
    VDP_loadTileData(tileVazioDir,     b + 9,  1, CPU);
    VDP_loadTileData(tileCheio1Esq,    b + 10, 1, CPU);
    VDP_loadTileData(tileCheio1Dir,    b + 11, 1, CPU);
    VDP_loadTileData(tileCheio2Esq,    b + 12, 1, CPU);
    VDP_loadTileData(tileCheio2Dir,    b + 13, 1, CPU);
    VDP_loadTileData(tileCheio3Esq,    b + 14, 1, CPU);
    VDP_loadTileData(tileCheio3Dir,    b + 15, 1, CPU);
}

void atualizarBarraCombo(Player* p) {
    u16 b = TILE_SYSTEM_INDEX - 40;

    u8 alturaTotal = 10;
    u8 blocosCheios = 0;

    if (p->multiplicador >= 8) {
        blocosCheios = alturaTotal;
    } else {
        blocosCheios = (p->killsNoNivel * alturaTotal) / p->metaProximoNivel;
    }

    // Topo em Y = 7 (56px)
    u16 offsetTopo = (blocosCheios >= alturaTotal) ? 2 : 0;
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offsetTopo),     36, 7);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offsetTopo + 1), 37, 7);

    // Base em Y = 18 (144px)
    u16 offsetBase = (blocosCheios > 0) ? 6 : 4;
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offsetBase),     36, 18);
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offsetBase + 1), 37, 18);

    // Corpo do meio de Y = 17 até Y = 8
    for (u8 i = 0; i < alturaTotal; i++) {
        u8 linhaY = 17 - i;
        u16 offset = 8; // Vazio
        if (i < blocosCheios) {
            if (i < 3)      offset = 10; // Base
            else if (i < 7) offset = 12; // Meio
            else            offset = 14; // Topo
        }
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offset),     36, linhaY);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, b + offset + 1), 37, linhaY);
    }

    // Só troca animação/visibilidade do sprite quando o nível do multiplicador realmente mudar (evita piscar!)
    if (p->multiplicador != ultimoMultVisivel) {
        ultimoMultVisivel = p->multiplicador;
        if (p->multiplicador >= 2) {
            SPR_setPalette(p->spriteMult, PAL3);
            SPR_setAnim(p->spriteMult, p->multiplicador - 2);
            SPR_setPosition(p->spriteMult, 284, 38);
            SPR_setVisibility(p->spriteMult, VISIBLE);
        } else {
            SPR_setVisibility(p->spriteMult, HIDDEN);
        }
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
