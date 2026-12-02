import os
from PIL import Image
import numpy as np

def alinhar_megadrive(v):
    return int(round(v / 36.0) * 36)

def limpar_fundo_e_realcar(img, modo_pneu=False, marcar_borda_nareba=False, modo_tiros=False):
    rgba = np.array(img.convert("RGBA"), dtype=np.int32)
    r, g, b, a = rgba[:, :, 0], rgba[:, :, 1], rgba[:, :, 2], rgba[:, :, 3]

    fundo_alpha = a < 235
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
            # Converte TODOS os pixels das linhas 2 e 3 (tiro vertical N64 e bola da Aranha) para fogo puro
            h_img = arr.shape[0]
            y_coords, x_coords = np.where(fg)
            for y, x in zip(y_coords, x_coords):
                if y >= h_img // 3:
                    lum_px = 0.299 * arr[y, x, 0] + 0.587 * arr[y, x, 1] + 0.114 * arr[y, x, 2]
                    if lum_px < 125:
                        arr[y, x] = [216, 36, 0]    # Vermelho fogo externo
                    elif lum_px < 195:
                        arr[y, x] = [252, 144, 0]   # Laranja fogo médio
                    else:
                        arr[y, x] = [252, 216, 36]  # Amarelo fogo central
        else:
            rgb = arr[fg].astype(np.float32)
            rgb = np.clip((rgb - 128.0) * 1.12 + 128.0, 0, 255)
            lum = 0.299 * rgb[:, 0] + 0.587 * rgb[:, 1] + 0.114 * rgb[:, 2]
            rgb[lum < 50] = np.clip(rgb[lum < 50] * 0.70, 0, 255)
            arr[fg] = rgb.astype(np.uint8)

    vizinho_fundo = (
        np.roll(fundo, 1, axis=0) | np.roll(fundo, -1, axis=0) |
        np.roll(fundo, 1, axis=1) | np.roll(fundo, -1, axis=1)
    )
    if marcar_borda_nareba:
        arr[fg & vizinho_fundo] = [36, 0, 36]
    elif not modo_tiros:
        pontinho_claro_borda = fg & vizinho_fundo & (arr[:, :, 0] > 180) & (arr[:, :, 1] > 180) & (arr[:, :, 2] > 180)
        arr[pontinho_claro_borda] = [36, 36, 36]

    return arr

def gerar_paleta_16(lista_arrays, tem_borda_dinamica=False, incluir_fogo=False):
    fgs = []
    for arr in lista_arrays:
        fg = arr[
            ((arr[:, :, 0] != 0) | (arr[:, :, 1] != 255) | (arr[:, :, 2] != 0)) &
            ((arr[:, :, 0] != 36) | (arr[:, :, 1] != 0) | (arr[:, :, 2] != 36))
        ]
        if len(fg) > 0:
            fgs.append(fg)
    todos_fg = np.vstack(fgs)
    tira = Image.fromarray(todos_fg.reshape(1, -1, 3).astype(np.uint8), "RGB")

    cores_fixas_fogo = [(216, 36, 0), (252, 144, 0), (252, 216, 36)] if incluir_fogo else []
    n_cores = (12 if tem_borda_dinamica else 13) - len(cores_fixas_fogo)

    quant = tira.quantize(colors=n_cores, method=Image.Quantize.MEDIANCUT)
    pal_bruta = quant.getpalette() or []
    num_cores = min(n_cores, len(pal_bruta) // 3)

    paleta_16 = [(0, 255, 0)] + cores_fixas_fogo
    for i in range(num_cores):
        r = alinhar_megadrive(pal_bruta[i * 3])
        g = alinhar_megadrive(pal_bruta[i * 3 + 1])
        b = alinhar_megadrive(pal_bruta[i * 3 + 2])
        if (r, g, b) == (0, 252, 0):
            g = 216
        if (r, g, b) == (252, 252, 252):
            r, g, b = 216, 216, 216
        if (r, g, b) == (36, 0, 36):
            r, g, b = 36, 36, 36
        paleta_16.append((r, g, b))

    if tem_borda_dinamica:
        while len(paleta_16) < 13:
            paleta_16.append((0, 0, 0))
        paleta_16.append((36, 36, 36))
    else:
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
    borda_dinamica = (arr[:, :, 0] == 36) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 36)

    coords = np.where(~fundo & ~borda_dinamica)
    if len(coords[0]) > 0:
        pixels = arr[coords].astype(np.int32)
        dists = np.sum((pixels[:, None, :] - pal_arr[None, :, :]) ** 2, axis=2)
        idx[coords] = np.argmin(dists, axis=1) + 1

    idx[borda_dinamica] = 13

    out = Image.fromarray(idx, mode="P")
    flat = []
    for c in paleta_16:
        flat.extend(c)
    flat.extend([0] * (768 - len(flat)))
    out.putpalette(flat)
    out.save(caminho_saida, optimize=True)

def otimizar_grupo(arquivos, amostra_extra=None, salvar_apenas=None, incluir_fogo=False):
    existentes = [f for f in arquivos if os.path.exists(f)]
    if not existentes:
        return
    tem_nareba = any("idle.png" in f or "run.png" in f for f in existentes)
    arrays = [
        limpar_fundo_e_realcar(
            Image.open(f),
            modo_pneu=("Pneu" in f),
            marcar_borda_nareba=("idle.png" in f or "run.png" in f),
            modo_tiros=("tiros.png" in f)
        )
        for f in existentes
    ]
    amostra = list(arrays)
    if amostra_extra:
        for f in amostra_extra:
            if os.path.exists(f):
                amostra.append(limpar_fundo_e_realcar(Image.open(f), modo_tiros=("tiros.png" in f)))
    pal = gerar_paleta_16(amostra, tem_borda_dinamica=tem_nareba, incluir_fogo=incluir_fogo)
    for f, arr in zip(existentes, arrays):
        if salvar_apenas is None or f in salvar_apenas:
            salvar_indexado(arr, pal, f)
            print(f"Sprite otimizado: {f}")

if __name__ == "__main__":
    otimizar_grupo(
        ["res/idle.png", "res/run.png", "res/tiros.png", "res/Pneu_32x24.png"],
        amostra_extra=["res/tiros.png", "res/tiros.png"],
        incluir_fogo=True
    )
    otimizar_grupo(
        ["res/Aranha_32x32.png"],
        salvar_apenas=["res/Aranha_32x32.png"],
        incluir_fogo=True
    )
    otimizar_grupo(
        ["res/N64_24x24.png", "res/Disjuntor_48x32.png"],
        amostra_extra=["res/Disjuntor_48x32.png", "res/Disjuntor_48x32.png", "res/Disjuntor_48x32.png"],
        incluir_fogo=True
    )
    otimizar_grupo(["res/multiplicadores.png"])
    otimizar_grupo(["res/toasty.png"])
