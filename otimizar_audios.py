import os
import wave
import numpy as np
from scipy.signal import butter, sosfilt, iirpeak, lfilter, resample_poly

def aplicar_eq_presenca(data, fs, freq_hz, ganho_db, q=1.2):
    b, a = iirpeak(freq_hz, q, fs=fs)
    banda = lfilter(b, a, data)
    fator = (10.0 ** (ganho_db / 20.0)) - 1.0
    return data + banda * fator

def masterizar_wav_megadrive(caminho, eh_musica=True, aplicar_fade_out=False, nivel_saida=0.95):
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

    # 1. Filtro passa-alta: remove sub-grave que rouba headroom dos 8 bits
    corte_grave = 135.0 if eh_musica else 100.0
    sos_hp = butter(2, corte_grave, btype="highpass", fs=alvo_hz, output="sos")
    data = sosfilt(sos_hp, data)

    # 2. Equalização de clareza (cavaquinho e voz do Toasty saltam na mix de 14 kHz)
    if eh_musica:
        data = aplicar_eq_presenca(data, alvo_hz, freq_hz=3000.0, ganho_db=2.2, q=1.1)
    else:
        data = aplicar_eq_presenca(data, alvo_hz, freq_hz=2600.0, ganho_db=3.0, q=1.0)

    # 3. Filtro passa-baixa anti-aliasing: evita chiado metálico ao converter para 14 kHz
    corte_agudo = 6100.0 if eh_musica else 6500.0
    sos_lp = butter(4, corte_agudo, btype="lowpass", fs=alvo_hz, output="sos")
    data = sosfilt(sos_lp, data)

    # 4. Compressão suave + balanceamento de volume BGM vs SFX
    pico = np.max(np.abs(data))
    if pico > 1e-6:
        data = data / pico
        ganho = 1.35 if eh_musica else 1.55
        data = np.tanh(data * ganho) / np.tanh(ganho)
        data = data * nivel_saida

    # 5. Fade-in curtíssimo (10ms) anti-clique e fade-out final opcional (1.5s)
    fade_in_samples = int(alvo_hz * 0.010)
    if len(data) > fade_in_samples:
        data[:fade_in_samples] *= np.linspace(0.0, 1.0, fade_in_samples)

    if aplicar_fade_out:
        fade_out_samples = int(alvo_hz * 1.5)
        if len(data) > fade_out_samples:
            data[-fade_out_samples:] *= np.linspace(1.0, 0.0, fade_out_samples)

    out_int16 = np.clip(data * 32767.0, -32768, 32767).astype(np.int16)

    with wave.open(caminho, "wb") as wf_out:
        wf_out.setnchannels(1)
        wf_out.setsampwidth(2)
        wf_out.setframerate(alvo_hz)
        wf_out.writeframes(out_int16.tobytes())

    print(f"Áudio masterizado (Mega Drive 8-bit/14kHz ready): {caminho}")

if __name__ == "__main__":
    # BGM da tela inicial e tutorial (subiu de 0.72 para 0.84)
    for bgm_menu in ["res/bgm_menu.wav", "res/touhou_cavaco_menu.wav"]:
        masterizar_wav_megadrive(bgm_menu, eh_musica=True, aplicar_fade_out=False, nivel_saida=0.84)

    # BGM da gameplay (subiu de 0.64 para 0.78, com fade-out nos últimos 1.5s)
    for bgm_jogo in ["res/bgm_jogo.wav", "res/touhou_cavaco_jogo.wav"]:
        masterizar_wav_megadrive(bgm_jogo, eh_musica=True, aplicar_fade_out=True, nivel_saida=0.78)

    # Tiro e dano do Narebinha mais suaves na mix (0.68)
    for sfx_suave in ["res/laserShoot.wav", "res/hitHurt.wav"]:
        masterizar_wav_megadrive(sfx_suave, eh_musica=False, aplicar_fade_out=False, nivel_saida=0.68)

    # Toasty e explosão no topo da mix (0.96)
    for sfx_destaque in ["res/toastyV3.wav", "res/explosion.wav"]:
        masterizar_wav_megadrive(sfx_destaque, eh_musica=False, aplicar_fade_out=False, nivel_saida=0.96)
