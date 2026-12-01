#!/usr/bin/env python3
"""Synthesize the Classic Game's replacement sounds: zinc/sounds/*.wav.

The original game's samples are not covered by its licence (see NOTICE.md), so
the port ships these instead. They are made here from nothing but arithmetic and
seeded noise: no recording is read or reused. File names, lengths and loudness
are chosen to sit where the originals did, so a player may swap the originals in.

Running this again writes byte-identical files. Format: 11025 Hz, 8-bit,
unsigned, mono, which is what the game's mixer loads.
"""

import math
import random
import wave
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "sounds"
RATE = 11025


def samples(seconds):
    return int(round(seconds * RATE))


def silence(seconds):
    return [0.0] * samples(seconds)


def noise(rng, count):
    return [rng.uniform(-1.0, 1.0) for _ in range(count)]


def lowpass(signal, hertz):
    k = 1.0 - math.exp(-2.0 * math.pi * hertz / RATE)
    state, out = 0.0, []
    for value in signal:
        state += k * (value - state)
        out.append(state)
    return out


def highpass(signal, hertz):
    return [value - low for value, low in zip(signal, lowpass(signal, hertz))]


def resonate(signal, centre, width):
    """A two-pole band-pass. "centre" is a number or a function of seconds."""
    y1 = y2 = 0.0
    radius = math.exp(-math.pi * width / RATE)
    out = []
    for n, value in enumerate(signal):
        hertz = centre(n / RATE) if callable(centre) else centre
        a1 = 2.0 * radius * math.cos(2.0 * math.pi * hertz / RATE)
        y = (1.0 - radius) * value + a1 * y1 - radius * radius * y2
        y2, y1 = y1, y
        out.append(y)
    return out


def curve(points):
    """A function of seconds, linear between (seconds, value) points."""
    def at(t):
        if t <= points[0][0]:
            return points[0][1]
        for (t0, v0), (t1, v1) in zip(points, points[1:]):
            if t <= t1:
                return v0 + (v1 - v0) * (t - t0) / (t1 - t0)
        return points[-1][1]
    return at


def shaped(signal, envelope):
    return [value * envelope(n / RATE) for n, value in enumerate(signal)]


def mix(into, part, at=0.0, gain=1.0):
    start = samples(at)
    for n, value in enumerate(part):
        if 0 <= start + n < len(into):
            into[start + n] += value * gain
    return into


def unit(signal):
    top = max(abs(v) for v in signal) or 1.0
    return [v / top for v in signal]


# -- the gun -----------------------------------------------------------------

def gun():
    """Eight shots 95 ms apart: the clip repeats while the trigger is held."""
    rng = random.Random(101)
    out = silence(0.775)
    for shot in range(8):
        length = samples(0.07)
        crack = highpass(lowpass(noise(rng, length), 3200), 350)
        crack = shaped(unit(crack), lambda t: math.exp(-t / 0.006))
        phase, thump = 0.0, []
        for n in range(length):
            t = n / RATE
            phase += 2.0 * math.pi * (150.0 - 1100.0 * min(t, 0.08)) / RATE
            thump.append(math.sin(phase) * math.exp(-t / 0.011))
        level = rng.uniform(0.85, 1.0)
        mix(out, crack, 0.022 + shot * 0.095, level)
        mix(out, thump, 0.022 + shot * 0.095, 0.6 * level)
    return out


# -- a zombie going down -------------------------------------------------------

def zombie_hit():
    rng = random.Random(202)
    out = silence(1.07)
    thud = unit(lowpass(lowpass(noise(rng, samples(0.25)), 420), 420))
    mix(out, shaped(thud, lambda t: math.exp(-t / 0.055)), 0.0, 1.0)
    squelch = resonate(noise(rng, samples(0.4)),
                       curve([(0, 1500), (0.12, 600), (0.4, 260)]), 160)
    mix(out, shaped(unit(squelch), curve([(0, 0), (0.02, 1), (0.4, 0)])), 0.03, 0.7)
    death = voice(rng, 0.8, curve([(0, 130), (0.25, 96), (0.8, 52)]),
                  [(0, "a"), (0.35, "o"), (0.8, "u")], gargle=31, breath=0.25,
                  envelope=curve([(0, 0), (0.05, 1), (0.35, 0.55), (0.8, 0)]))
    mix(out, death, 0.2, 0.55)
    return out


# -- groans ----------------------------------------------------------------------

VOWELS = {  # three formants, in hertz
    "a": (700, 1150, 2500),
    "o": (480, 850, 2400),
    "u": (340, 750, 2300),
    "e": (520, 1600, 2450),
    "r": (460, 1250, 1750),
}


def voice(rng, seconds, pitch, vowels, gargle=0, breath=0.15, envelope=None):
    """A rough throat: a jittering buzz and breath through moving formants."""
    count = samples(seconds)
    phase, source, wander = 0.0, [], 0.0
    for n in range(count):
        t = n / RATE
        wander = wander * 0.996 + rng.uniform(-1.0, 1.0) * 0.009
        hertz = pitch(t) * (1.0 + 0.9 * wander * 0.12
                            + 0.018 * math.sin(2.0 * math.pi * 5.3 * t))
        phase = (phase + hertz / RATE) % 1.0
        pulse = (1.0 - 2.0 * phase) if phase < 0.62 else -0.24
        source.append(pulse + breath * rng.uniform(-1.0, 1.0))
    total = [0.0] * count
    for formant, (width, gain) in enumerate(((90, 1.0), (130, 0.6), (220, 0.25))):
        track = curve([(t, VOWELS[v][formant]) for t, v in vowels])
        mix(total, resonate(source, track, width), 0.0, gain)
    total = unit(total)
    if gargle:
        total = [v * (0.62 + 0.38 * math.sin(2.0 * math.pi * gargle * n / RATE
                                             + 2.2 * math.sin(n / 411.0)))
                 for n, v in enumerate(total)]
    if envelope is None:
        envelope = curve([(0, 0), (0.18, 1), (seconds * 0.7, 0.8), (seconds, 0)])
    return shaped(total, envelope)


def groan(index):
    """Eight different complaints, numbered like the originals."""
    rng = random.Random(300 + index)
    # seconds, [(start, length, pitch from, pitch to, vowels, gargle, breath)]
    plans = [
        (4.09, [(0.05, 1.5, 96, 78, "oa", 0, 0.12),
                (1.85, 2.15, 108, 62, "aou", 27, 0.2)]),
        (3.56, [(0.05, 3.4, 118, 84, "uaao", 0, 0.18)]),
        (6.34, [(2.7, 3.55, 72, 58, "uou", 0, 0.5)]),
        (3.12, [(0.02, 1.3, 140, 104, "ea", 34, 0.35),
                (1.4, 1.6, 126, 80, "ar", 23, 0.3)]),
        (3.27, [(0.1, 3.05, 82, 112, "ooar", 0, 0.28)]),
        (1.83, [(0.12, 1.6, 100, 70, "rau", 19, 0.22)]),
        (4.00, [(0.5, 2.6, 62, 49, "uuo", 14, 0.2)]),
        (3.80, [(0.02, 1.1, 90, 124, "oa", 30, 0.3),
                (1.2, 1.0, 112, 96, "ee", 0, 0.45),
                (2.25, 1.5, 104, 60, "aou", 25, 0.3)]),
    ]
    seconds, calls = plans[index - 1]
    out = silence(seconds)
    for start, length, high, low, shapes, gargle, breath in calls:
        times = [length * i / (len(shapes) - 1) for i in range(len(shapes))]
        pitch = curve([(0, high * 0.9), (length * 0.2, high),
                       (length * 0.65, (high + low) / 2), (length, low)])
        mix(out, voice(rng, length, pitch, list(zip(times, shapes)), gargle,
                       breath), start)
    return out


# -- the farm around him -----------------------------------------------------

def wind(rng, seconds, swells, hertz=260):
    body = lowpass(lowpass(noise(rng, samples(seconds)), hertz), hertz * 1.6)
    whistle = resonate(noise(rng, samples(seconds)),
                       lambda t: 430 + 120 * math.sin(t * 0.9) + 60 * math.sin(t * 2.3),
                       45)
    out = unit(body)
    mix(out, unit(whistle), 0.0, 0.22)
    return shaped(out, curve(swells))


def surround01():
    """Wind rising and dying, with something moaning a long way off."""
    rng = random.Random(401)
    out = wind(rng, 14.69, [(0, 0), (1.5, 0.35), (4.5, 1.0), (7.5, 0.4),
                            (10.5, 0.16), (14.69, 0)])
    far = voice(rng, 3.2, curve([(0, 88), (1.2, 104), (3.2, 70)]),
                [(0, "u"), (1.4, "o"), (3.2, "u")], breath=0.2)
    mix(out, lowpass(far, 700), 3.4, 0.5)
    return out


def surround02():
    """A still spell: crickets over a little wind."""
    rng = random.Random(402)
    out = wind(rng, 12.08, [(0, 0), (1.2, 0.6), (6.0, 0.45), (9.5, 0.15),
                            (12.08, 0)], hertz=190)
    for cricket, (hertz, every, first, level) in enumerate(
            ((3650, 0.83, 0.6, 0.34), (3950, 1.19, 1.35, 0.2))):
        t = first
        while t < 10.4:
            for pulse in range(3):
                chirp = [math.sin(2.0 * math.pi * hertz * n / RATE)
                         for n in range(samples(0.022))]
                mix(out, shaped(chirp, curve([(0, 0), (0.005, 1), (0.022, 0)])),
                    t + pulse * 0.036, level * (1.0 - t / 14.0))
            t += every * rng.uniform(0.92, 1.1)
    return out


def caw(rng, seconds=0.28, hertz=520):
    return voice(rng, seconds, curve([(0, hertz * 0.9), (0.06, hertz),
                                      (seconds, hertz * 0.72)]),
                 [(0, "a"), (seconds, "e")], gargle=61, breath=0.5,
                 envelope=curve([(0, 0), (0.025, 1), (seconds * 0.7, 0.7),
                                 (seconds, 0)]))


def creak(rng, seconds=1.1):
    """Dry wood: a slow train of ticks ringing at one pitch."""
    ticks = silence(seconds)
    t = 0.0
    while t < seconds:
        ticks[min(len(ticks) - 1, samples(t))] = rng.uniform(0.6, 1.0)
        t += 0.011 + 0.02 * abs(math.sin(t * 3.1)) * rng.uniform(0.8, 1.2)
    ring = resonate(ticks, curve([(0, 620), (seconds, 780)]), 55)
    return shaped(unit(ring), curve([(0, 0), (0.15, 1), (seconds * 0.8, 0.8),
                                     (seconds, 0)]))


def surround03():
    """Gusts, a crow, and a gate that wants oiling."""
    rng = random.Random(403)
    out = wind(rng, 23.48, [(0, 0.1), (2.5, 0.55), (5.0, 0.12), (9.0, 0.06),
                            (12.5, 0.3), (17.0, 0.35), (21.0, 0.8), (23.48, 0)])
    for at, level in ((6.9, 0.75), (7.35, 0.62), (7.8, 0.5)):
        mix(out, caw(rng), at, level)
    mix(out, creak(rng), 13.6, 0.55)
    mix(out, creak(rng, 0.7), 15.2, 0.4)
    far = voice(rng, 2.6, curve([(0, 76), (1.0, 92), (2.6, 58)]),
                [(0, "o"), (2.6, "u")], breath=0.3)
    mix(out, lowpass(far, 650), 19.4, 0.5)
    return out


# -- output ------------------------------------------------------------------

def levelled(signal, loudness, ceiling):
    """Scale to an RMS level in 8-bit steps, easing peaks under the ceiling."""
    def rms(values):
        return math.sqrt(sum(v * v for v in values) / len(values))

    def centred(values):
        mean = sum(values) / len(values)
        return [v - mean for v in values]

    source = centred(signal)
    gain = loudness / rms(source)
    # One pass of soft limiting; only the gain going into it is searched for.
    for _ in range(12):
        out = centred([ceiling * math.tanh(v * gain / ceiling) for v in source])
        gain *= loudness / rms(out)
    # A few milliseconds of fade at each end, so that nothing clicks.
    edge = samples(0.004)
    for n in range(edge):
        out[n] *= n / edge
        out[-1 - n] *= n / edge
    return out


SOUNDS = {  # name: (maker, loudness, ceiling), both in 8-bit steps from silence
    "gun": (gun, 8.3, 58),
    "zombie_hit": (zombie_hit, 11.5, 100),
    "zombie_sound01": (lambda: groan(1), 33.0, 112),
    "zombie_sound02": (lambda: groan(2), 18.0, 96),
    "zombie_sound03": (lambda: groan(3), 3.7, 24),
    "zombie_sound04": (lambda: groan(4), 9.5, 40),
    "zombie_sound05": (lambda: groan(5), 5.8, 28),
    "zombie_sound06": (lambda: groan(6), 9.3, 40),
    "zombie_sound07": (lambda: groan(7), 4.5, 20),
    "zombie_sound08": (lambda: groan(8), 11.5, 48),
    "surround01": (surround01, 7.6, 66),
    "surround02": (surround02, 3.3, 22),
    "surround03": (surround03, 6.5, 58),
}


def main():
    OUT.mkdir(exist_ok=True)
    for name, (maker, loudness, ceiling) in SOUNDS.items():
        signal = levelled(maker(), loudness, ceiling)
        data = bytes(max(0, min(255, 128 + int(round(v)))) for v in signal)
        with wave.open(str(OUT / f"{name}.wav"), "wb") as handle:
            handle.setnchannels(1)
            handle.setsampwidth(1)
            handle.setframerate(RATE)
            handle.writeframes(data)
        print(f"wrote {name}.wav")


if __name__ == "__main__":
    main()
