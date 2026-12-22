import json, struct, tempfile, unittest
from pathlib import Path
from vehicles import check_vehicle as cv

HEAD = 'id,name,speed,acceleration,handling,toughness,low_profile,slots_start,slots_max,price,unlock,repair_per_percent,width_m,height_m,length_m,trait,trait_values'
ROW = 'demo:rocket,Rocket,5,5,5,5,6,2,3,4000,shop,5,2.0,1.6,5.0,,'


def glb(path, parts, scale=None):
    """parts: (material, triangles, low corner, high corner), in glTF axes: x forward, y up, z right."""
    acc, prims, mats = [], [], []
    for m, tris, lo, hi in parts:
        if m not in mats: mats.append(m)
        acc += [{'componentType': 5126, 'type': 'VEC3', 'count': 8, 'min': lo, 'max': hi}, {'componentType': 5125, 'type': 'SCALAR', 'count': tris * 3}]
        prims.append({'attributes': {'POSITION': len(acc) - 2}, 'indices': len(acc) - 1, 'material': mats.index(m)})
    node = {'name': 'car', 'mesh': 0, **({'scale': scale} if scale else {})}
    doc = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [node], 'meshes': [{'primitives': prims}], 'accessors': acc, 'materials': [{'name': m} for m in mats]}
    j = json.dumps(doc).encode(); j += b' ' * (-len(j) % 4)
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 20 + len(j)) + struct.pack('<I4s', len(j), b'JSON') + j)


GOOD = [('paint_main', 900, [-2.5, 0, -1], [2.5, 1.6, 1]), ('glass', 20, [-1, 1, -.9], [1, 1.5, .9]), ('glow_head', 20, [2.3, .5, -.8], [2.5, .7, .8]),
        ('glow_tail', 20, [-2.5, .5, -.8], [-2.4, .7, .8]), ('glow_thruster', 20, [-1, 0, -.5], [1, .1, .5]), ('glow_sign', 20, [-.1, 1.5, -.4], [.1, 1.6, .4])]


class Pack(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.p = Path(t.name)
        self.pack = {'id': 'demo', 'name': 'Demo', 'version': '0.1', 'author': 'Someone', 'game_version': '0.1', 'needs': []}
        self.info = {'id': 'rocket', 'name': 'Rocket', 'kind': 'cab', 'size_m': [2.0, 1.6, 5.0], 'model': 'rocket.glb', 'made_with': 'Blender script', 'licence': 'Original work', 'sources': []}
        self.parts, self.scale, self.rows, self.simple = list(GOOD), None, [ROW], None

    def problems(self):
        d = self.p / 'vehicles' / self.info['id']; d.mkdir(parents=True, exist_ok=True)
        (self.p / 'pack.json').write_text(json.dumps(self.pack)); (d / 'vehicle.json').write_text(json.dumps(self.info))
        if self.rows is not None: (self.p / 'cabs.csv').write_text('\n'.join([HEAD, *self.rows]))
        glb(d / 'rocket.glb', self.parts, self.scale)
        if self.simple: glb(d / 'simple.glb', self.simple)
        return cv.check_pack(self.p)

    def has(self, word):
        found = self.problems(); self.assertTrue(any(word in x for x in found), found)

    def traffic(self):
        self.info.update(kind='traffic', layers=['middles'], simple_model='simple.glb'); self.rows = None
        self.parts = [p for p in GOOD if p[0] != 'glow_sign']; self.simple = [(m, 50, a, b) for m, _, a, b in self.parts]

    def test_good_cab(self): self.assertEqual(self.problems(), [])
    def test_good_traffic(self): self.traffic(); self.assertEqual(self.problems(), [])
    def giant(self, k=8, tall=8):
        self.traffic(); self.info.update(kind='giant', size_m=[2.0 * k / 2, 1.6 * tall / 1, 5.0 * k])
        grow = lambda v: [v[0] * k, v[1] * tall, v[2] * k / 2]
        self.parts = [(m, t, grow(a), grow(b)) for m, t, a, b in self.parts]; self.simple = [(m, t, grow(a), grow(b)) for m, t, a, b in self.simple]

    def test_good_giant(self): self.giant(); self.assertEqual(self.problems(), [])
    def test_giant_may_have_more_detail(self): self.giant(); self.parts[0] = ('paint_main', 55000, *self.parts[0][2:]); self.simple[0] = ('paint_main', 3000, *self.simple[0][2:]); self.assertEqual(self.problems(), [])
    def test_giant_too_small(self): self.giant(k=4); self.has('long')
    def test_giant_too_long(self): self.giant(k=13); self.has('long')
    def test_giant_needs_simple_model(self): self.giant(); del self.info['simple_model']; self.has('simple_model')
    def test_giant_needs_layers(self): self.giant(); del self.info['layers']; self.has('layers')
    def test_giants_are_two_to_four_times_the_largest_traffic(self):
        for i in (0, 2):
            most = cv.KINDS['traffic']['size'][i][1]; self.assertEqual(cv.KINDS['giant']['size'][i], (2 * most, 4 * most))
    def test_wrong_size(self): self.info['size_m'] = [2.0, 1.6, 6.0]; self.rows = [ROW.replace(',5.0,,', ',6.0,,')]; self.has('long')
    def test_centimetres(self): self.scale = [100, 100, 100]; self.has('long')
    def test_node_scale_is_counted(self): self.scale = [2, 1, 1]; self.has('long')
    def test_backwards(self):
        flip = lambda a, b: ([-b[0], *a[1:]], [-a[0], *b[1:]]); self.parts = [(m, t, *flip(a, b)) for m, t, a, b in GOOD]; self.has('backwards')
    def test_off_centre(self): self.parts = [(m, t, [a[0] + 2, *a[1:]], [b[0] + 2, *b[1:]]) for m, t, a, b in GOOD]; self.has('centre')
    def test_floating(self): self.parts = [(m, t, [a[0], a[1] + 1, a[2]], [b[0], b[1] + 1, b[2]]) for m, t, a, b in GOOD]; self.has('underside')
    def test_too_many_triangles(self): self.parts[0] = ('paint_main', 130000, *GOOD[0][2:]); self.has('triangles')
    def test_simple_model_needed(self): self.traffic(); del self.info['simple_model']; self.has('simple_model')
    def test_simple_model_too_heavy(self): self.traffic(); self.simple[0] = ('paint_main', 5000, *GOOD[0][2:]); self.has('triangles')
    def test_missing_material(self): self.parts = GOOD[1:]; self.has('paint_main')
    def test_cab_needs_sign(self): self.parts = GOOD[:-1]; self.has('glow_sign')
    def test_traffic_needs_layers(self): self.traffic(); self.info['layers'] = ['heaven']; self.has('layers')
    def test_cab_too_big_for_the_city(self):
        self.info['size_m'] = [3.4, 1.6, 5.0]; self.rows = [ROW.replace('2.0,1.6', '3.4,1.6')]; self.has('wide')
    def test_no_licence(self): self.info['licence'] = ''; self.has('licence')
    def test_stats_too_strong(self): self.rows = [ROW.replace('5,5,5,5,6', '9,9,9,9,9')]; self.has('26')
    def test_stat_out_of_range(self): self.rows = [ROW.replace('5,5,5,5,6', '11,1,1,1,1')]; self.has('speed')
    def test_unknown_trait(self): self.rows = [ROW[:-1] + 'can_teleport,']; self.has('trait')
    def test_row_missing(self): self.rows = []; self.has('cabs.csv')
    def test_row_without_prefix(self): self.rows = [ROW.replace('demo:', '')]; self.has('demo:rocket')
    def test_row_size_differs(self): self.rows = [ROW.replace('2.0,1.6', '2.1,1.6')]; self.has('cabs.csv')
    def test_bad_ids(self): self.pack['id'] = 'My Pack'; self.has('pack.json')
    def test_model_outside_folder(self): self.info['model'] = '../../../secret.glb'; self.has('model')
    def test_not_a_model(self): self.problems(); (self.p / 'vehicles/rocket/rocket.glb').write_bytes(b'hello'); self.assertTrue(any('glb' in x for x in cv.check_pack(self.p)))
    def test_empty_folder(self):
        with tempfile.TemporaryDirectory() as t: self.assertTrue(cv.check_pack(Path(t)))


class Rules(unittest.TestCase):
    def test_our_own_cabs_fit_the_rules(self):
        for r in cv.read_csv(cv.CONTENT / 'cabs.csv'):
            self.assertEqual(cv.stat_problems(r), [], r['id']); self.assertEqual(cv.limit_problems('cab', [float(r[k]) for k in cv.SIZE]), [], r['id'])
