#include "jogo.h"

static u16 tileHudBase = 0;

// Desenho dos números 0-9 usando 'F' (branco puro)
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

// Desenho das letras 'J', 'O', 'I', 'N' usando 'F' (branco puro)
static const u32 glyphsJOIN[4][8] = {
    { 0x000FFFF0, 0x0000FFF0, 0x0000FFF0, 0x0000FFF0, 0x0F00FFF0, 0xFFF0FFF0, 0x0FFFFF00, 0x00FFF000 },
    { 0x00FFFF00, 0x0FFFFFF0, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0xFFF00FFF, 0x0FFFFFF0, 0x00FFFF00 },
    { 0x0FFFFF00, 0x0FFFFF00, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x00FFF000, 0x0FFFFF00, 0x0FFFFF00 },
    { 0xFF000FF0, 0xFFF00FFF, 0xFFFF0FFF, 0xFFFFFFFF, 0xFFF0FFFF, 0xFFF00FFF, 0xFFF00FFF, 0xFF000FF0 }
};

// Adiciona contorno preto (índice D = cor 29 da PAL1) nos pixels transparentes vizinhos aos pixels brancos (F)
static void carregarGlyphComContorno(const u32* src, u16 tileDest) {
    u32 out[8];
    for (u8 y = 0; y < 8; y++) {
        u32 row = *(src + y);
        u32 newRow = row;
        for (u8 x = 0; x < 8; x++) {
            u8 shift = (7 - x) * 4;
            u8 px = (row >> shift) & 0xF;
            if (px == 0) {
                bool temBrancoVizinho = FALSE;
                if (x > 0 && (((row >> (shift + 4)) & 0xF) == 0xF)) temBrancoVizinho = TRUE;
                if (x < 7 && (((row >> (shift - 4)) & 0xF) == 0xF)) temBrancoVizinho = TRUE;
                if (y > 0 && (((*(src + y - 1) >> shift) & 0xF) == 0xF)) temBrancoVizinho = TRUE;
                if (y < 7 && (((*(src + y + 1) >> shift) & 0xF) == 0xF)) temBrancoVizinho = TRUE;

                if (temBrancoVizinho) {
                    newRow |= ((u32)0xD << shift);
                }
            }
        }
        *(out + y) = newRow;
    }
    VDP_loadTileData(out, tileDest, 1, CPU);
}

void inicializarFonteHUD(void) {
    tileHudBase = TILE_SYSTEM_INDEX - 16;

    for (u8 d = 0; d < 10; d++) {
        carregarGlyphComContorno(glyphsHUD[d], tileHudBase + d);
    }
    for (u8 c = 0; c < 4; c++) {
        carregarGlyphComContorno(glyphsJOIN[c], tileHudBase + 10 + c);
    }
}

void atualizarContadorEdicao(u16 edicao) {
    PAL_setColor(29, RGB24_TO_VDPCOLOR(0x000000));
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
    PAL_setColor(29, RGB24_TO_VDPCOLOR(0x000000));
    PAL_setColor(31, RGB24_TO_VDPCOLOR(0xFFFFFF));
    if (pontos > 9999) pontos = 9999;
    u32 temp = pontos;
    for (s8 i = 3; i >= 0; i--) {
        u8 digito = temp % 10;
        temp /= 10;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, TRUE, FALSE, TRUE, tileHudBase + digito), 34 + i, 1);
    }
}
