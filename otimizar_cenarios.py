import os
from PIL import Image
import numpy as np

def alinhar_megadrive(v):
    return int(round(v / 36.0) * 36)

def ajustar_resolucao_320x224(img):
    alvo_w, alvo_h = 320, 224
    w, h = img.size
    if (w, h) == (alvo_w, alvo_h):
        return img

    escala = max(alvo_w / w, alvo_h / h)
    novo_w = int(round(w * escala))
    novo_h = int(round(h * escala))

    img_redim = img.resize((novo_w, novo_h), Image.Resampling.LANCZOS)
    esquerda = (novo_w - alvo_w) // 2
    topo = (novo_h - alvo_h) // 2
    return img_redim.crop((esquerda, topo, esquerda + alvo_w, topo + alvo_h))

def otimizar_cenario(caminho):
    if not os.path.exists(caminho):
        return
    img = Image.open(caminho).convert("RGB")
    img = ajustar_resolucao_320x224(img)
    eh_arte_chapada = ("tela_final" in caminho) or ("titulo_01" in caminho)

    if "titulo_01" in caminho:
        paleta_16 = [
            (0, 0, 0),
            (36, 0, 108),
            (36, 0, 72),
            (0, 36, 108),
            (0, 72, 180),
            (36, 108, 216),
            (180, 108, 0),
            (252, 144, 0),
            (252, 180, 0),
            (252, 216, 36),
            (0, 0, 36),
            (0, 36, 72),
            (144, 144, 180),
            (216, 216, 216),
            (252, 252, 216),
            (255, 255, 255)
        ]
        arr_orig = np.array(img, dtype=np.int32)

        # Uniformiza APENAS as letras azuis dentro da plaquinha dourada, ignorando o fundo roxo
        h, w, _ = arr_orig.shape
        y0, y1 = int(h * 0.68), int(h * 0.80)
        x0, x1 = int(w * 0.08), int(w * 0.92)
        faixa_sub = arr_orig[y0:y1, x0:x1, :]
        eh_fundo_roxo = (faixa_sub[:, :, 0] < 65) & (faixa_sub[:, :, 1] < 25) & (faixa_sub[:, :, 2] < 130)
        eh_azul_letra = (~eh_fundo_roxo) & (faixa_sub[:, :, 2] > faixa_sub[:, :, 0] + 15)
        faixa_sub[eh_azul_letra] = [0, 36, 108]
        arr_orig[y0:y1, x0:x1, :] = faixa_sub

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
    for tela in [
        "res/titulo_01.png",
        "res/bg_gameplay.png",
        "res/bg_gameplay2.png",
        "res/bg_gameplay_orig.png",
        "res/bg_gameplay2_orig.png",
        "res/tela_final.png"
    ]:
        otimizar_cenario(tela)
