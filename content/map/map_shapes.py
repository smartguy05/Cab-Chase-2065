"""The shapes of the lines on the map, for check_map.py and roads.py."""
import math
pos = lambda p: (p['x'], p['y'], p['floor'] * 3.5)
def column(a, b, towards_deg, out_m, turn_m, speed_kmh=0):
    """Level out to the column, straight up or down, and level back to the other point right above or below.
    Both corners are rounded. The game does the same in CabRouteNetwork.cpp."""
    c, s, up = math.cos(math.radians(towards_deg)), math.sin(math.radians(towards_deg)), 1 if b[2] > a[2] else -1
    at = lambda far, z: (a[0] + c * far, a[1] + s * far, z)
    steps = [math.radians(90) * i / 26 for i in range(27)]
    into = [at(out_m - turn_m * (1 - math.sin(t)), a[2] + up * turn_m * (1 - math.cos(t))) for t in steps]
    back = [at(out_m - turn_m * (1 - math.cos(t)), b[2] - up * turn_m * (1 - math.sin(t))) for t in steps]
    return [a] + into + back + [b]
def path_of(net):
    """A function that gives every bend of a line, from end to end."""
    at = {p['id']: pos(p) for p in net['points']}
    def path(e):
        if 'column' in e: return column(at[e['from']], at[e['to']], **e['column'])
        return [at[e['from']]] + [pos(v) for v in e.get('via', [])] + [at[e['to']]]
    return path
