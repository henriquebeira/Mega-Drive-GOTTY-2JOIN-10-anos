import os
from PIL import Image
import numpy as np

def alinhar_megadrive(v):
    return int(round(v / 36.0) * 36)

def limpar_fundo_e_realcar(img, modo_pneu=False, borda_branca_nareba=False):
    rgba = np.array(img.convert("RGBA"), dtype=np.int32)
    r, g, b, a = rgba[:, :, 0], rgba[:, :, 1], rgba[:, :, 2], rgba[:, :, 3]

    fundo_alpha = a < 128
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
        else:
            rgb = arr[fg].astype(np.float32)
            rgb = np.clip((rgb - 128.0) * 1.12 + 128.0, 0, 255)
            lum = 0.299 * rgb[:, 0] + 0.587 * rgb[:, 1] + 0.114 * rgb[:, 2]
            rgb[lum < 50] = np.clip(rgb[lum < 50] * 0.70, 0, 255)
            arr[fg] = rgb.astype(np.uint8)

    if borda_branca_nareba:
        # Pinta de branco puro (252, 252, 252) toda a borda externa (1px) que encosta no fundo transparente
        vizinho_fundo = (
            np.roll(fundo, 1, axis=0) | np.roll(fundo, -1, axis=0) |
            np.roll(fundo, 1, axis=1) | np.roll(fundo, -1, axis=1)
        )
        contorno_externo = fg & vizinho_fundo
        arr[contorno_externo] = [252, 252, 252]

    return arr

def gerar_paleta_16(lista_arrays):
    fgs = []
    for arr in lista_arrays:
        fg = arr[(arr[:, :, 0] != 0) | (arr[:, :, 1] != 255) | (arr[:, :, 2] != 0)]
        if len(fg) > 0:
            fgs.append(fg)
    todos_fg = np.vstack(fgs)
    tira = Image.fromarray(todos_fg.reshape(1, -1, 3).astype(np.uint8), "RGB")
    quant = tira.quantize(colors=13, method=Image.Quantize.MEDIANCUT)
    pal_bruta = quant.getpalette() or []
    num_cores = min(13, len(pal_bruta) // 3)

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

    while len(paleta_16) < 14:
        paleta_16.append((0, 0, 0))
    paleta_16.append((252, 252, 252))  # Índice 14: branco fixo do sprite e da borda
    paleta_16.append((255, 255, 255))  # Índice 15: reservado para o texto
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

def otimizar_grupo(arquivos):
    existentes = [f for f in arquivos if os.path.exists(f)]
    if not existentes:
        return
    arrays = [
        limpar_fundo_e_realcar(
            Image.open(f),
            modo_pneu=("Pneu" in f),
            borda_branca_nareba=("idle.png" in f or "run.png" in f)
        )
        for f in existentes
    ]
    pal = gerar_paleta_16(arrays)
    for f, arr in zip(existentes, arrays):
        salvar_indexado(arr, pal, f)
        print(f"Sprite otimizado: {f}")

def otimizar_cenario(caminho):
    if not os.path.exists(caminho):
        return
    img = Image.open(caminho).convert("RGB")
    eh_arte_chapada = ("tela_final" in caminho) or ("titulo_01" in caminho)

    if "titulo_01" in caminho:
        paleta_16 = [
            (0, 0, 0),       # 0: preto
            (36, 0, 108),    # 1: roxo azulado vibrante
            (36, 0, 72),     # 2: roxo escuro sombra
            (0, 36, 108),    # 3: azul escuro 3D
            (0, 72, 180),    # 4: azul médio 3D
            (36, 108, 216),  # 5: azul claro brilho
            (180, 108, 0),   # 6: laranja sombra
            (252, 144, 0),   # 7: laranja principal
            (252, 180, 0),   # 8: amarelo ouro
            (252, 216, 36),  # 9: amarelo claro topo
            (0, 0, 36),      # 10: azul quase preto
            (0, 36, 72),     # 11: azul sombra profunda
            (144, 144, 180), # 12: cinza azulado
            (216, 216, 216), # 13: branco suave
            (252, 252, 216), # 14: brilho claro
            (255, 255, 255)  # 15: branco puro
        ]
        arr_orig = np.array(img, dtype=np.int32)
        pal_arr = np.array(paleta_16[1:15], dtype=np.int32)
        pixels = arr_orig.reshape(-1, 3)
        dists = np.sum((pixels[:, None, :] - pal_arr[None, :, :]) ** 2, axis=2)
        idx = (np.argmin(dists, axis=1) + 1).reshape(arr_orig.shape[:2]).astype(np.uint8)
    elif eh_arte_chapada:
        quant = img.quantize(colors=14, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
        pal_bruta = quant.getpalette() or []
        num_cores = min(14, len(pal_bruta) // 3)

        paleta_16 = [(0, 0, 0)]
        for i in range(num_cores):
            r = alinhar_megadrive(pal_bruta[i * 3])
            g = alinhar_megadrive(pal_bruta[i * 3 + 1])
            b = alinhar_megadrive(pal_bruta[i * 3 + 2])
            if b > r and r <= 72 and g <= 36:
                r, g, b = 36, 0, 108
            paleta_16.append((r, g, b))
        while len(paleta_16) < 15:
            paleta_16.append((0, 0, 0))
        paleta_16.append((255, 255, 255))

        arr_orig = np.array(img, dtype=np.int32)
        pal_arr = np.array(paleta_16[1:15], dtype=np.int32)
        pixels = arr_orig.reshape(-1, 3)
        dists = np.sum((pixels[:, None, :] - pal_arr[None, :, :]) ** 2, axis=2)
        idx = (np.argmin(dists, axis=1) + 1).reshape(arr_orig.shape[:2]).astype(np.uint8)
    else:
        arr = np.array(img, dtype=np.float32)
        arr = np.clip((arr - 128.0) * 1.06 + 128.0, 0, 255).astype(np.uint8)
        img_proc = Image.fromarray(arr, "RGB")
        quant = img_proc.quantize(colors=14, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)

        pal_bruta = quant.getpalette() or []
        num_cores = min(14, len(pal_bruta) // 3)
        paleta_16 = [(0, 0, 0)]
        for i in range(num_cores):
            r = alinhar_megadrive(pal_bruta[i * 3])
            g = alinhar_megadrive(pal_bruta[i * 3 + 1])
            b = alinhar_megadrive(pal_bruta[i * 3 + 2])
            paleta_16.append((r, g, b))
        while len(paleta_16) < 15:
            paleta_16.append((0, 0, 0))
        paleta_16.append((255, 255, 255))
        idx = np.array(quant, dtype=np.uint8) + 1

    out = Image.fromarray(idx, mode="P")
    flat = []
    for c in paleta_16:
        flat.extend(c)
    flat.extend([0] * (768 - len(flat)))
    out.putpalette(flat)
    out.save(caminho, optimize=True)
    print(f"Cenário otimizado: {caminho}")

if __name__ == "__main__":
    # 1. PAL1: Narebinha (com contorno externo 100% branco), tiros e Pneu
    otimizar_grupo(["res/idle.png", "res/run.png", "res/tiros.png", "res/Pneu_32x24.png"])

    # 2. PAL2: Aranha e tiros da Aranha
    otimizar_grupo(["res/Aranha_32x32.png", "res/tiros.png"])

    # 3. PAL3: N64, Disjuntor, Multiplicadores e Toasty
    otimizar_grupo(["res/N64_24x24.png", "res/Disjuntor_48x32.png"])
    otimizar_grupo(["res/multiplicadores.png"])
    otimizar_grupo(["res/toasty.png"])

    # 4. Cenários e telas estáticas (PAL0)
    for tela in [
        "res/titulo_01.png",
        "res/bg_gameplay.png",
        "res/bg_gameplay2.png",
        "res/tela_final.png"
    ]:
        otimizar_cenario(tela)
