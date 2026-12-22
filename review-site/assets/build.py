"""Makes items.json for the asset list page from content/assets.csv. Run: python3 review-site/assets/build.py"""
import csv, json, pathlib
H = pathlib.Path(__file__).parent; ROOT = H.parents[1]
rows = list(csv.DictReader((ROOT / 'content/assets.csv').open(newline='', encoding='utf-8')))
START = 'Start here'; DECIDE = 'Decide first'
BLURB = {
    START: 'Tests that shape everything else. Do these before any final model, song or voice.',
    DECIDE: 'The docs do not say. Pick an answer and write it in the note.',
    'Cabs': 'The three cabs you can own in Act 1, and everything that changes on them.',
    'Accessories': 'Small parts you can see on the cab.',
    'Police': 'You should know each one by its outline and its sound.',
    'Traffic': 'Twelve kinds, made from shared parts.',
    'People': 'Criminals, crew, passengers and crowds.',
    'Building kits': 'Pieces that are reused everywhere. This is most of the city.',
    'Landmarks': 'One of a kind. Players find their way by these. Noodle Heights comes first.',
    'Places': 'Stops, garages and the rooms you fly through.',
    'Hidden things and props': 'Collectables, and what passengers carry.',
    'Story pictures': 'The opening scene. Dell’s face is never shown.',
    'Billboards and signs': 'The same advertisers as the radio.',
    'Screen art': 'Icons, portraits, lettering and paint.',
    'Effects': 'Light, weather, smoke and speed. Made in the engine.',
    'Voices': 'One voice each, always the same. The number is how many recordings.',
    'Music': 'Made ahead of time. Keep the receipt, date and prompt.',
    'Cab sounds': 'The cab should sound heavy.', 'Police sounds': 'You should know who is behind you without looking.',
    'City sounds': 'Each layer has its own background.', 'Mission and screen sounds': 'Small sounds with a job to do.'}
for r in rows: r['part'] = DECIDE if r['need'] == 'decide' else START if r['step'] in ('2.A', '2.B') or r['id'] == 'song_test' else r['group']
KEYS = ('id', 'name', 'kind', 'step', 'need', 'count', 'used_in', 'brief', 'tool', 'licence', 'status')
out = [{'title': t, 'blurb': b, 'items': [{k: r[k] for k in KEYS} for r in rows if r['part'] == t]} for t, b in BLURB.items() if any(r['part'] == t for r in rows)]
assert sum(len(p['items']) for p in out) == len(rows), 'a group has no description'
(H / 'items.json').write_text('[\n' + ',\n'.join(json.dumps(p, ensure_ascii=False) for p in out) + '\n]\n', encoding='utf-8')
print(len(rows), 'rows,', len(out), 'parts')
