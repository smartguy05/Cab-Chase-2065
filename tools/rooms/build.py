"""The rooms that an alley goes straight through. Run: blender -b -P tools/rooms/build.py [-- ROOM...]

Writes rooms.glb with one object for each room, and people.json with where people sit, stand and dance in it.
In metres: x to the right, y the way the cab flies, z up from the floor. The cab comes in at y = 0, in the middle, x = 0.
Nothing solid stands in the way of the cab, which is as wide as PASS says at its narrowest.
"""
import json
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
# Size inside: wide, long, high. Height of the middle of the way above the floor. Clear width at the narrowest
ROOMS = {'kitchen': (11, 30, 6.2, 3.0, 3.5), 'tickets': (16, 40, 9, 3.6, 4), 'canteen': (17, 44, 7.2, 3.4, 4),
         'tiger': (11, 28, 6.9, 3.3, 3.5), 'ballroom': (14, 44, 10, 4.2, 6),
         'arcade': (7.3, 88, 7.4, 3.4, 3.5), 'lilies': (15, 42, 8, 3.4, 3.5)}
PAINTS = {  # Linear colour, roughness, metal, light
    'Plaster': ((.55, .42, .27), .9, 0, 0), 'Peach': ((.72, .33, .19), .9, 0, 0), 'Mint': ((.2, .46, .36), .85, 0, 0),
    'Cream': ((.68, .58, .42), .8, 0, 0), 'Teal': ((.02, .16, .16), .5, 0, 0), 'Red': ((.5, .03, .02), .45, 0, 0),
    'Mustard': ((.62, .33, .04), .7, 0, 0), 'Blue': ((.05, .14, .34), .7, 0, 0), 'White': ((.75, .75, .7), .5, 0, 0),
    'Wood': ((.2, .09, .035), .55, 0, 0), 'Dark wood': ((.055, .024, .012), .4, 0, 0), 'Parquet': ((.3, .14, .05), .25, 0, 0),
    'Parquet dark': ((.17, .07, .025), .25, 0, 0), 'Steel': ((.5, .52, .54), .3, 1, 0), 'Iron': ((.03, .032, .035), .5, .6, 0),
    'Brass': ((.72, .42, .12), .28, 1, 0), 'Copper': ((.7, .25, .11), .3, 1, 0), 'Tile': ((.5, .55, .5), .25, 0, 0),
    'Tile dark': ((.035, .06, .07), .25, 0, 0), 'Glass': ((.02, .035, .045), .08, 0, 0), 'Green': ((.05, .2, .04), .8, 0, 0),
    'Pink': ((.66, .2, .24), .9, 0, 0), 'Concrete': ((.2, .2, .19), .9, 0, 0), 'Velvet': ((.2, .008, .02), .95, 0, 0),
    'Frosted': ((.5, .66, .62), .2, 0, .35), 'Water': ((.01, .05, .055), .04, 0, 0), 'Lily': ((.9, .55, .66), .6, 0, .25), 'Leaf': ((.03, .17, .05), .5, 0, 0),
    'Hedge': ((.028, .075, .03), .85, 0, 0), 'Hedge light': ((.05, .115, .042), .85, 0, 0), 'Hedge dark': ((.016, .045, .02), .9, 0, 0),
    'Lawn': ((.055, .115, .04), .95, 0, 0), 'Lawn light': ((.08, .15, .05), .95, 0, 0), 'Gravel': ((.45, .36, .25), .95, 0, 0),
    'Gilt': ((.8, .5, .14), .3, 1, 0), 'Warm lamp': ((1, .62, .28), .5, 0, 3), 'White lamp': ((1, .93, .8), .5, 0, 2.2),
    'Flame': ((.12, .3, 1), .5, 0, 4), 'Red lamp': ((1, .08, .03), .5, 0, 3), 'Green lamp': ((.15, 1, .35), .5, 0, 2.5), 'Crystal': ((1, .8, .5), .1, 0, 2.5),
}
rng = random.Random(2165)


class Room:
    def __init__(self, name):
        self.name = name
        self.w, self.l, self.h, self.mid, self.narrow = ROOMS[name]
        self.mesh = bmesh.new()
        self.paints, self.people, self.lights, self.solid = [], [], [], []

    def _paint(self, faces, paint):
        if paint not in self.paints:
            self.paints.append(paint)
        for f in faces:
            f.material_index = self.paints.index(paint)

    def box(self, x, y, z, sx, sy, sz, paint, yaw=0, tilt=0):
        """Its middle on the floor plane x, y, its underside at z."""
        m = Matrix.Translation((x, y, z+sz/2)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Rotation(math.radians(tilt), 4, 'X') @ Matrix.Diagonal((sx, sy, sz, 1))
        made = bmesh.ops.create_cube(self.mesh, size=1, matrix=m)
        self._paint({f for v in made['verts'] for f in v.link_faces}, paint)
        # What a cab bumps into: whatever is large, as plain boxes
        if not yaw and not tilt and sorted((sx, sy, sz))[1] >= .5 and sz > .04:
            self.solid.append([round(v, 3) for v in (x, y, z+sz/2, sx, sy, sz)])

    def rod(self, a, b, r, paint, r2=None, n=12):
        a, b = Vector(a), Vector(b)
        d = b-a
        m = Matrix.Translation((a+b)/2) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        made = bmesh.ops.create_cone(self.mesh, cap_ends=True, segments=n, radius1=r, radius2=r if r2 is None else r2, depth=d.length, matrix=m)
        self._paint({f for v in made['verts'] for f in v.link_faces}, paint)

    def post(self, x, y, r, paint):
        """A column, which stops a cab."""
        self.rod((x, y, 0), (x, y, self.h), r, paint, n=20)
        self.solid.append([x, y, self.h/2, r*1.8, r*1.8, self.h])

    def ball(self, x, y, z, r, paint, flat=1, n=12):
        m = Matrix.Translation((x, y, z)) @ Matrix.Diagonal((1, 1, flat, 1))
        made = bmesh.ops.create_uvsphere(self.mesh, u_segments=n, v_segments=max(6, n//2), radius=r, matrix=m)
        self._paint({f for v in made['verts'] for f in v.link_faces}, paint)

    def person(self, kind, x, y, face, does='looks', z=0):
        """face: 0 looks along the way, 90 to the left."""
        self.people.append([kind, round(x, 2), round(y, 2), round(z, 2), face, does])

    def light(self, x, y, z, colour, power):
        self.lights.append([round(x, 2), round(y, 2), round(z, 2), *colour, power])

    def shell(self, floor, wall, ceiling, low=None, low_h=1.3, tile=None, tiles=(1, 1)):
        w, l, h = self.w, self.l, self.h
        # A little shorter than the walls across it, or both would show in the same place
        self.box(0, l/2, -.28, w+.5, l-.2, .28, floor)
        self.box(0, l/2, h, w+.5, l-.2, .28, ceiling)
        for s in (-1, 1):
            self.box(s*(w/2+.13), l/2, 0, .26, l-.2, h, wall)
            if low:
                self.box(s*(w/2-.03), l/2, 0, .06, l-.2, low_h, low)
                self.box(s*(w/2-.06), l/2, low_h, .12, l-.2, .08, 'Dark wood' if low != 'Tile' else 'Teal')
        if tile:
            nx, ny = int(w/tiles[0]), int(l/tiles[1])
            for i in range(nx):
                for j in range(ny):
                    if (i+j) % 2:
                        self.box((i+.5)*w/nx-w/2, (j+.5)*l/ny, 0, w/nx-.01, l/ny-.01, .012, tile)

    def front(self, y, half, low, high, paint, thick=.5, frame='Dark wood', inner=True):
        """A wall across the way, with a hole for the cab from low to high."""
        w, h = self.w, self.h
        for s in (-1, 1):
            self.box(s*(half+w/2+.3)/2, y, -.3, w/2+.3-half, thick, h+.6, paint)
            self.box(s*(half+.1), y, low, .2, thick+.16, high-low, frame)
        self.box(0, y, high, 2*half, thick, h+.3-high, paint)
        self.box(0, y, high-.1, 2*half+.4, thick+.16, .25, frame)
        if low > -.3:
            self.box(0, y, -.3, 2*half, thick, low+.3, paint)
            self.box(0, y, low-.1, 2*half+.4, thick+.3, .14, frame)

    def lamp(self, x, y, drop, r, shade, light='Warm lamp'):
        top = self.h
        self.rod((x, y, top), (x, y, top-drop), .02, 'Iron', n=6)
        self.rod((x, y, top-drop-.3), (x, y, top-drop), r, shade, r*.25, n=20)
        self.ball(x, y, top-drop-.3, r*.5, light, .6)

    def plant(self, x, y, z, r=.35):
        self.rod((x, y, z), (x, y, z+r), r*.5, 'Copper', r*.65)
        for i in range(9):
            a = i*2.4
            self.rod((x, y, z+r), (x+math.cos(a)*r, y+math.sin(a)*r, z+r*(2+.5*math.sin(i*5))), .05, 'Green', .01, 5)

    def chair(self, x, y, face, paint='Wood'):
        t = math.radians(face)
        f = Vector((-math.sin(t), math.cos(t)))
        side = Vector((f.y, -f.x))
        self.box(x, y, .42, .44, .44, .05, paint, face)
        b = Vector((x, y))-f*.2
        self.box(b.x, b.y, .5, .42, .05, .5, paint, face)
        for i in (-1, 1):
            for j in (-1, 1):
                p = Vector((x, y))+f*.18*i+side*.18*j
                self.rod((p.x, p.y, 0), (p.x, p.y, .44), .022, paint, n=6)

    def picture(self, s, y, z, a, b, paint):
        x = s*(self.w/2-.04)
        self.box(x, y, z, .07, a+.16, b+.16, 'Gilt')
        self.box(x-s*.03, y, z+.08, .05, a, b, paint)

    def shelf(self, s, y, z, long, things):
        x = s*(self.w/2-.2)
        self.box(x, y, z, .4, long, .05, 'Wood')
        u = y-long/2+.2
        while u < y+long/2-.15:
            k, c = rng.choice(things), rng.choice(('Cream', 'Red', 'Teal', 'Mustard', 'Copper', 'Blue', 'White'))
            if k == 'jar':
                self.rod((x, u, z+.05), (x, u, z+.05+rng.uniform(.18, .34)), .08, c)
            elif k == 'plate':
                self.rod((x+s*.05, u, z+.22), (x+s*.08, u, z+.22), .16, c, n=18)
            else:
                self.box(x, u, z+.05, .24, .07, rng.uniform(.22, .34), c)
            u += rng.uniform(.16, .36)

    def finish(self):
        self.mesh.normal_update()
        data = bpy.data.meshes.new(self.name)
        self.mesh.to_mesh(data)
        self.mesh.free()
        for p in self.paints:
            data.materials.append(material(p))
        it = bpy.data.objects.new(self.name, data)
        bpy.context.scene.collection.objects.link(it)
        edge = it.modifiers.new('Edge', 'BEVEL')
        edge.width, edge.segments, edge.limit_method, edge.angle_limit = .012, 1, 'ANGLE', math.radians(50)
        return it


def material(name):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    colour, rough, metal, light = PAINTS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*colour, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if light:
        b.inputs['Emission Color'].default_value = (*colour, 1)
        b.inputs['Emission Strength'].default_value = light
    return m


def kitchen():
    """Mrs. Okafor's flat: in at the balcony, past the stove, out at the bedroom."""
    r = Room('kitchen')
    w = r.w/2
    r.shell('Cream', 'Mint', 'Cream')
    # The balcony, with a gap in its rail where the cab comes in
    r.box(0, -1.3, -.3, r.w+.6, 2.6, .3, 'Concrete')
    for s in (-1, 1):
        for i in range(12):
            r.rod((s*(2.9+i*.24), -2.5, 0), (s*(2.9+i*.24), -2.5, 1.1), .02, 'Iron', n=6)
        r.box(s*4.25, -2.5, 1.1, 2.9, .08, .06, 'Dark wood')
        r.plant(s*3.4, -2.1, 0, .5)
        r.plant(s*4.6, -2.0, 0, .4)
    r.front(.25, 2.7, .5, 5.5, 'Peach', frame='Teal')
    for s in (-1, 1):  # The shutters stand open
        r.box(s*3.9, -.08, .6, 2, .08, 4.8, 'Teal')
        for k in range(14):
            r.box(s*3.9, -.14, .85+k*.32, 1.7, .05, .1, 'Mint')
    # The kitchen: y from 1 to 14
    for i in range(11):
        for j in range(13):
            if (i+j) % 2:
                r.box(i-5, 1+j, 0, .99, .99, .012, 'Tile dark')
    r.box(w-.55, 6.6, 0, 1.1, 10.4, .9, 'Teal')
    r.box(w-.6, 6.6, .9, 1.25, 10.6, .07, 'Wood')
    r.box(w-.02, 6.6, .97, .05, 10.6, 1.5, 'Tile')
    for j in range(8):
        r.box(w-1.12, 2.1+j*1.3, .12, .04, 1.1, .68, 'Cream')
        r.ball(w-1.16, 2.5+j*1.3, .66, .035, 'Brass', n=8)
    r.box(w-.65, 7, 0, 1.3, 2.2, 1, 'Cream')         # The stove
    r.box(w-1.32, 7, .2, .05, 1.5, .5, 'Glass')
    for i, j in ((-.35, -.6), (.25, -.6), (-.35, .6), (.25, .6)):
        r.rod((w-.65+i, 7+j, 1), (w-.65+i, 7+j, 1.05), .2, 'Flame', n=16)
    r.rod((w-.4, 6.4, 1.06), (w-.4, 6.4, 1.5), .26, 'Red', n=20)
    r.rod((w-.4, 7.6, 1.06), (w-.4, 7.6, 1.35), .3, 'Copper', n=20)
    r.rod((w-1, 7.6, 1.06), (w-1, 7.6, 1.16), .22, 'Iron', .27, 20)
    r.box(w-.5, 7, 2.7, 1, 2.3, .5, 'Copper')        # The hood
    r.box(w-.35, 7, 3.2, .6, 1, 3, 'Copper')
    r.box(w-.6, 3.6, .93, .7, 1, .05, 'Steel')
    r.rod((w-.2, 3.6, .97), (w-.2, 3.6, 1.45), .025, 'Steel')
    for y in (3.3, 10.6):
        for z in (2.5, 3.3):
            r.shelf(1, y, z, 2.6, ('jar', 'plate', 'jar'))
    r.box(-w+.5, 2.6, 0, 1, 1.1, 2.3, 'Red')         # The fridge
    r.box(-w+1.02, 2.2, .9, .04, .05, .8, 'Steel')
    r.box(-w+1.7, 7.4, .74, 1.5, 3, .06, 'White')    # The table, with a cloth
    r.box(-w+1.7, 7.4, .5, 1.52, 3.02, .25, 'Pink')
    for i in (-1, 1):
        for j in (-1, 1):
            r.rod((-w+1.7+i*.6, 7.4+j*1.3, 0), (-w+1.7+i*.6, 7.4+j*1.3, .6), .05, 'Wood')
    for k in range(4):
        y = 6.3+k*.75
        r.rod((-w+1.5+.4*(k % 2), y, .8), (-w+1.5+.4*(k % 2), y, .83), .17, 'Blue', n=16)
    r.rod((-w+1.7, 7.4, .8), (-w+1.7, 7.4, 1.1), .09, 'Mustard')
    for y in (6.6, 8.2):
        r.chair(-w+.62, y, -90)
    r.chair(-w+1.7, 9.5, 180)
    r.chair(-w+1.7, 5.3, 0)
    r.person('person_lunch', -w+.66, 6.6, -90)
    r.person('person_reader', -w+1.7, 9.46, 180)
    r.person('person_vendor', w-1.75, 8.6, 130, 'shouts')    # Mrs. Okafor herself
    r.picture(-1, 5.4, 2, 1, .8, 'Blue')
    r.picture(-1, 7.6, 1.9, 1.4, 1.1, 'Mustard')
    r.picture(-1, 9.6, 2.2, .8, .6, 'Red')
    r.shelf(-1, 7.4, 3.7, 5, ('book', 'jar', 'plate'))
    for y in (4, 7.4, 10.8):
        for s in (-1, 1):
            r.lamp(s*3.4, y, 1.4, .42, 'Mustard')
    r.light(0, 7.5, 5.4, (1, .68, .36), 90)
    # Two walls with a wide doorway, and the corridor between them
    r.front(14.2, 1.75, .35, 5.3, 'Peach', .35)
    r.front(18.2, 1.75, .35, 5.3, 'Peach', .35)
    for s, c in ((-1, 'Blue'), (1, 'Mustard')):
        r.box(s*(w-.3), 16.2, 0, .6, 2, 2.2, 'Wood')
        for k in range(5):
            r.box(s*(w-.75), 15.5+k*.35, 1, .28, .3, 1, rng.choice(('Red', 'Teal', 'Blue', 'Cream', 'Mustard')))
        r.lamp(s*3.6, 16.2, 1.5, .32, c)
    # The bedroom: y from 18.4 to 29.5
    r.box(0, 24, 0, r.w-1, 10.5, .012, 'Wood')
    r.box(0, 24, .012, 4.6, 6.5, .02, 'Red')
    r.box(0, 24, .03, 4, 5.9, .02, 'Mustard')
    r.box(-w+1.35, 24, .1, 2.5, 3.4, .45, 'Dark wood')
    r.box(-w+1.35, 24, .5, 2.4, 3.3, .3, 'White')
    r.box(-w+1.75, 24, .55, 1.7, 3.4, .34, 'Blue')
    for i in range(3):
        for j in range(5):
            r.box(-w+1.2+i*.55, 22.7+j*.66, .88, .5, .6, .03, rng.choice(('Red', 'Mustard', 'Teal', 'Cream', 'Pink')))
    r.box(-w+.1, 24, .1, .2, 3.6, 1.6, 'Dark wood')
    for y in (23.2, 24.8):
        r.box(-w+.5, y, .8, .5, 1, .22, 'Cream')
    for y in (21.5, 26.5):
        r.box(-w+.4, y, 0, .7, .7, .65, 'Wood')
        r.rod((-w+.4, y, .65), (-w+.4, y, 1), .05, 'Brass')
        r.rod((-w+.4, y, 1), (-w+.4, y, 1.35), .26, 'Warm lamp', .15, 16)
    r.box(w-.5, 22.3, 0, 1, 3, 3, 'Dark wood')       # The wardrobe
    for y in (21.6, 23):
        r.box(w-1.02, y, .2, .04, 1.3, 2.6, 'Wood')
    r.box(w-.45, 26.6, 0, .9, 2.4, 1, 'Wood')
    r.box(w-.05, 26.6, 1.5, .08, 1.8, 1.8, 'Glass')
    r.box(w-.03, 26.6, 1.4, .06, 2, 2, 'Gilt')
    r.picture(-1, 24, 2.6, 2.2, 1.3, 'Pink')
    r.light(0, 24, 5.4, (1, .6, .34), 70)
    r.front(r.l-.25, 2.7, .5, 5.5, 'Peach', frame='Teal')
    for s in (-1, 1):  # Curtains, drawn back for you
        r.box(s*3.5, r.l-.65, .3, 1.4, .12, 5.4, 'Mustard')
        for k in range(5):
            r.rod((s*(2.95+k*.28), r.l-.72, .3), (s*(2.95+k*.28), r.l-.72, 5.7), .09, 'Mustard', n=8)
    r.rod((-4.6, r.l-.7, 5.75), (4.6, r.l-.7, 5.75), .04, 'Brass')
    return r


def tickets():
    """The old booking hall of Line 9, under the clock that stopped."""
    r = Room('tickets')
    w = r.w/2
    r.shell('Tile', 'Cream', 'Cream', 'Tile dark', 1.6, 'Tile dark', (1.6, 1.6))
    r.front(.3, 4, .2, 7.4, 'Cream', .6, 'Brass')
    r.front(r.l-.3, 4, .2, 7.4, 'Cream', .6, 'Brass')
    for s in (-1, 1):
        for y in (4, 12, 20, 28, 36):                # Columns with brass rings
            r.post(s*4.9, y, .42, 'Teal')
            for z in (.3, 1.4, 7.6):
                r.rod((s*4.9, y, z), (s*4.9, y, z+.16), .5, 'Brass', n=20)
            r.rod((s*4.9, y, 8.1), (s*4.9, y, r.h), .5, 'Cream', .95, 20)
    for y in (4, 12, 20, 28, 36):
        r.box(0, y, 8.5, r.w, .6, .5, 'Cream')
    # Ticket windows on the left
    r.box(-w+.9, 20, 0, 1.8, 30, 1.2, 'Dark wood')
    r.box(-w+1, 20, 1.2, 2, 30.3, .08, 'Brass')
    r.box(-w+.7, 20, 4.4, 1.4, 30, .5, 'Dark wood')
    for k in range(9):
        y = 6.8+k*3.3
        r.box(-w+.9, y-1.65, 1.2, 1.4, .25, 3.2, 'Dark wood')
        lit = k not in (2, 5, 6)
        r.box(-w+.35, y, 1.3, .1, 2.9, 3, 'White lamp' if lit else 'Glass')
        for i in range(9):
            r.rod((-w+1.45, y-1.3+i*.325, 1.3), (-w+1.45, y-1.3+i*.325, 3.6), .02, 'Brass', n=6)
        r.box(-w+1.45, y, 3.6, .06, 2.9, .08, 'Brass')
        r.box(-w+1.42, y, 4.48, .1, 1.5, .34, 'Green lamp' if lit else 'Red')
        if lit and k % 2 == 0:
            r.person('person_office', -w+.8, y, -90)
            r.person(rng.choice(('person_tourist', 'person_shopper', 'person_rain')), -w+2.5, y+.1, 90)
    r.box(-w+.9, 6.8+9*3.3-1.65, 1.2, 1.4, .25, 3.2, 'Dark wood')
    # Benches and the board of departures on the right
    for y in (8, 16, 24, 32):
        r.box(w-1.1, y, .42, 1, 4.4, .09, 'Wood')
        r.box(w-.62, y, .5, .1, 4.4, .8, 'Wood')
        for j in (-1.9, 0, 1.9):
            r.box(w-1.1, y+j, 0, .9, .12, .42, 'Iron')
        for j in rng.sample((-1.6, -.8, 0, .8, 1.6), 3):
            r.person(rng.choice(('person_reader', 'person_rest', 'person_listen', 'person_lunch')), w-1.0, y+j, 90)
    r.box(w-.15, 20, 3.2, .3, 20, 3.4, 'Iron')
    for i in range(7):
        for j in range(4):
            r.box(w-.33, 12.4+j*5, 3.5+i*.43, .06, 4.2, .3, 'Glass')
            long = rng.uniform(1.4, 3.6)
            r.box(w-.37, 10.5+j*5+long/2, 3.58+i*.43, .03, long, .13, 'Mustard' if i else 'Red lamp')
    # The clock hangs over the way. It stopped when Line 9 did
    r.box(0, 20, 7.55, 2.6, .7, .2, 'Brass')
    for s in (-1, 1):
        r.rod((s*1, 20, 7.6), (s*1, 20, 8.6), .05, 'Brass')
        r.rod((0, 20+s*.05, 7.4), (0, 20+s*.34, 7.4), .98, 'Brass', n=32)
        r.rod((0, 20+s*.34, 7.4), (0, 20+s*.37, 7.4), .86, 'White lamp', n=32)
        for h in range(12):
            a = h*math.pi/6
            r.box(math.sin(a)*.72, 20+s*.385, 7.4+math.cos(a)*.72-.05, .05, .02, .1, 'Iron')
        r.rod((0, 20+s*.39, 7.4), (-s*.3, 20+s*.39, 7.72), .035, 'Iron', n=6)
        r.rod((0, 20+s*.39, 7.4), (s*.62, 20+s*.39, 7.2), .025, 'Iron', n=6)
    for y in (8, 16, 24, 32):
        for s in (-1, 1):
            r.lamp(s*3.9, y, 1.5, .5, 'Teal', 'White lamp')
    for y in (10, 20, 30):
        r.light(0, y, 7, (1, .84, .6), 130)
    for x, y, f in ((3.6, 9, 200), (4.0, 26, 30), (3.7, 30.6, 160), (-3.6, 14, 0)):
        r.person(rng.choice(('person_courier', 'person_student', 'person_tourist')), x, y, f)
    return r


def canteen():
    """Two hundred people look up from the same lunch."""
    r = Room('canteen')
    w = r.w/2
    r.shell('Tile', 'Cream', 'White', 'Mint', 1.5, 'Cream', (1.4, 1.4))
    r.front(.25, 3.2, .3, 6.3, 'White', frame='Steel')
    r.front(r.l-.25, 3.2, .3, 6.3, 'White', frame='Steel')
    seats = ('person_lunch', 'person_lunch', 'person_lunch', 'person_listen', 'person_rest', 'person_reader')
    for k in range(13):                                # Tables across the room, on both sides of the way
        y = 4+k*2.75
        for s in (-1, 1):
            if s < 0 and k > 9:
                continue
            x = s*5.3
            r.box(x, y, .74, 5.4, .8, .05, 'White')
            r.box(x, y, .7, 5.3, .7, .04, 'Steel')
            for i in (-2.2, 2.2):
                r.box(x+i, y, 0, .08, .6, .7, 'Steel')
            for d in (-1, 1):
                r.box(x, y+d*.75, .42, 5.2, .34, .05, 'Mustard' if k % 2 else 'Teal')
                for i in (-2.1, 2.1):
                    r.box(x+i, y+d*.75, 0, .06, .3, .42, 'Steel')
                for i in range(5):
                    u = x+(i-2)*1.02
                    r.box(u, y+d*.2, .79, .44, .3, .02, rng.choice(('Red', 'Teal', 'Mustard', 'Blue')))
                    r.rod((u-.08, y+d*.2, .81), (u-.08, y+d*.2, .84), .1, 'White', n=10)
                    r.rod((u+.15, y+d*.24, .81), (u+.15, y+d*.24, .93), .035, 'Glass', n=8)
                    if rng.random() < .87:
                        r.person(rng.choice(seats), u, y+d*.76, 180 if d > 0 else 0)
    # The counter, at the far end on the left
    r.box(-w+2.2, 37, 0, 1, 11, 1, 'Steel')
    r.box(-w+2.2, 37, 1, 1.2, 11.2, .05, 'Steel')
    r.box(-w+2.4, 37, 1.55, .6, 11, .03, 'Glass')
    for k in range(7):
        r.box(-w+2.1, 32.5+k*1.5, 1.03, .7, 1.2, .07, rng.choice(('Mustard', 'Green', 'Red', 'Cream', 'Copper')))
    r.box(-w+2.3, 37, 2.3, .5, 11, .1, 'Warm lamp')
    r.box(-w+.1, 37, 1, .2, 11, 2.6, 'Steel')
    for k in range(4):
        r.box(-w+.24, 33.3+k*2.5, 2.9, .06, 2.1, 1.1, 'White lamp')
        r.box(-w+.28, 33.1+k*2.5, 3.5, .03, 1.3, .16, 'Red')
        r.box(-w+.28, 33.4+k*2.5, 3.15, .03, 1.5, .1, 'Iron')
        r.person('person_vendor', -w+1.1, 33.2+k*2.5, -90)
    for k in range(8):                                 # The queue
        r.person(rng.choice(('person_office', 'person_fitter', 'person_student', 'person_stroll', 'person_courier')), -w+3.5, 32.6+k*1.2, 180 if k % 3 else 90)
    for y in range(5, 42, 6):
        for s in (-1, 1):
            r.box(s*4.6, y, r.h-.12, 2.8, 1.2, .12, 'White lamp')
    for y in (8, 22, 36):
        r.light(0, y, 6.2, (1, .93, .82), 130)
    for k in range(6):
        r.picture(1, 6+k*6.3, 2.5, 3.6, 2, ('Teal', 'Red', 'Mustard', 'Blue', 'Green', 'Copper')[k])
    return r


def tiger():
    """Behind the club: steam, pans and cooks who step aside."""
    r = Room('tiger')
    w = r.w/2
    r.shell('Tile dark', 'Tile', 'Iron', 'Red', 1.2, 'Concrete', (1, 1))
    r.front(.25, 2.5, .4, 6, 'Red', frame='Iron')
    r.front(r.l-.25, 2.5, .4, 6, 'Red', frame='Iron')
    for s in (-1, 1):
        for k in range(8):                             # Strips in the doorways hang aside
            r.box(s*(2.55+k*.02), .62+k*.05, .5, .05, .2, 5.4, 'Red lamp' if k == 3 else 'Velvet')
        r.box(s*(w-.65), 14, 0, 1.3, 24, .9, 'Steel')
        r.box(s*(w-.67), 14, .9, 1.4, 24.2, .05, 'Steel')
        r.box(s*(w-.5), 14, 3, 1, 24, .7, 'Steel')
        r.box(s*(w-1.02), 14, 3.05, .03, 23.6, .1, 'Warm lamp')
        r.rod((s*(w-.5), 2, 4.2), (s*(w-.5), 26, 4.2), .45, 'Steel', n=20)
        r.rod((s*(w-1.4), 2.4, 2.75), (s*(w-1.4), 25.6, 2.75), .025, 'Iron', n=6)
        for k in range(22):                            # Pans and ladles on the rail
            y = 2.8+k*1.05
            if rng.random() < .75:
                q = rng.uniform(.16, .28)
                r.rod((s*(w-1.4), y, 2.75), (s*(w-1.4), y, 2.5), .012, 'Iron', n=5)
                r.rod((s*(w-1.4)-.03, y, 2.5-q), (s*(w-1.4)+.03, y, 2.5-q), q, rng.choice(('Copper', 'Iron', 'Steel')), n=18)
        for k in range(8):
            y = 3.6+k*3
            if k % 2 == (s > 0):                       # A wok on its fire
                r.rod((s*(w-.65), y, .95), (s*(w-.65), y, 1.08), .32, 'Flame', .2, 16)
                r.rod((s*(w-.65), y, 1.08), (s*(w-.65), y, 1.34), .2, 'Iron', .52, 22)
                r.rod((s*(w-1.1), y, 1.32), (s*(w-1.6), y, 1.5), .03, 'Wood', n=6)
            else:                                      # A tower of steamers, or something to cut
                n = rng.randint(1, 6)
                for i in range(n):
                    r.rod((s*(w-.65), y, .95+i*.2), (s*(w-.65), y, 1.13+i*.2), .36, 'Mustard' if i < n-1 else 'Wood', n=20)
                r.box(s*(w-.7), y+1.1, .95, .5, .7, .05, 'Wood')
                for i in range(4):
                    r.ball(s*(w-.6-.1*(i % 2)), y+.9+i*.13, 1.05, .07, rng.choice(('Red', 'Green', 'Cream')), n=8)
            r.person(rng.choice(('person_vendor', 'person_fitter', 'person_vendor')), s*(2.2+.5*rng.random()), y+rng.uniform(-.6, .6), -90*s, 'steps')
        for k in range(6):
            r.shelf(s, 4+k*4, 1.9, 2.2, ('jar', 'plate'))
    for k in range(7):                                 # Lanterns
        y = 3+k*3.7
        for s in (-1, 1):
            r.rod((s*2.9, y, r.h), (s*2.9, y, r.h-.5), .015, 'Iron', n=5)
            r.ball(s*2.9, y, r.h-.85, .34, 'Red lamp', .8, 16)
            r.rod((s*2.9, y, r.h-1.2), (s*2.9, y, r.h-1.1), .14, 'Gilt')
    for y in (7, 21):
        r.light(0, y, 5.6, (1, .5, .25), 90)
    return r


def ballroom():
    """Stands at thirty degrees. Everyone dances slightly downhill, and the chandelier hangs sideways."""
    r = Room('ballroom')
    w, lean = r.w/2, math.radians(31.7)
    down = Vector((0, -math.sin(lean), -math.cos(lean)))    # Where things fall in this room
    r.shell('Parquet', 'Velvet', 'Cream', 'Dark wood', 1.5)
    for i in range(14):
        for j in range(22):
            if (i+j) % 2:
                r.box(i-w+.5, j*2+1, 0, .99, 1.99, .012, 'Parquet dark')
    r.front(.3, 4.9, .2, 8.2, 'Cream', .6, 'Gilt')
    r.front(r.l-.3, 4.9, .2, 8.2, 'Cream', .6, 'Gilt')
    for s in (-1, 1):
        for k in range(7):
            y = 4+k*6
            r.box(s*(w-.2), y, 0, .5, .8, r.h, 'Cream')       # Pilasters
            r.box(s*(w-.25), y, 1.4, .6, .95, .2, 'Gilt')
            r.box(s*(w-.25), y, 8.4, .6, .95, .3, 'Gilt')
            r.ball(s*(w-.65), y, 4.2, .22, 'Warm lamp')
            r.rod((s*(w-.4), y, 3.9), (s*(w-.65), y, 4), .04, 'Gilt', n=8)
            if k < 6:                                      # Tall mirrors between them
                r.box(s*(w-.04), y+3, 1.9, .08, 3.6, 5.6, 'Gilt')
                r.box(s*(w-.08), y+3, 2.1, .08, 3.2, 5.2, 'Glass')
                r.rod((s*(w-.02), y+3, 7.4), (s*(w-.1), y+3, 7.4), 1.8, 'Gilt', n=28)
                r.rod((s*(w-.1), y+3, 7.4), (s*(w-.14), y+3, 7.4), 1.6, 'Glass', n=28)
        r.box(s*(w-.3), r.l/2, 9.3, .6, r.l, .7, 'Gilt')
    for y, size in ((11, 1), (22, 1.35), (33, 1)):       # The chandeliers hang straight down, which here is not down
        top = Vector((0, y+2.2, r.h))
        mid = top+down*1.5
        r.rod(top, mid, .04, 'Gilt')
        for ring, (rad, n, drop) in enumerate(((1.25, 14, .55), (.8, 10, .2), (.4, 6, -.1))):
            hub = mid+down*drop*size
            a, b = Vector((1, 0, 0)), down.cross(Vector((1, 0, 0)))
            pts = [hub+(a*math.cos(t)+b*math.sin(t))*rad*size for t in (i*2*math.pi/n for i in range(n))]
            for i, p in enumerate(pts):
                r.rod(p, pts[(i+1) % n], .035, 'Gilt', n=6)
                r.rod(p, mid-down*.3, .012, 'Gilt', n=5)
                r.rod(p, p-down*.22, .035, 'Crystal', .02, 6)
                r.rod(p+down*.05, p+down*.3, .03, 'Crystal', .005, 6)
        r.light(0, y+1, 8, (1, .72, .4), 170)
    # Small tables that lean with the floor, and a stage
    for k in range(6):
        for s in (-1, 1):
            y = 6+k*6.2
            r.rod((s*(w-1.4), y, 0), (s*(w-1.4), y, .74), .05, 'Gilt')
            r.rod((s*(w-1.4), y, .74), (s*(w-1.4), y, .79), .5, 'White', n=24)
            r.rod((s*(w-1.4), y, .79), (s*(w-1.4), y, .98), .07, 'Red lamp', .05)
            r.chair(s*(w-1.4), y+.85, 180, 'Gilt')
            r.chair(s*(w-1.4), y-.85, 0, 'Gilt')
            if (k+s) % 3:
                r.person('person_rest' if k % 2 else 'person_listen', s*(w-1.4), y+.85, 180)
    for k in range(7):                                     # Couples. Each pair turns round its middle
        for s in (-1, 1):
            y = 5+k*5.4+1.3*s
            r.person('person_club', s*3.9, y, rng.randrange(360), 'dances')
    return r


def arcade():
    """Under a glass roof, past forty small shops. Most gave up long ago."""
    r = Room('arcade')
    w = r.w/2
    r.shell('Tile', 'Dark wood', 'Iron', tile='Tile dark', tiles=(1.2, 1.2))
    r.front(.25, 2.7, .1, 6.2, 'Cream', frame='Brass')
    r.front(r.l-.25, 2.7, .1, 6.2, 'Cream', frame='Brass')
    for k in range(20):
        y = 2.2+(k+.5)*4.18
        for s in (-1, 1):
            x, paint = s*(w-.15), rng.choice(('Teal', 'Red', 'Mustard', 'Blue', 'Green', 'Cream', 'Pink'))
            open_ = rng.random() < .55
            for d in (-2, 2):
                r.box(s*(w-.2), y+d, 0, .4, .22, 4.6, paint)
            r.box(s*(w-.2), y, 3.5, .44, 4.1, .8, paint)
            r.box(s*(w-.44), y, 3.68, .04, rng.uniform(1.8, 3.2), .34, 'Gilt' if open_ else 'Iron')
            r.box(s*(w-.18), y, 0, .36, 3.8, .6, paint)
            door = rng.choice((-1.35, 1.35))
            if open_:
                r.box(x, y-door*.45, .62, .1, 2.6, 2.8, rng.choice(('Warm lamp', 'White lamp', 'Glass', 'Glass')))
                for i in range(7):                     # What is in the window
                    u, c = y-door*.45-1.1+i*.36, rng.choice(('Red', 'Copper', 'Blue', 'Mustard', 'White', 'Green'))
                    if i % 2:
                        r.rod((s*(w-.3), u, .62), (s*(w-.3), u, .62+rng.uniform(.2, .7)), .1, c)
                    else:
                        r.box(s*(w-.3), u, .62, .16, .26, rng.uniform(.2, .9), c)
                r.box(x, y+door, .1, .14, 1, 3, 'Glass')
                for i in range(6):                     # A striped blind over it
                    r.box(s*(w-.75), y-1.67+i*.67, 3.3, .8, .66, .05, 'White' if i % 2 else paint)
                r.rod((s*(w-.5), y, 3), (s*(w-.9), y, 3), .02, 'Iron', n=6)
                r.ball(s*(w-.95), y, 2.9, .15, 'Warm lamp', n=10)
                if k % 2:
                    r.person(rng.choice(('person_shopper', 'person_vendor', 'person_rain', 'person_reader' if False else 'person_stroll')), s*(w-.75), y+door, 90*s)
            else:                                      # Shut for good
                for i in range(11):
                    r.box(x, y, .62+i*.26, .12, 3.7, .22, 'Iron' if i % 3 else 'Steel')
            r.box(s*(w-.1), y, 4.7, .2, 3.9, 1.5, 'Cream')
            for d in (-1, 0, 1):
                r.box(s*(w-.21), y+d*1.2, 4.85, .05, .8, 1.15, 'Glass' if rng.random() < .7 else 'Warm lamp')
        # Ribs of the roof, with panes that are still there, and some that are not
        for s in (-1, 1):
            r.rod((s*(w-.1), y-2.09, 6.2), (s*1.7, y-2.09, 7.15), .07, 'Brass', n=8)
            if rng.random() < .8:
                r.box(s*(w-1), y, 7.3, 1.7, 3.9, .05, 'Frosted')
        r.rod((-1.7, y-2.09, 7.15), (1.7, y-2.09, 7.15), .07, 'Brass', n=8)
        if k % 4 == 2:
            r.lamp(0, y, .5, .4, 'Brass')
            r.light(0, y, 6.3, (1, .66, .36), 45)
    return r


def lilies():
    """A glasshouse of the rich: pools of lilies, and a path for the staff."""
    r = Room('lilies')
    w = r.w/2
    r.box(0, r.l/2, -.28, r.w+.5, r.l-.2, .28, 'Tile')
    for y in (.25, r.l-.25):
        for s in (-1, 1):
            r.box(s*5.5, y, 0, 4.3, .3, 1, 'White')
            r.box(s*3.25, y, 0, .3, .4, 6.4, 'White')
            r.box(s*(w-.1), y, 0, .3, .4, 5.6, 'White')
            r.rod((s*(w-.1), y, 5.6), (0, y, 8.2), .1, 'White', n=8)
            for k in range(2):
                r.box(s*(4.3+k*2), y, 1.05, 1.8, .06, 4.2, 'Frosted')
        r.box(0, y, 6.3, 6.8, .3, .25, 'White')
    for s in (-1, 1):
        r.box(s*w, r.l/2, 0, .3, r.l-.6, 1, 'White')
        for k in range(15):
            y = .3+k*2.96
            r.rod((s*w, y, 1), (s*w, y, 5.6), .07, 'White', n=8)
            r.rod((s*w, y, 5.6), (0, y, 8.2), .07, 'White', n=8)
            if k < 14:
                for z in (1.05, 3.35):
                    if rng.random() < .75:
                        r.box(s*w, y+1.48, z, .04, 2.75, 2.2, 'Frosted')
        for z in (3.3, 5.6):
            r.rod((s*w, .3, z), (s*w, r.l-.3, z), .06, 'White', n=8)
        r.rod((s*3.7, .3, 6.92), (s*3.7, r.l-.3, 6.92), .05, 'White', n=8)
        # A long pool on each side, with leaves, lilies and a fountain
        r.box(s*4.3, r.l/2, 0, 4.2, r.l-5, .5, 'Tile dark')
        r.box(s*4.3, r.l/2, .5, 3.8, r.l-5.4, .03, 'Water')
        for side in (-1, 1):
            r.box(s*4.3+side*2, r.l/2, .5, .24, r.l-5, .12, 'White')
        for k in range(70):
            x, y = s*4.3+rng.uniform(-1.7, 1.7), rng.uniform(3.4, r.l-3.4)
            q = rng.uniform(.25, .7)
            r.rod((x, y, .535), (x, y, .56), q, 'Leaf', n=14)
            if k % 3 == 0:
                for i in range(9):
                    a = i*.7
                    r.rod((x, y, .58), (x+math.cos(a)*.2, y+math.sin(a)*.2, .84), .06, 'Lily', .01, 6)
                r.ball(x, y, .66, .07, 'Mustard', n=8)
        for y in (12, 30):
            r.rod((s*4.3, y, .5), (s*4.3, y, 1.7), .12, 'White', .08)
            r.rod((s*4.3, y, 1.65), (s*4.3, y, 1.9), .1, 'White', .7, 24)
            r.rod((s*4.3, y, 1.86), (s*4.3, y, 1.92), .62, 'Water', n=24)
        for k in range(7):                             # Pots and hanging baskets
            y = 4+k*5.7
            r.plant(s*(w-.55), y, 0, .5)
            r.rod((s*3.4, y, 7), (s*3.4, y, 6), .012, 'Iron', n=5)
            r.ball(s*3.4, y, 5.8, .34, 'Leaf', .8, 12)
            for i in range(6):
                r.rod((s*3.4, y, 5.8), (s*3.4+math.cos(i)*.4, y+math.sin(i)*.4, 5.2), .03, 'Leaf', .01, 5)
            r.rod((s*(w-1.3), y+2.6, 0), (s*(w-1.3), y+2.6, 2.4), .05, 'Brass')
            r.ball(s*(w-1.3), y+2.6, 2.55, .2, 'Warm lamp')
    for x, y, f, who in ((1.95, 8, 90, 'person_vendor'), (-1.95, 17, -90, 'person_vendor'), (1.95, 26, 90, 'person_office'), (-1.95, 35, -90, 'person_vendor')):
        r.person(who, x, y, f)
    for y in (10, 21, 32):
        r.light(0, y, 6, (.95, .95, .8), 90)
    return r


def garden():
    """For the hedge maze of Crown Terrace: one piece of hedge, along y, and one of lawn."""
    random.seed(7)
    for name, size in (('hedge', (1.3, 4.56, 7.2)), ('lawn', (9, 9, .25))):
        r = Room.__new__(Room)
        r.name, r.mesh, r.paints, r.solid = name, bmesh.new(), [], []
        if name == 'lawn':                             # Mown in stripes, with gravel at its edge
            r.box(0, 0, -.1, 9, 9, .13, 'Gravel')
            for k in range(5):
                r.box(-3.36+k*1.68, 0, 0, 1.68, 8.4, .07, 'Lawn' if k % 2 else 'Lawn light')
        else:
            made = bmesh.ops.create_cube(r.mesh, size=1, matrix=Matrix.Translation((0, 0, size[2]/2)) @ Matrix.Diagonal((*size, 1)))
            bmesh.ops.subdivide_edges(r.mesh, edges=r.mesh.edges[:], cuts=1, use_grid_fill=True)
            for axis, parts in ((1, 16), (2, 24), (0, 4)):   # Small leaves of about thirty centimetres
                for k in range(1, parts):
                    at = -size[axis]/2+k*size[axis]/parts+(size[2]/2 if axis == 2 else 0)
                    co, no = Vector((0, 0, 0)), Vector((0, 0, 0))
                    co[axis], no[axis] = at, 1
                    bmesh.ops.bisect_plane(r.mesh, geom=r.mesh.verts[:]+r.mesh.edges[:]+r.mesh.faces[:], plane_co=co, plane_no=no)
            bmesh.ops.triangulate(r.mesh, faces=r.mesh.faces[:])
            for v in r.mesh.verts:
                edge = abs(v.co.y) > size[1]/2-.01
                v.co += Vector((random.uniform(-.1, .1), 0 if edge else random.uniform(-.09, .09), 0 if v.co.z < .01 else random.uniform(-.1, .1)))
            for f in r.mesh.faces:
                r._paint([f], random.choices(('Hedge', 'Hedge light', 'Hedge dark'), (5, 2, 3))[0])
        r.mesh.normal_update()
        data = bpy.data.meshes.new(name)
        r.mesh.to_mesh(data)
        r.mesh.free()
        for p in r.paints:
            data.materials.append(material(p))
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(name, data))


def main():
    only = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    bpy.ops.wm.read_factory_settings(use_empty=True)
    people = {}
    for name in ROOMS:
        if only and name not in only:
            continue
        room = globals()[name]()
        people[name] = {'size': ROOMS[name], 'people': room.people, 'lights': room.lights, 'solid': room.solid}
        it = room.finish()
        print(name, len(it.data.polygons), 'faces', len(room.people), 'people')
    if not only:
        (HERE/'people.json').write_text('{\n'+',\n'.join(f'"{k}":{json.dumps(v, separators=(",", ":"))}' for k, v in people.items())+'\n}\n')
        garden()
        bpy.ops.export_scene.gltf(filepath=str(HERE/'rooms.glb'), export_apply=True, export_yup=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'rooms.blend'), compress=True)


if __name__ == '__main__':
    main()
