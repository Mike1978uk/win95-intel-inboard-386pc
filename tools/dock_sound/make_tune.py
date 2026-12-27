"""Writes DOCKTUNE.WAV: 90 s of steady-level music, for judging a volume control by ear.
Windows 95's own sounds are too short. 16-bit mono, 22,050 Hz, 3.9 MB.  Needs numpy.
    python make_tune.py [output.wav]"""
import sys
import wave
import numpy as np

RATE, SECONDS, BEAT = 22050, 90, 0.5
CHORDS = [(57, [69, 72, 76, 81]), (53, [69, 72, 77, 81]), (48, [67, 72, 76, 79]), (55, [67, 71, 74, 79])]
out = np.zeros(RATE * (SECONDS + 2))


def add(at, midi, length, level, decay):
    f = 440 * 2 ** ((midi - 69) / 12)
    t = np.arange(int(RATE * length)) / RATE
    x = sum(np.sin(2 * np.pi * f * k * t) / k ** 1.7 for k in range(1, 6) if f * k < RATE / 2)
    x *= level * np.minimum(t / 0.008, 1) * np.exp(-t * decay) * np.minimum((length - t) / 0.02, 1)
    i = int(at * RATE)
    out[i:i + len(x)] += x[:len(out) - i]


bar = 0
while bar * 4 * BEAT < SECONDS - 2:
    bass, notes = CHORDS[bar % 4]
    start = bar * 4 * BEAT
    for k in range(4):
        add(start + k * BEAT, bass - 12 if k % 2 == 0 else bass, 0.48, 0.30, 4)
    for k in range(8):
        add(start + k * BEAT / 2, notes[[0, 1, 2, 3, 2, 1, 2, 3][k]], 0.45, 0.22, 5)
    bar += 1

pcm = out[:RATE * SECONDS]
pcm[-RATE:] *= np.linspace(1, 0, RATE)
pcm = (pcm / np.abs(pcm).max() * 0.7 * 32767).astype("<i2")
with wave.open(sys.argv[1] if len(sys.argv) > 1 else "DOCKTUNE.WAV", "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    w.writeframes(pcm.tobytes())
