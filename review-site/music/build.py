"""Makes items.json for the music prompt page from content/music.json, worded for each tool. Run: python3 review-site/music/build.py"""
import json, pathlib
H = pathlib.Path(__file__).parent; M = json.loads((H.parents[1] / 'content/music.json').read_text(encoding='utf-8'))
PARTS = [('Music test', 'Make these three in each tool, then pick a winner by ear.', None),
    ('Noodle Heights 88', 'Funk and soul. The sixth song is in the music test.', 'song_noodle-heights-88'), ('Tramline', 'Old favourites, newly written. Three with words, three without.', 'song_tramline'),
    ('Ledger FM', 'Clean electronic. No words.', 'song_ledger-fm'), ('Adstream', 'Techno made from jingles. Each one is an advert.', 'song_adstream'),
    ('Lantern Bass', 'Heavy club music, no words. The sixth song is in the music test.', 'song_lantern-bass'), ('Radio Understory', 'Dub and hip-hop. Three with words, three without.', 'song_radio-understory'),
    ('Jingles', 'Six stations, and Uncle Bao.', ('song_station-jingles', 'song_bao-jingle')), ('Missions and chases', 'Big Lull, the Choir and the chase music.', ('song_lull-solo', 'song_choir', 'song_chase')),
    ('Title and garage', 'The main tune, and something calm to work to.', ('song_title', 'song_garage')),
    ('Old World Radio', 'Act 2, from mission 7. Newly written rock and roll from before the city went up. Four with words, two without. Make clean recordings, because wear can be added later and never taken away.', 'song_old-world-radio'),
    ('The Drip', 'Act 2, from mission 7. Slow ambient music, no words. Listen for an electrical hum, because a hum that stops is a warning in mission 13.', 'song_the-drip'),
    ('Halo Classical', 'Act 3, from mission 12. Strings and piano, no words. The first of its six songs is in the music test.', 'song_halo-classical'),
    ('The Terrace', 'Act 3, from mission 12. Lounge and soft jazz. Three with words, three without.', 'song_the-terrace'),
    ('Later jingles', 'For the four stations that open after Act 1.', 'later')]
def length(s): return f'{s} seconds' if s < 90 else f"{s // 60} minute{'s' if s >= 120 else ''}" + (f' {s % 60} seconds' if s % 60 else '')
def avoid(t):
    sung = bool(t['lyrics']); return t.get('avoid', []) + ([] if sung or t['asset'] == 'song_choir' else ['vocals']) + M['avoid_always'] + ([] if sung else M['avoid_without_words'])
def boxes(t):
    sung = bool(t['lyrics']); wordless = t['asset'] == 'song_choir'
    rule = '' if sung or wordless else 'Instrumental.'
    pace = f"{t['bpm']} BPM, {t['key']}."
    one = f"{t['style']} {pace} Length: about {length(t['seconds'])}. {'' if 'nstrumental' in t['style'] else rule}".strip() + (f"\n\nLyrics:\n{t['lyrics']}" if sung else '')
    key = t['key'].replace(' flat', 'b').replace(' sharp', '#').replace('major', 'Major').replace('minor', 'Minor')
    j = lambda d: json.dumps(d, ensure_ascii=False, indent=2)
    return {'google': [['Prompt', one]],
        'eleven': [['Request body', j({'prompt': one, 'music_length_ms': t['seconds'] * 1000, 'force_instrumental': not sung})]],
        'suno': [['Style box', f"{t['style']} {pace}" + ('' if 'nstrumental' in t['style'] or not rule else ' ' + rule)], ['Exclude box', ', '.join(avoid(t))]] + ([['Lyrics box', t['lyrics']]] if sung else []),
        'flash': [['Description', t['style'] + ('' if 'nstrumental' in t['style'] or not rule else ' ' + rule)]] + ([['Lyrics', t['lyrics']]] if sung else [])
            + [['Settings to choose in the app', f"Length: {t['seconds']} seconds\nBPM: {t['bpm']}\nKey: {t['key'].replace(' flat', '♭').replace(' sharp', '#')}\nTime signature: {t.get('beats', 4)}/4"]],
        'ace': [['Request body', j({'prompt': t['style'], 'lyrics': t['lyrics'] or '[Instrumental]', 'bpm': t['bpm'], 'key_scale': key, 'time_signature': str(t.get('beats', 4)), 'audio_duration': t['seconds'], 'audio_format': 'wav', 'batch_size': 2})]]}
def item(t): return {**{k: t[k] for k in ('id', 'name', 'used_in', 'bpm', 'key', 'note')}, 'length': length(t['seconds']), 'sung': bool(t['lyrics']), 'later': bool(t.get('later')), 'avoid': ', '.join(avoid(t)), 'boxes': boxes(t)}
T = M['tracks']; out = []
for title, blurb, assets in PARTS:
    mine = [t for t in T if t['id'] in M['test']] if assets is None else [t for t in T if t.get('later') and t['asset'] == 'song_station-jingles'] if assets == 'later' else [t for t in T if not (t.get('later') and t['asset'] == 'song_station-jingles') and t['asset'] in ((assets,) if isinstance(assets, str) else assets) and t['id'] not in M['test']]
    out.append({'title': title, 'blurb': blurb, 'items': [item(t) for t in mine]})
assert sorted(i['id'] for p in out for i in p['items']) == sorted(t['id'] for t in T), 'a track is missing or repeated'
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in out) + '\n]\n', encoding='utf-8')
print(len(T), 'prompts')
