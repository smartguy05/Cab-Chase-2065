#!/usr/bin/env python3
"""Brings finished songs of the radio into the game: from tools/music/takes/*.wav to game/Music/*.ogg.

All get the same loudness, and none is made louder than it can be without breaking. Only songs of a station in content/radio.json,
the jingles and the loops of a chase, and only what is new. Usage: import_music.py [SONG...]   A song by name is made again. Needs ffmpeg. Build the game afterwards,
or a package does not have the new ones.
"""
import json, pathlib, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
GAME = pathlib.Path(__file__).resolve().parents[1]
TAKES, OUT = GAME.parent / 'tools/music/takes', GAME / 'Music'
LOUDNESS, PEAK = -18, -1


# The music of a chase goes round and round: from where in the song, on a beat, and for how many beats. All are 128 beats a minute.
# A song fades out at its end, so the loop is a piece of its middle, where it comes back to the same place.
LOOPS = {'mus_chase_low': (46.015, 64), 'mus_chase_mid': (18.906, 64), 'mus_chase_high': (7.761, 96)}
BEAT, FADE = 60 / 128, 0.1
# A station's jingle ends by itself and then is silent for a while. That silence goes
JINGLES = [f'mus_jingle_{one}' for one in 'halo ledger terrace adstream noodle tramline lantern understory drip oldworld'.split()]


def loop(song, to):
    """Its very end fades into what comes before its beginning, so that nobody hears where it begins again."""
    start, beats = LOOPS[song]
    cut = f'[0]atrim={start}:{start + beats * BEAT},asetpts=PTS-STARTPTS[a];[0]atrim={start - FADE}:{start},asetpts=PTS-STARTPTS[b];[a][b]acrossfade=d={FADE}:c1=qsin:c2=qsin,atrim=end_sample={round(beats * BEAT * 48000)}'
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', TAKES / f'{song}.wav', '-filter_complex', cut, '-ar', '48000', to], check=True)


def bring(song):
    wav, ogg = TAKES / f'{song}.wav', OUT / f'{song}.ogg'
    if song in LOOPS:
        loop(song, wav := pathlib.Path(tempfile.gettempdir()) / f'cab_{song}.wav')
    if song in JINGLES:
        whole, wav = wav, pathlib.Path(tempfile.gettempdir()) / f'cab_{song}.wav'
        quiet = 'areverse,silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.3,areverse'
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', whole, '-af', quiet, wav], check=True)
    heard = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', wav, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True, check=True).stderr.split('Summary:')[1]
    loud, peak = (float(re.search(what, heard)[1]) for what in (r'I:\s+(-?[\d.]+) LUFS', r'Peak:\s+(-?[\d.]+) dBFS'))
    gain = min(LOUDNESS - loud, PEAK - peak)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', wav, '-af', f'volume={gain:.2f}dB', '-ar', '48000', '-ac', '2', '-c:a', 'libvorbis', '-q:a', '4', ogg], check=True)
    return f'{song}: {loud:.1f} LUFS, {gain:+.1f} dB, {ogg.stat().st_size / 1e6:.1f} MB'


OUT.mkdir(exist_ok=True)
songs = [s for one in json.loads((GAME.parent / 'content/radio.json').read_text(encoding='utf-8'))['stations'] for s in one['songs']] + list(LOOPS) + JINGLES
wrong = set(sys.argv[1:]) - set(songs)
if wrong:
    sys.exit(f'On no station: {", ".join(sorted(wrong))}')
todo = [s for s in songs if (TAKES / f'{s}.wav').exists() and (s in sys.argv[1:] or not sys.argv[1:] and not (OUT / f'{s}.ogg').exists())]
with ThreadPoolExecutor(4) as pool:
    for line in pool.map(bring, todo):
        print(line)
print(f'{len(list(OUT.glob("*.ogg")))} of {len(songs)} songs are in the game')
