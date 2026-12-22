#!/usr/bin/env python3
"""Demodulates the generated composite like a VOR/LOC converter and compares it with the
KI 203 maintenance manual figures. Needs g++ and numpy:  python3 check_signal.py"""
import os, subprocess, tempfile
import numpy as np

here = os.path.dirname(os.path.abspath(__file__))
exe = os.path.join(tempfile.mkdtemp(), "render")
subprocess.run(["g++", "-O2", "-Wall", "-Wextra", "-Werror", "-o", exe, os.path.join(here, "render.cpp")], check=True)
FS, FSV = 48000, 2.97
fails = 0

def render(mode=0, radial=0, dots=0, a=1, b=1, level=1, cal=0):
    raw = subprocess.check_output([exe] + [str(x) for x in (mode, radial, dots, a, b, level, cal)])
    return np.frombuffer(raw, np.int16) / 32767 * FSV

def tone(x, f):  # complex amplitude at f over exactly 1 s, as a sine
    n = np.arange(FS)
    return 2 / FS * np.sum(x[:FS] * np.exp(-2j * np.pi * f * n / FS)) * 1j

def discriminate(x):  # instantaneous frequency of the 9960 Hz subcarrier
    X = np.fft.fft(x[:FS]); f = np.fft.fftfreq(FS, 1 / FS)
    X[(f < 8500) | (f > 11500)] = 0
    ph = np.unwrap(np.angle(np.fft.ifft(X)))
    d = np.diff(np.append(ph, ph[0] + 2 * np.pi * 9960)) * FS / (2 * np.pi)
    # value sits between samples n and n+1: move it back by half a sample
    t = tone(d, 30) * np.exp(-1j * 2 * np.pi * 30 * 0.5 / FS)
    return d.mean(), t

def check(name, got, want, tol):
    global fails
    ok = abs(got - want) <= tol; fails += not ok
    print(f"{'ok  ' if ok else 'FAIL'} {name:44s} {got:9.4f}  (want {want} +/- {tol})")

x = render()
rms = lambda s: np.sqrt(np.mean(s[:FS] ** 2))
check("VOR level, Vrms", rms(x), 0.500, 0.005)
check("VOR peak, V", np.abs(x).max(), 1.0, 0.01)
mean, ref = discriminate(x)
check("Subcarrier, Hz", mean, 9960, 0.5)
check("FM deviation, Hz", abs(ref), 480, 2)

worst = 0
for r in np.arange(0, 360, 7.3):
    x = render(radial=r); _, ref = discriminate(x)
    got = np.degrees(np.angle(ref) - np.angle(tone(x, 30)))
    worst = max(worst, abs((got - r + 180) % 360 - 180))
check("Worst radial error over 360 deg, deg", worst, 0, 0.05)

x = render(mode=1)
check("LOC level, Vrms", rms(x), 0.333, 0.003)
for dots, ddm in ((0, 0), (1.5, .046), (3, .091), (-1.5, -.046), (-3, -.091)):
    x = render(mode=1, dots=dots); a, b = abs(tone(x, 90)), abs(tone(x, 150))
    check(f"LOC {dots:+} dots, ddm (90 Hz positive)", 0.4 * (a - b) / (a + b), ddm, 0.001)
    if abs(dots) == 3: check("    tone ratio, dB", 20 * np.log10(a / b), np.sign(dots) * 4, 0.1)
check("Calibration tone, Vrms", rms(render(cal=1)), 0.250, 0.001)
check("Only 30 Hz: subcarrier left, V", abs(tone(render(b=0), 9960)), 0, 1e-3)
check("Only 9960 Hz: 30 Hz left, V", abs(tone(render(a=0), 30)), 0, 1e-3)
check("Level 0: residual, Vrms", rms(render(level=0)), 0, 1e-6)
print("ALL OK" if not fails else f"{fails} FAILED"); raise SystemExit(bool(fails))
