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

// Extrai 1 tile real (8x8) do sprite do inimigo e recorta em formato de estilhaço sólido
static void carregarTileRealDoInimigo(u16 tileBase, const SpriteDefinition* spriteDef) {
    u32 tiles[N_TILES_ESTILHACO];
    memset(tiles, 0, sizeof(tiles));

    // Pneu (PAL1): pedaço sólido de borracha preta e cinza
    if (spriteDef == &spr_pneu) {
        tiles[0] = 0x00111000;
        tiles[1] = 0x01222100;
        tiles[2] = 0x12111210;
        tiles[3] = 0x12121210;
        tiles[4] = 0x01222100;
        tiles[5] = 0x00121000;
        tiles[6] = 0x00010000;
        tiles[7] = 0x00000000;
        VDP_loadTileData(tiles, tileBase, 4, CPU);
        return;
    }

    // N64 (PAL3): conta qual índice de cor aparece mais vezes na carcaça do controle
    if (spriteDef == &spr_n64) {
        const TileSet* ts = spriteDef->animations[0]->frames[0]->tileset;
        u16 contagem[16];
        memset(contagem, 0, sizeof(contagem));

        for (u16 t = 0; t < ts->numTile * 8; t++) {
            u32 linha = ts->tiles[t];
            for (u8 shift = 0; shift < 32; shift += 4) {
                u8 px = (linha >> shift) & 0xF;
                if (px != 0 && px != 15 && px != 1) {
                    contagem[px]++;
                }
            }
        }

        u8 corDominante = 10;
        u16 maior = 0;
        for (u8 idx = 2; idx < 15; idx++) {
            if (contagem[idx] > maior) {
                maior = contagem[idx];
                corDominante = idx;
            }
        }

        u32 c = corDominante;
        tiles[0] = 0x00FFF000;
        tiles[1] = 0x0F000F00 | (c<<20) | (c<<16) | (c<<12);
        tiles[2] = 0xF00000F0 | (c<<24) | (c<<20) | (c<<16) | (c<<12) | (c<<8);
        tiles[3] = 0xF00000F0 | (c<<24) | (c<<20) | (c<<16) | (c<<12) | (c<<8);
        tiles[4] = 0x0F000F00 | (c<<20) | (c<<16) | (c<<12);
        tiles[5] = 0x00F0F000 | (c<<16);
        tiles[6] = 0x000F0000;
        tiles[7] = 0x00000000;
        VDP_loadTileData(tiles, tileBase, 4, CPU);
        return;
    }

    // Aranha e Disjuntor: recorta o centro real sem buracos transparentes
    u32 mascara[8];
    mascara[0] = 0x00FFF000;
    mascara[1] = 0x0FFFFF00;
    mascara[2] = 0xFFFFFFF0;
    mascara[3] = 0xFFFFFFF0;
    mascara[4] = 0x0FFFFF00;
    mascara[5] = 0x00FFF000;
    mascara[6] = 0x000F0000;
    mascara[7] = 0x00000000;

    const TileSet* ts = spriteDef->animations[0]->frames[0]->tileset;
    u16 idxCentro = ts->numTile / 2;
    const u32* dadosReais = &ts->tiles[idxCentro * 8];

    for (u8 linha = 0; linha < 8; linha++) {
        tiles[linha] = dadosReais[linha] & mascara[linha];
    }

    VDP_loadTileData(tiles, tileBase, 4, CPU);
}

static u8 timerEstilhacos = 0;

void inicializarEstilhacos(Estilhaco estilhacos[]) {
    u16 tileEstilhacoBase = TILE_SYSTEM_INDEX - 24;
    carregarTileRealDoInimigo(tileEstilhacoBase, &spr_n64);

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

    // Copia um fragmento real do próprio sprite destruído!
    carregarTileRealDoInimigo(tileEstilhacoBase, spriteDef);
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
