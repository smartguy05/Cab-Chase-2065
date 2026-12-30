"""Run: python3 -m unittest discover -s tools/grey_district/tests"""
import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build
import check
import model
from geometry import Box, Grid, legs
from standing import carry, tower

FLAT = dict(id='test', layer='middles', x=0, y=0, size_x=400, size_y=400, floors=[0, 40])


def route(id, path, kind='alley', **more):
    return dict(dict(id=id, kind=kind, width_m=10, height_m=10, one_way=False, joins=[],
                     path=path, **{'from': id+'_a', 'to': id+'_b'}), **more)


def place(id, kind, x, y, floor, **more):
    return dict(id=id, name=id, kind=kind, x=x, y=y, floor=floor, district='test', **more)


class SmallMap(unittest.TestCase):
    def scene(self, *routes, places=()):
        return build.generate(FLAT, list(routes), list(places))

    def test_bent_alley_is_clear_and_walled(self):
        scene = self.scene(route('bend', [(-150, 0, 70), (0, 20, 70), (60, 150, 80)]))
        self.assertEqual(check.validate(scene), [])
        self.assertTrue(any(b['kind'] == 'wall' for b in scene['blocks']))

    def test_check_notices_a_block_in_the_way_and_missing_walls(self):
        scene = self.scene(route('bend', [(-150, 0, 70), (150, 0, 70)]))
        blocked = dict(scene, blocks=scene['blocks']+[Box((0, 0, 70), (2, 2, 2)).record()])
        self.assertTrue(any('hit by' in e for e in check.validate(blocked)))
        bare = dict(scene, blocks=[b for b in scene['blocks'] if b['kind'] not in ('wall', 'tower')])
        self.assertTrue(any('both walls' in e for e in check.validate(bare)))

    def test_slot_narrows_to_exactly_its_width(self):
        slot = route('slot', [(-150, 0, 70), (150, 0, 70)], type='slot', width_m=4, min_width_m=2.2)
        pinch = [b for b in self.scene(slot)['blocks'] if b['kind'] == 'pinch']
        self.assertEqual(len(pinch), 2)
        inner = sorted(abs(b['centre'][1])-b['half'][1] for b in pinch)
        self.assertAlmostEqual(sum(inner), 2.2)
        self.assertGreater(2*pinch[0]['half'][2], 3)

    def test_lane_keeps_its_canyon(self):
        scene = self.scene(route('lane', [(-200, 0, 70), (200, 0, 70)], 'lane', width_m=12, height_m=8))
        canyon = Box((0, 0, 70), (200, 29.9, 4))
        self.assertFalse(any(canyon.overlaps(Box(**b)) for b in scene['blocks']))

    def test_ledge_can_be_landed_on(self):
        ledge = place('ledge', 'hiding', 50, 60, 20, hiding='ledge')
        scene = self.scene(route('way', [(-150, 0, 70), (150, 0, 70)]), places=[ledge])
        slab = next(b for b in scene['blocks'] if b['kind'] == 'ledge')
        self.assertEqual(list(slab['half'][:2]), [2, 4.5])
        x, y, z = slab['centre']
        above = Box((x, y, z+.31+20), (1.2, 2.6, 20))
        self.assertFalse(any(Grid(Box(**b) for b in scene['blocks']).hits(above)))

    def test_north_is_not_mirrored(self):
        scene = self.scene(route('way', [(-150, 0, 70), (150, 0, 70)]))
        scene['blocks'] = [Box((30, 100, 10), (1, 2, 3), 30).record()]
        data = model.encode(scene)
        doc = json.loads(data[20:20+int.from_bytes(data[12:16], 'little')])
        self.assertEqual(doc['nodes'][0]['translation'], [30, 10, -100])


class RealMap(unittest.TestCase):
    def test_every_district_passes_and_reads_back(self):
        for key in build.DATA[0]:
            with self.subTest(key):
                scene = build.build(key)
                self.assertEqual(check.validate(scene), [])
                model.verify(model.encode(scene), scene)

    def test_same_every_time(self):
        self.assertEqual(json.dumps(build.build('noodle_heights')), json.dumps(build.build('noodle_heights')))

    def test_joined_alleys_are_still_there(self):
        scene = build.build('noodle_heights')
        names = {e.get('name') for e in scene['routes'] if e['parts']}
        self.assertLessEqual({'The Laundry Line', 'The Cat Door', 'The Back Stairs', 'Kettle Cut'}, names)


class NothingFloats(unittest.TestCase):
    ground = Box((0,0,-1),(500,500,1),0,'ground','ground')

    def test_a_road_leaves_enough_to_stand_on(self):
        beside = Box((0,14,100),(200,10,8))
        through = Box((0,0,100),(200,40,8))
        self.assertEqual(max(b.centre[2]+b.half[2] for b in tower(0,0,24,24,0,210,[beside])),210)
        self.assertLess(max(b.centre[2]+b.half[2] for b in tower(0,0,24,24,0,210,[through])),92)
        for b in tower(0,0,24,24,0,210,[beside]):
            self.assertFalse(b.overlaps(beside))

    def test_a_loose_wall_is_held(self):
        wall = Box((0,0,100),(8,1,5),20,'wall','alley')
        city,loose = carry([self.ground,wall],Grid())
        self.assertEqual(loose,[])
        self.assertGreater(len(city.blocks),2)


if __name__ == '__main__':
    unittest.main()
