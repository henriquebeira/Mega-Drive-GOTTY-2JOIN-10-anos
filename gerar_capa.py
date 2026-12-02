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

def desenhar_grade_tectoy(draw, W, H, passo=44):
    cor_linha = (52, 54, 60)
    for x in range(0, W, passo):
        draw.line([(x, 0), (x, H)], fill=cor_linha, width=2)
    for y in range(0, H, passo):
        draw.line([(0, y), (W, y)], fill=cor_linha, width=2)

def desenhar_logo_megadrive(draw, cx, cy, largura_mm, altura_mm):
    hw, hh, chanfro = mm(largura_mm / 2), mm(altura_mm / 2), mm(3.5)
    pts = [
        (cx - hw + chanfro, cy - hh), (cx + hw - chanfro, cy - hh),
        (cx + hw, cy), (cx + hw - chanfro, cy + hh),
        (cx - hw + chanfro, cy + hh), (cx - hw, cy),
    ]
    draw.polygon(pts, fill=(28, 30, 34), outline=(235, 235, 235))
    pts_in = [
        (cx - hw + chanfro + 4, cy - hh + 4), (cx + hw - chanfro - 4, cy - hh + 4),
        (cx + hw - 5, cy), (cx + hw - chanfro - 4, cy + hh - 4),
        (cx - hw + chanfro + 4, cy + hh - 4), (cx - hw + 5, cy),
    ]
    draw.polygon(pts_in, fill=(46, 48, 54), outline=(185, 175, 145))

    f_md = carregar_fonte(int(mm(altura_mm * 0.62)), negrito=True)
    txt = "MEGA DRIVE"
    bbox = draw.textbbox((0, 0), txt, font=f_md)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    draw.text((cx - tw // 2 + 2, cy - th // 2 - 2), txt, fill=(10, 10, 12), font=f_md)
    draw.text((cx - tw // 2, cy - th // 2 - 4), txt, fill=(228, 222, 198), font=f_md)

def colar_imagem_arredondada(canvas, img_rgb, x, y, w, h, raio=26):
    resized = img_rgb.resize((w, h), Image.Resampling.NEAREST)
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, w, h], radius=raio, fill=255)
    canvas.paste(resized, (x, y), mask)
    ImageDraw.Draw(canvas).rounded_rectangle([x, y, x + w, y + h], radius=raio, outline=(220, 220, 220), width=4)

def gerar_capa_tectoy():
    W, H = mm(274), mm(176)
    W_CONTRA, W_LOMBADA, W_FRENTE = mm(126), mm(22), mm(126)

    canvas = Image.new("RGB", (W, H), (14, 14, 16))
    draw = ImageDraw.Draw(canvas)
    desenhar_grade_tectoy(draw, W, H, passo=44)

    x_lomb, x_frente = W_CONTRA, W_CONTRA + W_LOMBADA
    draw.line([(x_lomb, 0), (x_lomb, H)], fill=(85, 88, 96), width=3)
    draw.line([(x_frente, 0), (x_frente, H)], fill=(85, 88, 96), width=3)

    # --- CAPA FRONTAL ---
    cx_frente = x_frente + W_FRENTE // 2
    art_x0, art_y0, art_w, art_h = x_frente + mm(5), mm(5), W_FRENTE - mm(10), mm(126)
    if os.path.exists("res/tela_final.png"):
        arte = Image.open("res/tela_final.png").convert("RGB")
        arte_crop = arte.crop((0, 0, arte.width, int(arte.height * 0.72)))
        draw.rectangle([art_x0, art_y0, art_x0 + art_w, art_y0 + art_h], fill=(36, 0, 72))
        nova_h = int(round(art_w * (arte_crop.height / arte_crop.width)))
        canvas.paste(arte_crop.resize((art_w, nova_h), Image.Resampling.NEAREST), (art_x0, art_y0 + mm(24)))

    desenhar_logo_megadrive(draw, cx_frente, mm(15), 96, 15)

    selo_x, selo_y, selo_r = x_frente + W_FRENTE - mm(18), mm(108), mm(12)
    draw.ellipse([selo_x - selo_r, selo_y - selo_r, selo_x + selo_r, selo_y + selo_r],
                 fill=(245, 208, 36), outline=(255, 255, 255), width=4)
    draw.text((selo_x - mm(8.5), selo_y - mm(5.5)), "16 MEGA", fill=(18, 18, 22), font=carregar_fonte(24, True))
    draw.text((selo_x - mm(9.0), selo_y + mm(0.5)), "100 Edicoes", fill=(18, 18, 22), font=carregar_fonte(18, True))

    draw.text((x_frente + mm(8), mm(132)), "GOTTY", fill=(255, 255, 255), font=carregar_fonte(58, True))
    draw.text((x_frente + mm(8), mm(147)), "2JOIN 10 ANOS", fill=(235, 235, 235), font=carregar_fonte(30, True))

    draw.rectangle([x_frente + mm(8), mm(157), x_frente + mm(32), mm(166)], fill=(18, 56, 148), outline=(255, 255, 255), width=3)
    draw.text((x_frente + mm(11.5), mm(159)), "2JOIN", fill=(255, 255, 255), font=carregar_fonte(26, True))

    draw.rectangle([x_frente + W_FRENTE - mm(34), mm(157), x_frente + W_FRENTE - mm(8), mm(166)], fill=(216, 32, 32), outline=(255, 220, 40), width=3)
    draw.text((x_frente + W_FRENTE - mm(31.5), mm(159)), "10 ANOS", fill=(255, 230, 50), font=carregar_fonte(23, True))
    draw.text((x_frente + mm(24), mm(168.5)), "PARA USO EXCLUSIVO NO MEGA DRIVE", fill=(235, 235, 235), font=carregar_fonte(19, True))

    # --- LOMBADA ---
    cx_lomb = x_lomb + W_LOMBADA // 2
    lomb_txt = Image.new("RGBA", (mm(95), W_LOMBADA), (0, 0, 0, 0))
    ImageDraw.Draw(lomb_txt).text((mm(4), mm(4)), "GOTTY  -  2JOIN 10 ANOS", fill=(245, 245, 245), font=carregar_fonte(34, True))
    canvas.paste(lomb_txt.rotate(-90, expand=True), (x_lomb, mm(8)), lomb_txt.rotate(-90, expand=True))

    circ_y, circ_r = mm(112), mm(4.2)
    draw.ellipse([cx_lomb - circ_r, circ_y - circ_r, cx_lomb + circ_r, circ_y + circ_r], outline=(230, 230, 230), width=3)
    draw.text((cx_lomb - mm(1.8), circ_y - mm(2.5)), "G", fill=(230, 230, 230), font=carregar_fonte(24, True))

    md_lomb = Image.new("RGBA", (mm(46), mm(14)), (0, 0, 0, 0))
    md_ldraw = ImageDraw.Draw(md_lomb)
    md_ldraw.rectangle([2, 2, mm(46) - 2, mm(14) - 2], fill=(32, 34, 40), outline=(225, 225, 225), width=3)
    md_ldraw.text((mm(4), mm(3.2)), "MEGA DRIVE", fill=(228, 222, 198), font=carregar_fonte(26, True))
    md_rot = md_lomb.rotate(-90, expand=True)
    canvas.paste(md_rot, (x_lomb + mm(4), mm(122)), md_rot)

    # --- CONTRACAPA ---
    desenhar_logo_megadrive(draw, W_CONTRA // 2, mm(13), 74, 11)
    bx0, by0, bx1, by1 = mm(10), mm(21), W_CONTRA - mm(10), H - mm(22)
    draw.rectangle([bx0, by0, bx1, by1], fill=(12, 12, 14), outline=(225, 225, 225), width=3)

    f_c_tit, f_c_body = carregar_fonte(34, True), carregar_fonte(21, False)
    draw.text((bx0 + mm(4), by0 + mm(3)), "GOTTY - 2JOIN", fill=(255, 255, 255), font=f_c_tit)
    draw.text((bx0 + mm(4), by0 + mm(10)), "10 ANOS", fill=(255, 255, 255), font=f_c_tit)
    draw.text((bx1 - mm(22), by0 + mm(4)), "PARA 1\nJOGADOR", fill=(235, 235, 235), font=carregar_fonte(21, True))

    ty = by0 + mm(19)
    for ln in [
        "A festa de 10 anos comecou! Controle o Narebinha no",
        "galpao do 2JOIN e sobreviva as 100 edicoes contra",
        "controles de N64 rebeldes, aranhas e disjuntores!"
    ]:
        draw.text((bx0 + mm(4), ty), ln, fill=(230, 230, 230), font=f_c_body)
        ty += mm(5.2)

    s1_w, s1_h, s1_y = mm(48), mm(35), ty + mm(2)
    if os.path.exists("res/bg_gameplay.png"):
        colar_imagem_arredondada(canvas, Image.open("res/bg_gameplay.png").convert("RGB"), bx0 + mm(4), s1_y, s1_w, s1_h)

    ly = s1_y + mm(1)
    for ln in [
        "Encare ondas cada vez", "mais rapidas ao som", "do cavaquinho em PCM!",
        "Use seu combo para", "multiplicar os pontos", "e liberar segredos!"
    ]:
        draw.text((bx0 + mm(55), ly), ln, fill=(230, 230, 230), font=f_c_body)
        ly += mm(5.3)

    s2_y, s2_w, s2_h = s1_y + s1_h + mm(4), mm(38), mm(28)
    if os.path.exists("res/bg_gameplay2.png"):
        colar_imagem_arredondada(canvas, Image.open("res/bg_gameplay2.png").convert("RGB"), bx0 + mm(4), s2_y, s2_w, s2_h, raio=22)

    iy = s2_y + mm(2)
    for ln in [
        "Desvie dos pneus desgovernados", "e descubra musicas secretas nos",
        "botoes X, Y e Z na tela inicial!", "Prog: Henrique Beira | Arte: Thiago G."
    ]:
        draw.text((bx0 + mm(45), iy), ln, fill=(230, 230, 230), font=f_c_body)
        iy += mm(5.4)

    draw.rectangle([bx0 + mm(45), by1 - mm(11), bx1 - mm(4), by1 - mm(3)], outline=(210, 210, 210), width=2)
    draw.text((bx0 + mm(47), by1 - mm(9.5)), "Edicao comemorativa 2JOIN 10 Anos.\nPlaytesters: Joci, Stakowian e Seba.", fill=(225, 225, 225), font=carregar_fonte(17, False))
    draw.text((mm(10), H - mm(17)), "GOTTY - GAME OF THE TEN YEARS  •  2JOIN 10 ANOS\nEdicao Especial Homebrew 16-Bit para Mega Drive", fill=(215, 215, 215), font=carregar_fonte(19, False))

    canvas.save("capa_caixa_megadrive_300dpi.png", dpi=(DPI, DPI))
    print("Gerado: capa_caixa_megadrive_300dpi.png")

if __name__ == "__main__":
    gerar_capa_tectoy()
