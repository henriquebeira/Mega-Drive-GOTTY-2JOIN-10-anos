import os
import wave
import numpy as np
from scipy.signal import butter, sosfilt, resample_poly

def masterizar_wav_megadrive(caminho, eh_musica=True):
    if not os.path.exists(caminho):
        return

    with wave.open(caminho, "rb") as wf:
        n_channels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        framerate = wf.getframerate()
        n_frames = wf.getnframes()
        raw = wf.readframes(n_frames)

    if sampwidth == 2:
        data = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
    elif sampwidth == 1:
        data = (np.frombuffer(raw, dtype=np.uint8).astype(np.float32) - 128.0) / 128.0
    else:
        return

    # Converte para Mono
    if n_channels > 1:
        data = data.reshape(-1, n_channels).mean(axis=1)

    # Reamostra com filtro anti-aliasing de alta precisão para 28.000 Hz (múltiplo exato de 14 kHz)
    alvo_hz = 28000
    if framerate != alvo_hz:
        gcd = np.gcd(framerate, alvo_hz)
        data = resample_poly(data, alvo_hz // gcd, framerate // gcd)

    # 1. Filtro passa-alta (90 Hz): remove sub-grave que rouba headroom dos 8 bits
    sos_hp = butter(2, 90.0, btype="highpass", fs=alvo_hz, output="sos")
    data = sosfilt(sos_hp, data)

    # 2. Filtro passa-baixa anti-aliasing (6.300 Hz): evita chiado ao converter para 14 kHz
    corte_agudo = 6200.0 if eh_musica else 6500.0
    sos_lp = butter(4, corte_agudo, btype="lowpass", fs=alvo_hz, output="sos")
    data = sosfilt(sos_lp, data)

    # 3. Compressão suave + realce de médios para o cavaquinho e efeitos saltarem no mix
    pico = np.max(np.abs(data))
    if pico > 1e-6:
        data = data / pico
        # Curva suave (soft-knee) que eleva detalhes baixos sem estourar os picos
        ganho = 1.45 if eh_musica else 1.25
        data = np.tanh(data * ganho) / np.tanh(ganho)
        # Normaliza para 95% do volume máximo (evita clipping no rescomp)
        data = data * 0.95

    out_int16 = np.clip(data * 32767.0, -32768, 32767).astype(np.int16)

    with wave.open(caminho, "wb") as wf_out:
        wf_out.setnchannels(1)
        wf_out.setsampwidth(2)
        wf_out.setframerate(alvo_hz)
        wf_out.writeframes(out_int16.tobytes())

    print(f"Áudio masterizado (Mega Drive 8-bit/14kHz ready): {caminho}")

if __name__ == "__main__":
    for bgm in ["res/bgm_menu.wav", "res/touhou_cavaco_menu.wav", "res/bgm_jogo.wav", "res/touhou_cavaco_jogo.wav"]:
        masterizar_wav_megadrive(bgm, eh_musica=True)

    for sfx in ["res/laserShoot.wav", "res/toastyV3.wav", "res/hitHurt.wav", "res/explosion.wav"]:
        masterizar_wav_megadrive(sfx, eh_musica=False)
