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

def desenhar_grade_tectoy(draw, W, H, passo=26):
    cor_linha = (52, 54, 60)
    for x in range(0, W, passo):
        draw.line([(x, 0), (x, H)], fill=cor_linha, width=2)
    for y in range(0, H, passo):
        draw.line([(0, y), (W, y)], fill=cor_linha, width=2)

def desenhar_logo_megadrive(draw, cx, cy, largura_mm, altura_mm):
    hw, hh, chanfro = mm(largura_mm / 2), mm(altura_mm / 2), mm(2.2)
    pts = [
        (cx - hw + chanfro, cy - hh), (cx + hw - chanfro, cy - hh),
        (cx + hw, cy), (cx + hw - chanfro, cy + hh),
        (cx - hw + chanfro, cy + hh), (cx - hw, cy),
    ]
    draw.polygon(pts, fill=(28, 30, 34), outline=(235, 235, 235))
    f_md = carregar_fonte(int(mm(altura_mm * 0.62)), negrito=True)
    txt = "MEGA DRIVE"
    bbox = draw.textbbox((0, 0), txt, font=f_md)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    draw.text((cx - tw // 2, cy - th // 2 - 2), txt, fill=(228, 222, 198), font=f_md)

def gerar_label_cartucho():
    W, H = mm(75), mm(44)
    label = Image.new("RGB", (W, H), (14, 14, 16))
    draw = ImageDraw.Draw(label)
    desenhar_grade_tectoy(draw, W, H, passo=26)

    x0, y0, x1, y1 = mm(3), mm(3), W - mm(3), H - mm(8)
    draw.rectangle([x0, y0, x1, y1], fill=(36, 0, 72))

    if os.path.exists("res/tela_final.png"):
        arte = Image.open("res/tela_final.png").convert("RGB")
        arte_crop = arte.crop((0, 0, arte.width, int(arte.height * 0.72)))
        arte_res = arte_crop.resize((x1 - x0, y1 - y0), Image.Resampling.NEAREST)
        label.paste(arte_res, (x0, y0))

    desenhar_logo_megadrive(draw, W // 2, mm(6.5), 44, 7.5)
    draw.text((mm(5), H - mm(6.2)), "GOTTY  •  2JOIN 10 ANOS", fill=(245, 245, 245), font=carregar_fonte(22, True))

    label.save("adesivo_cartucho_label_300dpi.png", dpi=(DPI, DPI))
    print("Gerado: adesivo_cartucho_label_300dpi.png")

if __name__ == "__main__":
    gerar_label_cartucho()
