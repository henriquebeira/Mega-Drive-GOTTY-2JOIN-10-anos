#include "jogo.h"

HINTERRUPT_CALLBACK onHBlankToasty(void) {
    vu16 *pwctrl = (vu16*) VDP_CTRL_PORT;
    vu32 *plctrl = (vu32*) VDP_CTRL_PORT;
    vu32 *pldata = (vu32*) VDP_DATA_PORT;
    const u32 *src = (const u32*) spr_toasty.palette->data;

    // Aguarda o exato início do próximo HBlank (bit 2 = HBlank flag)
    // para que toda a cópia ocorra fora da área visível da tela
    while ((*pwctrl & 0x0004) == 0);

    *plctrl = VDP_WRITE_CRAM_ADDR(96);
    *pldata = src[0];
    *pldata = src[1];
    *pldata = src[2];
    *pldata = src[3];
    *pldata = src[4];
    *pldata = src[5];
    *pldata = src[6];
    *pldata = src[7];
}

static u8 timerSomDanoPSG = 0;

void tocarSomDanoPSG(void) {
    timerSomDanoPSG = 9;

    PSG_setFrequency(0, 380);
    PSG_setFrequency(1, 385);
    PSG_setFrequency(2, 190);

    // No SN76489 (PSG): 0 = volume máximo, 15 = mudo.
    // Valor 3 reduz ~6 dB em relação ao máximo, deixando audível sem estourar.
    PSG_setEnvelope(0, 3);
    PSG_setEnvelope(1, 4);
    PSG_setEnvelope(2, 3);

    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK4);
    PSG_setEnvelope(3, 4);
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

        // Mantém em 3 nos primeiros frames e atenua 3 -> 6 -> 9 -> 12 -> 15 no final
        u8 env = (timerSomDanoPSG > 4) ? 3 : (3 + ((4 - timerSomDanoPSG) * 3));
        if (env > 15) env = 15;

        PSG_setEnvelope(0, env);
        PSG_setEnvelope(1, (env < 14) ? env + 1 : 15);
        PSG_setEnvelope(2, env);

        if (timerSomDanoPSG <= 4) {
            PSG_setEnvelope(3, PSG_ENVELOPE_MIN);
        } else {
            PSG_setEnvelope(3, (env < 14) ? env + 1 : 15);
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
#define SET_ROW(arr, i, val) (*(arr + (i)) = (val))
#define GET_ROW(arr, i) (*(arr + (i)))

static void carregarTileRealDoInimigo(u16 tileBase4, const SpriteDefinition* spriteDef, bool priorizarClaro) {
    u32 tiles[N_TILES_ESTILHACO];
    memset(tiles, 0, sizeof(tiles));

    u32 mascara[8];
    SET_ROW(mascara, 0, 0x00FFF000);
    SET_ROW(mascara, 1, 0x0FFFFF00);
    SET_ROW(mascara, 2, 0xFFFFFFF0);
    SET_ROW(mascara, 3, 0xFFFFFFF0);
    SET_ROW(mascara, 4, 0x0FFFFF00);
    SET_ROW(mascara, 5, 0x00FFF000);
    SET_ROW(mascara, 6, 0x000F0000);
    SET_ROW(mascara, 7, 0x00000000);

    const TileSet* ts = (*((*(spriteDef->animations))->frames))->tileset;
    const u16* palData = spriteDef->palette->data;

    u16 melhorTile = 0;
    u16 melhorScore = 0;
    for (u16 t = 0; t < ts->numTile; t++) {
        u16 score = 0;
        for (u8 l = 0; l < 8; l++) {
            u32 row = *(ts->tiles + t * 8 + l);
            for (u8 s = 0; s < 32; s += 4) {
                u8 px = (row >> s) & 0xF;
                if (px != 0 && px != 15) {
                    if (priorizarClaro) {
                        u16 cor = *(palData + px);
                        u8 r = (cor >> 1) & 0x7;
                        u8 g = (cor >> 5) & 0x7;
                        u8 b = (cor >> 9) & 0x7;
                        u8 brilho = r + g + b;
                        score += (brilho >= 4) ? 8 : 1;
                    } else {
                        score += 1;
                    }
                }
            }
        }
        if (score > melhorScore) {
            melhorScore = score;
            melhorTile = t;
        }
    }

    const u32* src = ts->tiles + melhorTile * 8;
    for (u8 l = 0; l < 8; l++) {
        SET_ROW(tiles, l, GET_ROW(src, l) & GET_ROW(mascara, l));
    }

    VDP_loadTileData(tiles, tileBase4, 4, CPU);
}

static u8 timerEstilhacos = 0;

void inicializarEstilhacos(Estilhaco estilhacos[]) {
    u16 base = TILE_SYSTEM_INDEX - 56;
    carregarTileRealDoInimigo(base + 0,  &spr_n64,       TRUE);
    carregarTileRealDoInimigo(base + 4,  &spr_aranha,    TRUE);
    carregarTileRealDoInimigo(base + 8,  &spr_disjuntor, FALSE);
    carregarTileRealDoInimigo(base + 12, &spr_pneu,      FALSE);

    for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
        estilhacos[i].sprite = SPR_addSpriteEx(&spr_tiros, 0, -16, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, base), SPR_FLAG_AUTO_VISIBILITY);
        SPR_setVRAMTileIndex(estilhacos[i].sprite, base);
        SPR_setVisibility(estilhacos[i].sprite, HIDDEN);
    }
}

void dispararEstilhacos(Estilhaco estilhacos[], const SpriteDefinition* spriteDef, u8 paleta, s16 centroX, s16 centroY) {
    static const s8 velX[] = { -3,  3, -2,  2 };
    static const s8 velY[] = { -3, -3,  1,  1 };
    static const bool hFlip[] = { FALSE, TRUE, FALSE, TRUE };
    static const bool vFlip[] = { FALSE, FALSE, TRUE, TRUE };

    u16 tileEscolhido = TILE_SYSTEM_INDEX - 56;
    if (spriteDef == &spr_aranha)         tileEscolhido += 4;
    else if (spriteDef == &spr_disjuntor) tileEscolhido += 8;
    else if (spriteDef == &spr_pneu)      tileEscolhido += 12;

    timerEstilhacos = 14;

    for (u8 i = 0; i < MAX_ESTILHACOS; i++) {
        estilhacos[i].x = centroX - 4;
        estilhacos[i].y = centroY - 4;
        estilhacos[i].vx = velX[i];
        estilhacos[i].vy = velY[i];

        SPR_setPalette(estilhacos[i].sprite, paleta);
        SPR_setVRAMTileIndex(estilhacos[i].sprite, tileEscolhido);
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
