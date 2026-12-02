import os
from PIL import Image
import numpy as np

def limpar_fundo_e_realcar(img):
    arr = np.array(img.convert("RGB"), dtype=np.int32)
    r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]
    # Detecta fundo verde (#00FF00) ou magenta (#FF00FF) sem apagar o rosto/roupa
    fundo_verde = (g > 170) & (r < 100) & (b < 100)
    fundo_magenta = (r > 170) & (b > 170) & (g < 80)
    fundo = fundo_verde | fundo_magenta
    arr[fundo] = [0, 255, 0]

    fg = ~fundo
    if np.any(fg):
        rgb = arr[fg].astype(np.float32)
        rgb = np.clip((rgb - 128.0) * 1.15 + 128.0, 0, 255)
        lum = 0.299 * rgb[:, 0] + 0.587 * rgb[:, 1] + 0.114 * rgb[:, 2]
        rgb[lum < 55] = np.clip(rgb[lum < 55] * 0.65, 0, 255)
        arr[fg] = rgb.astype(np.uint8)
    return arr

def alinhar_megadrive(v):
    return int(round(v / 36.0) * 36)

def gerar_paleta_16(lista_arrays):
    fgs = []
    for arr in lista_arrays:
        fg = arr[(arr[:, :, 0] != 0) | (arr[:, :, 1] != 255) | (arr[:, :, 2] != 0)]
        if len(fg) > 0:
            fgs.append(fg)
    todos_fg = np.vstack(fgs)
    tira = Image.fromarray(todos_fg.reshape(1, -1, 3).astype(np.uint8), "RGB")
    quant = tira.quantize(colors=14, method=Image.Quantize.MEDIANCUT)
    pal_bruta = quant.getpalette() or []
    num_cores = min(14, len(pal_bruta) // 3)

    paleta_16 = [(0, 255, 0)]
    for i in range(num_cores):
        r = alinhar_megadrive(pal_bruta[i * 3])
        g = alinhar_megadrive(pal_bruta[i * 3 + 1])
        b = alinhar_megadrive(pal_bruta[i * 3 + 2])
        if (r, g, b) == (0, 252, 0):
            g = 216
        if (r, g, b) == (252, 252, 252):
            r, g, b = 216, 216, 216
        paleta_16.append((r, g, b))

    while len(paleta_16) < 15:
        paleta_16.append((0, 0, 0))
    paleta_16.append((255, 255, 255))
    return paleta_16

def salvar_indexado(arr, paleta_16, caminho_saida):
    pal_arr = np.array(paleta_16[1:], dtype=np.int32)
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

def otimizar_grupo(arquivos):
    existentes = [f for f in arquivos if os.path.exists(f)]
    if not existentes:
        return
    arrays = [limpar_fundo_e_realcar(Image.open(f)) for f in existentes]
    pal = gerar_paleta_16(arrays)
    for f, arr in zip(existentes, arrays):
        salvar_indexado(arr, pal, f)
        print(f"Otimizado: {f}")

if __name__ == "__main__":
    # 1. Narebinha (paleta compartilhada entre idle e run)
    otimizar_grupo(["res/idle.png", "res/run.png"])

    # 2. Inimigos e tiros individuais
    for sprite in [
        "res/N64_24x24.png",
        "res/Aranha_32x32.png",
        "res/Disjuntor_48x32.png",
        "res/Pneu_32x24.png",
        "res/tiros.png"
    ]:
        otimizar_grupo([sprite])
