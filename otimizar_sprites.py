import os
from PIL import Image
import numpy as np

def alinhar_megadrive(v):
    return int(round(v / 36.0) * 36)

def limpar_fundo_e_realcar(img, modo_pneu=False, modo_tiros=False, modo_mult=False, modo_toasty=False):
    if modo_toasty and img.size != (64, 64):
        # Mantém proporção original dentro de 64x64 sem borrar as bordas
        img = img.convert("RGBA")
        w, h = img.size
        escala = min(64.0 / w, 64.0 / h)
        nw, nh = int(round(w * escala)), int(round(h * escala))
        redim = img.resize((nw, nh), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
        canvas.paste(redim, ((64 - nw) // 2, 64 - nh))
        img = canvas

    rgba = np.array(img.convert("RGBA"), dtype=np.int32)
    r, g, b, a = rgba[:, :, 0], rgba[:, :, 1], rgba[:, :, 2], rgba[:, :, 3]

    fundo_alpha = a < 200
    fundo_verde = (g > 180) & (r < 90) & (b < 90)
    fundo_magenta = (r > 180) & (b > 180) & (g < 70)
    fundo = fundo_alpha | fundo_verde | fundo_magenta

    if modo_pneu:
        claro = (r > 130) & (g > 130) & (b > 130)
        for _ in range(3):
            vizinho_fundo = (
                np.roll(fundo, 1, axis=0) | np.roll(fundo, -1, axis=0) |
                np.roll(fundo, 1, axis=1) | np.roll(fundo, -1, axis=1)
            )
            fundo = fundo | (claro & vizinho_fundo)

    arr = rgba[:, :, :3].copy()
    arr[fundo] = [0, 255, 0]

    fg = ~fundo
    if np.any(fg):
        if modo_pneu:
            lum = 0.299 * arr[fg, 0] + 0.587 * arr[fg, 1] + 0.114 * arr[fg, 2]
            arr[fg, 0] = np.clip(lum * 0.25, 0, 72).astype(np.uint8)
            arr[fg, 1] = np.clip(lum * 0.25, 0, 72).astype(np.uint8)
            arr[fg, 2] = np.clip(lum * 0.25, 0, 72).astype(np.uint8)
        elif modo_tiros:
            h_img = arr.shape[0]
            y_coords, x_coords = np.where(fg)
            for y, x in zip(y_coords, x_coords):
                if y >= h_img // 3:
                    lum_px = 0.299 * arr[y, x, 0] + 0.587 * arr[y, x, 1] + 0.114 * arr[y, x, 2]
                    if lum_px < 125:
                        arr[y, x] = [216, 36, 0]
                    elif lum_px < 195:
                        arr[y, x] = [252, 144, 0]
                    else:
                        arr[y, x] = [252, 216, 36]
        elif modo_mult:
            # Preserva exatamente os pixels originais da arte, apenas garantindo preto puro no contorno
            sub = arr[fg]
            lum = 0.299 * sub[:, 0] + 0.587 * sub[:, 1] + 0.114 * sub[:, 2]
            sub[lum < 30] = [0, 0, 0]
            arr[fg] = sub
        elif modo_toasty:
            # Limpa leves tons amarelados/rosados na camiseta branca e realça o roxo da borda
            rgb = arr[fg].astype(np.float32)
            branco_sujo = (rgb[:, 0] > 210) & (rgb[:, 1] > 210) & (rgb[:, 2] > 205)
            rgb[branco_sujo] = [252, 252, 252]
            roxo_borda = (rgb[:, 2] > rgb[:, 1] + 45) & (rgb[:, 0] > 70)
            rgb[roxo_borda] = [144, 36, 216]
            arr[fg] = rgb.astype(np.uint8)
        else:
            rgb = arr[fg].astype(np.float32)
            rgb = np.clip((rgb - 128.0) * 1.12 + 128.0, 0, 255)
            lum = 0.299 * rgb[:, 0] + 0.587 * rgb[:, 1] + 0.114 * rgb[:, 2]
            rgb[lum < 50] = np.clip(rgb[lum < 50] * 0.70, 0, 255)
            arr[fg] = rgb.astype(np.uint8)

    if not modo_tiros and not modo_toasty and not modo_mult:
        vizinho_fundo = (
            np.roll(fundo, 1, axis=0) | np.roll(fundo, -1, axis=0) |
            np.roll(fundo, 1, axis=1) | np.roll(fundo, -1, axis=1)
        )
        pontinho_claro_borda = fg & vizinho_fundo & (arr[:, :, 0] > 180) & (arr[:, :, 1] > 180) & (arr[:, :, 2] > 180)
        arr[pontinho_claro_borda] = [36, 36, 36]

    return arr

def gerar_paleta_16(lista_arrays, cores_extras=None):
    fgs = []
    for arr in lista_arrays:
        fg = arr[(arr[:, :, 0] != 0) | (arr[:, :, 1] != 255) | (arr[:, :, 2] != 0)]
        if len(fg) > 0:
            fgs.append(fg)
    todos_fg = np.vstack(fgs)
    tira = Image.fromarray(todos_fg.reshape(1, -1, 3).astype(np.uint8), "RGB")

    fixas = list(cores_extras) if cores_extras else []
    n_cores = 13 - len(fixas)

    quant = tira.quantize(colors=n_cores, method=Image.Quantize.MEDIANCUT)
    pal_bruta = quant.getpalette() or []
    num_cores = min(n_cores, len(pal_bruta) // 3)

    paleta_16 = [(0, 255, 0)] + fixas
    for i in range(num_cores):
        r = alinhar_megadrive(pal_bruta[i * 3])
        g = alinhar_megadrive(pal_bruta[i * 3 + 1])
        b = alinhar_megadrive(pal_bruta[i * 3 + 2])
        if (r, g, b) == (0, 252, 0):
            g = 216
        if (r, g, b) == (252, 252, 252):
            r, g, b = 216, 216, 216
        paleta_16.append((r, g, b))

    while len(paleta_16) < 14:
        paleta_16.append((36, 36, 36))

    paleta_16.append((252, 252, 252))
    paleta_16.append((255, 255, 255))
    return paleta_16

def salvar_indexado(arr, paleta_16, caminho_saida):
    pal_arr = np.array(paleta_16[1:15], dtype=np.int32)
    h, w, _ = arr.shape
    idx = np.zeros((h, w), dtype=np.uint8)
    fundo = (arr[:, :, 0] == 0) & (arr[:, :, 1] == 255) & (arr[:, :, 2] == 0)

    coords = np.where(~fundo)
    if len(coords[0]) > 0:
        pixels = arr[coords].astype(np.int32)
        dists = np.sum((pixels[:, None, :] - pal_arr[None, :, :]) ** 2, axis=2)
        idx[coords] = np.argmin(dists, axis=1) + 1

    out = Image.fromarray(idx, mode="P")
    flat = []
    for c in paleta_16:
        flat.extend(c)
    flat.extend([0] * (768 - len(flat)))
    out.putpalette(flat)
    out.save(caminho_saida, optimize=True)

def otimizar_grupo(arquivos, amostra_extra=None, salvar_apenas=None, cores_extras=None):
    existentes = [f for f in arquivos if os.path.exists(f)]
    if not existentes:
        return
    arrays = [
        limpar_fundo_e_realcar(
            Image.open(f),
            modo_pneu=("Pneu" in f),
            modo_tiros=("tiros.png" in f),
            modo_mult=("multiplicadores.png" in f),
            modo_toasty=("toasty.png" in f)
        )
        for f in existentes
    ]
    amostra = list(arrays)
    if amostra_extra:
        for f in amostra_extra:
            if os.path.exists(f):
                amostra.append(limpar_fundo_e_realcar(
                    Image.open(f),
                    modo_tiros=("tiros.png" in f),
                    modo_mult=("multiplicadores.png" in f),
                    modo_toasty=("toasty.png" in f)
                ))
    pal = gerar_paleta_16(amostra, cores_extras=cores_extras)
    for f, arr in zip(existentes, arrays):
        if salvar_apenas is None or f in salvar_apenas:
            salvar_indexado(arr, pal, f)
            print(f"Sprite otimizado: {f}")

if __name__ == "__main__":
    # PAL1: Player, tiros e pneu
    otimizar_grupo(
        ["res/idle.png", "res/run.png", "res/tiros.png", "res/Pneu_32x24.png"],
        amostra_extra=["res/tiros.png", "res/tiros.png"],
        cores_extras=[(216, 36, 0), (252, 144, 0), (252, 216, 36)]
    )
    # PAL2: Aranha + Multiplicadores originais (preservando todas as 7 cores + contorno + sombra)
    otimizar_grupo(
        ["res/Aranha_32x32.png", "res/multiplicadores.png"],
        amostra_extra=["res/multiplicadores.png"],
        cores_extras=[
            (0, 0, 0),         # Contorno preto
            (36, 36, 72),      # Sombra azul-escura
            (252, 252, 36),    # 2X Amarelo
            (252, 108, 0),     # 3X Laranja
            (72, 108, 252),    # 4X Azul
            (72, 216, 252),    # 5X Ciano
            (108, 180, 36),    # 6X Verde
            (36, 216, 144),    # 7X Verde-água
            (144, 252, 0)      # 8X Verde-limão
        ]
    )
    # PAL3: N64, Disjuntor e Toasty
    otimizar_grupo(
        ["res/N64_24x24.png", "res/Disjuntor_48x32.png", "res/toasty.png"],
        amostra_extra=["res/Disjuntor_48x32.png", "res/toasty.png"],
        cores_extras=[(0, 72, 36), (108, 216, 144), (180, 0, 36), (252, 180, 0), (144, 36, 216)]
    )
