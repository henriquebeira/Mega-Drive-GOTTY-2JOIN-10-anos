#include "jogo.h"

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
    timerSomDanoPSG = 9;

    PSG_setFrequency(0, 380);
    PSG_setFrequency(1, 385);
    PSG_setFrequency(2, 190);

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

#define N_TILES_ESTILHACO 32

// Gera dinamicamente o tile 8x8 do fragmento usando 3 índices de cor reais do inimigo destruído
static void carregarTileEstilhacoColorido(u16 tileBase, u8 cBorda, u8 cMeio, u8 cCentro) {
    u32 b = cBorda, m = cMeio, c = cCentro;
    u32 tiles[N_TILES_ESTILHACO] = {
        (b<<20) | (b<<16) | (b<<12),
        (b<<24) | (m<<20) | (m<<16) | (c<<12) | (b<<8),
        (b<<28) | (m<<24) | (c<<20) | (c<<16) | (m<<12) | (m<<8) | (b<<4),
        (b<<28) | (c<<24) | (m<<20) | (m<<16) | (c<<12) | (c<<8) | (b<<4),
        (b<<24) | (m<<20) | (c<<16) | (m<<12) | (b<<8),
        (b<<20) | (m<<16) | (b<<12),
        (b<<16),
        0x00000000,
        0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0
    };
    VDP_loadTileData(tiles, tileBase, 4, CPU);
}

static u8 timerEstilhacos = 0;

void inicializarEstilhacos(Estilhaco estilhacos[]) {
    u16 tileEstilhacoBase = TILE_SYSTEM_INDEX - 24;
    carregarTileEstilhacoColorido(tileEstilhacoBase, 1, 2, 3);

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

    u8 cBorda = 1, cMeio = 2, cCentro = 3;
    if (spriteDef == &spr_aranha) {
        cBorda = 2; cMeio = 4; cCentro = 6;
    } else if (spriteDef == &spr_n64) {
        cBorda = 15; cMeio = 8; cCentro = 11;
    } else if (spriteDef == &spr_disjuntor) {
        cBorda = 15; cMeio = 5; cCentro = 9;
    } else if (spriteDef == &spr_pneu) {
        cBorda = 15; cMeio = 2; cCentro = 4;
    }

    carregarTileEstilhacoColorido(tileEstilhacoBase, cBorda, cMeio, cCentro);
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
