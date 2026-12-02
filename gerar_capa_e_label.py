import os
from PIL import Image, ImageDraw, ImageFont

DPI = 300
MM_TO_PX = DPI / 25.4

def mm(val):
    return int(round(val * MM_TO_PX))

def carregar_fonte(tamanho, negrito=False):
    candidatos = [
        "arialbd.ttf" if negrito else "arial.ttf",
        "DejaVuSans-Bold.ttf" if negrito else "DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if negrito else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ]
    for c in candidatos:
        try:
            return ImageFont.truetype(c, tamanho)
        except Exception:
            pass
    return ImageFont.load_default()

def carregar_sprite_quadrado(caminho, escala=4):
    if not os.path.exists(caminho):
        return None
    img = Image.open(caminho).convert("RGBA")
    w, h = img.size
    # Recorta o primeiro quadro usando a altura como lado (ou largura se for mais estreito)
    lado = min(w, h)
    crop = img.crop((0, 0, lado, h))
    px = crop.load()
    for y in range(crop.height):
        for x in range(crop.width):
            r, g, b, a = px[x, y]
            if g > 200 and r < 80 and b < 80:
                px[x, y] = (0, 0, 0, 0)
    return crop.resize((crop.width * escala, crop.height * escala), Image.Resampling.NEAREST)

def desenhar_grade_megadrive(draw, x0, y0, x1, y1, passo=48):
    cor_linha = (42, 46, 56)
    for x in range(x0, x1, passo):
        draw.line([(x, y0), (x, y1)], fill=cor_linha, width=2)
    for y in range(y0, y1, passo):
        draw.line([(x0, y), (x1, y)], fill=cor_linha, width=2)

def gerar_capa_caixa():
    W, H = mm(274), mm(176)
    W_CONTRA, W_LOMBADA, W_FRENTE = mm(125), mm(24), mm(125)

    canvas = Image.new("RGB", (W, H), (14, 15, 20))
    draw = ImageDraw.Draw(canvas)

    desenhar_grade_megadrive(draw, 0, 0, W_CONTRA, H, passo=48)
    desenhar_grade_megadrive(draw, W_CONTRA + W_LOMBADA, 0, W, H, passo=48)

    # Lombada preta sólida
    x_lomb = W_CONTRA
    draw.rectangle([x_lomb, 0, x_lomb + W_LOMBADA, H], fill=(10, 10, 14))
    draw.line([(x_lomb, 0), (x_lomb, H)], fill=(55, 60, 72), width=3)
    draw.line([(x_lomb + W_LOMBADA, 0), (x_lomb + W_LOMBADA, H)], fill=(55, 60, 72), width=3)

    # Faixa superior vermelha oficial estilo Mega Drive
    h_faixa = mm(20)
    draw.rectangle([0, 0, W, h_faixa], fill=(204, 16, 36))
    draw.rectangle([0, h_faixa, W, h_faixa + mm(1.5)], fill=(255, 255, 255))

    f_header = carregar_fonte(46, negrito=True)
    f_sub = carregar_fonte(28, negrito=True)
    f_texto = carregar_fonte(26, negrito=False)
    f_pequena = carregar_fonte(22, negrito=True)

    draw.text((mm(10), mm(6)), "MEGA DRIVE  •  16-BIT CARTRIDGE", fill=(255, 255, 255), font=f_header)
    draw.text((x_lomb + W_LOMBADA + mm(10), mm(6)), "MEGA DRIVE  •  EDIÇÃO ESPECIAL", fill=(255, 255, 255), font=f_header)

    # --- CAPA FRONTAL (Direita) ---
    xf = x_lomb + W_LOMBADA
    margem_f = mm(10)
    box_x0, box_y0 = xf + margem_f, h_faixa + mm(8)
    box_x1, box_y1 = W - margem_f, H - mm(28)
    box_w = box_x1 - box_x0
    box_h = box_y1 - box_y0

    # Preenche toda a moldura com o roxo profundo oficial (36, 0, 72) sem esticar a arte!
    draw.rectangle([box_x0 - 6, box_y0 - 6, box_x1 + 6, box_y1 + 6], fill=(36, 0, 72), outline=(255, 204, 0), width=6)

    if os.path.exists("res/tela_final.png"):
        arte = Image.open("res/tela_final.png").convert("RGB")
        arte_crop = arte.crop((0, 0, arte.width, int(arte.height * 0.72)))
        # Mantém a proporção original (aspect ratio) ajustando à largura da moldura
        nova_h = int(round(box_w * (arte_crop.height / arte_crop.width)))
        arte_resized = arte_crop.resize((box_w, nova_h), Image.Resampling.NEAREST)
        pos_y = box_y0 + mm(6)
        canvas.paste(arte_resized, (box_x0, pos_y))

    # Elenco completo centralizado na base da arte (1 quadro limpo de cada personagem)
    elenco = [
        ("res/idle.png", 4),
        ("res/Aranha_32x32.png", 4),
        ("res/N64_24x24.png", 5),
        ("res/Disjuntor_48x32.png", 4),
        ("res/Pneu_32x24.png", 4),
    ]
    sprites_prontos = []
    for caminho, esc in elenco:
        sp = carregar_sprite_quadrado(caminho, esc)
        if sp:
            sprites_prontos.append(sp)

    if sprites_prontos:
        espaco = mm(5)
        largura_total = sum(s.width for s in sprites_prontos) + espaco * (len(sprites_prontos) - 1)
        sx = box_x0 + (box_w - largura_total) // 2
        for sp in sprites_prontos:
            canvas.paste(sp, (sx, box_y1 - sp.height - mm(4)), sp)
            sx += sp.width + espaco

    # Rodapé da capa frontal
    draw.text((xf + margem_f, H - mm(22)), "2JOIN 10 ANOS  —  EDICAO DE COLECIONADOR", fill=(255, 204, 0), font=f_sub)
    draw.text((xf + margem_f, H - mm(13)), "PROG: HENRIQUE BEIRA   |   ARTE: THIAGO GUALTIERI", fill=(210, 215, 225), font=f_pequena)

    # --- LOMBADA (Centro) ---
    lomb_img = Image.new("RGBA", (H - h_faixa, W_LOMBADA), (0, 0, 0, 0))
    ldraw = ImageDraw.Draw(lomb_img)
    ldraw.text((mm(12), mm(6)), "GOTTY  •  2JOIN 10 ANOS  •  MEGA DRIVE", fill=(255, 204, 0), font=f_header)
    lomb_rot = lomb_img.rotate(90, expand=True)
    canvas.paste(lomb_rot, (x_lomb, h_faixa), lomb_rot)

    # --- CONTRACAPA (Esquerda) ---
    xc = mm(10)
    draw.text((xc, h_faixa + mm(8)), "A FESTA DE 10 ANOS VIROU UM ARCADE!", fill=(255, 204, 0), font=f_sub)
    sinopse = [
        "Controle o Narebinha no galpao do 2JOIN e sobreviva",
        "as 100 edicoes enfrentando controles de N64 rebeldes,",
        "aranhas, pneus desgovernados e disjuntores em curto!"
    ]
    yy = h_faixa + mm(18)
    for linha in sinopse:
        draw.text((xc, yy), linha, fill=(235, 238, 245), font=f_texto)
        yy += mm(7.5)

    sw, sh = mm(50), mm(36)
    sy = yy + mm(4)
    for i, bg_path in enumerate(["res/bg_gameplay.png", "res/bg_gameplay2.png"]):
        bx = xc + i * (sw + mm(5))
        draw.rectangle([bx - 4, sy - 4, bx + sw + 4, sy + sh + 4], outline=(255, 204, 0), width=4)
        if os.path.exists(bg_path):
            bg = Image.open(bg_path).convert("RGB").resize((sw, sh), Image.Resampling.NEAREST)
            canvas.paste(bg, (bx, sy))

    dy = sy + sh + mm(8)
    destaques = [
        "• Trilha sonora exclusiva com cavaquinho em PCM!",
        "• Segredos nos botoes X, Y e Z na tela inicial!",
        "• Playtesters: Joci, Stakowian e Seba."
    ]
    for item in destaques:
        draw.text((xc, dy), item, fill=(130, 235, 175), font=f_texto)
        dy += mm(7.5)

    draw.rectangle([xc, H - mm(16), W_CONTRA - mm(10), H - mm(5)], fill=(26, 28, 36), outline=(100, 105, 120), width=2)
    draw.text((xc + mm(4), H - mm(13)), "1 JOGADOR   |   CARTUCHO 16-BIT   |   NTSC / PAL", fill=(255, 255, 255), font=f_pequena)

    canvas.save("capa_caixa_megadrive_300dpi.png", dpi=(DPI, DPI))
    print("Gerado: capa_caixa_megadrive_300dpi.png (274mm x 176mm @ 300 DPI)")

def gerar_label_cartucho():
    W, H = mm(75), mm(44)
    label = Image.new("RGB", (W, H), (14, 15, 20))
    draw = ImageDraw.Draw(label)
    desenhar_grade_megadrive(draw, 0, 0, W, H, passo=28)

    h_top = mm(7)
    draw.rectangle([0, 0, W, h_top], fill=(204, 16, 36))
    draw.rectangle([0, h_top, W, h_top + mm(0.8)], fill=(255, 255, 255))

    f_top = carregar_fonte(24, negrito=True)
    f_bot = carregar_fonte(20, negrito=True)
    draw.text((mm(3), mm(1.8)), "MEGA DRIVE  •  16-BIT", fill=(255, 255, 255), font=f_top)

    x0, y0 = mm(3), h_top + mm(2.5)
    x1, y1 = W - mm(3), H - mm(7)
    draw.rectangle([x0 - 3, y0 - 3, x1 + 3, y1 + 3], fill=(36, 0, 72), outline=(255, 204, 0), width=3)

    if os.path.exists("res/tela_final.png"):
        arte = Image.open("res/tela_final.png").convert("RGB")
        arte_crop = arte.crop((0, 0, arte.width, int(arte.height * 0.72)))
        arte_resized = arte_crop.resize((x1 - x0, y1 - y0), Image.Resampling.NEAREST)
        label.paste(arte_resized, (x0, y0))

    draw.text((mm(3), H - mm(5.5)), "GOTTY - 2JOIN 10 ANOS  |  EDICAO ESPECIAL", fill=(255, 204, 0), font=f_bot)

    label.save("adesivo_cartucho_label_300dpi.png", dpi=(DPI, DPI))
    print("Gerado: adesivo_cartucho_label_300dpi.png (75mm x 44mm @ 300 DPI)")

if __name__ == "__main__":
    gerar_capa_caixa()
    gerar_label_cartucho()
