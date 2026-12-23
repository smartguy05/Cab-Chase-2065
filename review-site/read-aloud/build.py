"""Makes the printed pages for testing Roe's offer on people. Run it again after any change to the script.
The words come from content/script/M18.csv, and the introduction from docs/story/act-4-script.md."""
import csv, html, pathlib, re
R = pathlib.Path(__file__).resolve().parents[2]; e = html.escape
lines = [l for l in csv.DictReader(open(R / 'content/script/M18.csv', encoding='utf-8')) if l['step'] == 'the_offer' or l['step'] == 'top' and l['trigger'] != 'end']
assert lines[-1]['speaker'] == 'tick', 'the test should stop at Tick'
intro = re.findall(r'^   > (.+)$', (R / 'docs/story/act-4-script.md').read_text(encoding='utf-8'), re.M); assert len(intro) == 3
WHO = dict(roe='Roe', dell='Dell', wren='Miss Adair', hask='Mr. Hask', varga='Varga', nana='Mrs. Quill', tick='Tick')
def script(notes):
    return '<div class="s">' + ''.join(f'<p class="{l["speaker"]}"><b>{WHO[l["speaker"]]}</b><span>{e(l["text"])}' + (f'<i>{e(l["direction"])}</i>' if notes else '') + '</span></p>' for l in lines) + '</div>'
def ask(n, q, rows): return f'<h2>{n}. {q}</h2>' + '<div class="w"></div>' * rows
page = f'''<!DOCTYPE html><html lang="en"><meta charset="utf-8"><title>Roe's offer, to read aloud</title><style>
@page {{ size: A4; margin: 16mm 18mm }} * {{ box-sizing: border-box }}
body {{ font: 12.5pt/1.42 "Liberation Sans", Arial, sans-serif; color: #111; margin: 0 auto; max-width: 174mm }}
section {{ break-after: page }} section:last-child {{ break-after: auto }}
h1 {{ font-size: 21pt; line-height: 1.15; margin: 0 0 3mm }} h2 {{ font-size: 13.5pt; margin: 6mm 0 2mm }}
.say {{ border: 1.5pt solid #111; padding: 4mm 5mm; font-size: 13.5pt; margin: 0 }} .say p {{ margin: 0 0 3mm }} .say p:last-child {{ margin: 0 }} ul {{ margin: 0; padding-left: 5mm }} li {{ margin: 1mm 0 }}
.s p {{ display: grid; grid-template-columns: 30mm 1fr; margin: 0; padding: 1.7mm 2mm; break-inside: avoid }} .s .dell {{ background: #e6e6e6; -webkit-print-color-adjust: exact; print-color-adjust: exact }}
.s i {{ display: block; font-size: 10pt; color: #444 }} .w {{ border-bottom: 1pt solid #888; height: 10.5mm }} .box {{ font-size: 15pt; margin: 3mm 0 }} .ten {{ font-size: 16pt; word-spacing: 7mm }}
</style>
<section><h1>Your copy</h1><h2>Say this first, and nothing else</h2><div class="say">{"".join(f"<p>{e(p)}</p>" for p in intro)}</div>
<h2>Then</h2><ul><li>Give them their copy. They read Dell. You read everybody else.</li><li>Read Roe warmly. He is a good host, and he means it.</li><li>Leave a real silence before Mr. Hask.</li><li>Tick is the cab's meter. Stop after its line. Ask the three questions, and do not discuss anything until all three are answered.</li><li>If they ask about the bird, say: “There's a parrot that copies his voice. It doesn't matter here.”</li><li>Do not say which you would choose.</li></ul></section>
<section><h1>Your copy: the call</h1>{script(True)}</section>
<section><h1>You are Dell</h1><p>Read the grey lines. Take your time.</p>{script(False)}</section>
<section><h1>Answers</h1><p>One sheet for each person. Write down their exact words.</p>
<h2>1. Which light would you fly to?</h2><p class="box">&#9633; The council &nbsp;&nbsp;&nbsp; &#9633; His terrace</p>
{ask(2, 'Which line decided it?', 4)}<h2>3. How sure are you, out of ten?</h2><p class="ten">1 2 3 4 5 6 7 8 9 10</p>
{ask(4, 'Did they ask who anybody was?', 2)}{ask(5, 'Anything else they said', 5)}</section></html>'''
(pathlib.Path(__file__).parent / 'index.html').write_text(page, encoding='utf-8'); print(len(lines), 'lines to read')
