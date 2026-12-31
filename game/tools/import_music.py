#!/usr/bin/env python3
"""Brings finished songs of the radio into the game: from tools/music/takes/*.wav to game/Music/*.ogg.

All get the same loudness, and none is made louder than it can be without breaking. Only songs of a station in content/radio.json,
and only what is new. Usage: import_music.py [SONG...]   A song by name is made again. Needs ffmpeg. Build the game afterwards,
or a package does not have the new ones.
"""
import json, pathlib, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
GAME = pathlib.Path(__file__).resolve().parents[1]
TAKES, OUT = GAME.parent / 'tools/music/takes', GAME / 'Music'
LOUDNESS, PEAK = -18, -1


def bring(song):
    wav, ogg = TAKES / f'{song}.wav', OUT / f'{song}.ogg'
    heard = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', wav, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True, check=True).stderr.split('Summary:')[1]
    loud, peak = (float(re.search(what, heard)[1]) for what in (r'I:\s+(-?[\d.]+) LUFS', r'Peak:\s+(-?[\d.]+) dBFS'))
    gain = min(LOUDNESS - loud, PEAK - peak)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', wav, '-af', f'volume={gain:.2f}dB', '-ar', '48000', '-ac', '2', '-c:a', 'libvorbis', '-q:a', '4', ogg], check=True)
    return f'{song}: {loud:.1f} LUFS, {gain:+.1f} dB, {ogg.stat().st_size / 1e6:.1f} MB'


OUT.mkdir(exist_ok=True)
songs = [s for one in json.loads((GAME.parent / 'content/radio.json').read_text(encoding='utf-8'))['stations'] for s in one['songs']]
wrong = set(sys.argv[1:]) - set(songs)
if wrong:
    sys.exit(f'On no station: {", ".join(sorted(wrong))}')
todo = [s for s in songs if (TAKES / f'{s}.wav').exists() and (s in sys.argv[1:] or not sys.argv[1:] and not (OUT / f'{s}.ogg').exists())]
with ThreadPoolExecutor(4) as pool:
    for line in pool.map(bring, todo):
        print(line)
print(f'{len(list(OUT.glob("*.ogg")))} of {len(songs)} songs are in the game')
