from PIL import Image
import numpy as np

def gerar_sprite_multiplicadores():
    # Cada frame tem 24x16 pixels (3x2 tiles no SGDK), 7 frames: 2X, 3X, 4X, 5X, 6X, 7X, 8X
    digitos = {
        "2": [
            "0111110",
            "1100011",
            "0000011",
            "0011110",
            "0110000",
            "1100000",
            "1111111",
            "1111111",
        ],
        "3": [
            "1111110",
            "0000011",
            "0000011",
            "0011110",
            "0000011",
            "0000011",
            "1111110",
            "0000000",
        ],
        "4": [
            "0001110",
            "0011110",
            "0110110",
            "1100110",
            "1111111",
            "0000110",
            "0000110",
            "0000000",
        ],
        "5": [
            "1111111",
            "1100000",
            "1111110",
            "0000011",
            "0000011",
            "1100011",
            "0111110",
            "0000000",
        ],
        "6": [
            "0111110",
            "1100000",
            "1111110",
            "1100011",
            "1100011",
            "1100011",
            "0111110",
            "0000000",
        ],
        "7": [
            "1111111",
            "0000011",
            "0000110",
            "0001100",
            "0011000",
            "0011000",
            "0011000",
            "0000000",
        ],
        "8": [
            "0111110",
            "1100011",
            "1100011",
            "0111110",
            "1100011",
            "1100011",
            "0111110",
            "0000000",
        ],
    }

    letra_x = [
        "0000000",
        "1100011",
        "0110110",
        "0011100",
        "0110110",
        "1100011",
        "0000000",
        "0000000",
    ]

    frames = []
    for num in ["2", "3", "4", "5", "6", "7", "8"]:
        canvas = np.zeros((16, 24), dtype=np.uint8)
        g_num = digitos[num]

        # Desenha o dígito (linhas 4..11, colunas 3..9)
        for r_idx, row in enumerate(g_num):
            for c_idx, ch in enumerate(row):
                if ch == "1":
                    canvas[4 + r_idx, 3 + c_idx] = 2

        # Desenha o 'X' (linhas 4..11, colunas 12..18)
        for r_idx, row in enumerate(letra_x):
            for c_idx, ch in enumerate(row):
                if ch == "1":
                    canvas[4 + r_idx, 12 + c_idx] = 2

        # Contorno preto (valor 1) ao redor de todos os pixels preenchidos (valor 2)
        for y in range(1, 15):
            for x in range(1, 23):
                if canvas[y, x] == 0:
                    if np.any(canvas[y - 1:y + 2, x - 1:x + 2] == 2):
                        canvas[y, x] = 1

        # Converte para RGB com fundo verde chroma-key (0, 255, 0)
        rgb = np.zeros((16, 24, 3), dtype=np.uint8)
        rgb[canvas == 0] = [0, 255, 0]
        rgb[canvas == 1] = [36, 36, 36]
        for y in range(16):
            for x in range(24):
                if canvas[y, x] == 2:
                    # Degradê vertical: amarelo claro no topo, dourado vivo na base
                    rgb[y, x] = [252, 252, 252] if y <= 6 else [252, 216, 36]

        frames.append(rgb)

    tira_final = np.vstack(frames)
    return Image.fromarray(tira_final, mode="RGB")

if __name__ == "__main__":
    img = gerar_sprite_multiplicadores()
    img.save("res/multiplicadores.png", optimize=True)
    print("Gerado: res/multiplicadores.png")
