"""The shapes of the lines on the map, for check_map.py and roads.py."""
import math
pos = lambda p: (p['x'], p['y'], p['floor'] * 3.5)
def spiral(a, b, length, towards_deg, straight_m, turns, left):
    """Out along a straight, round and round, and back along another, climbing evenly. The length sets how wide it is.
    The game does the same in CabRouteNetwork.cpp."""
    flat, side, out = math.sqrt(length ** 2 - (b[2] - a[2]) ** 2), 1 if left else -1, math.radians(towards_deg)
    r = 80
    for _ in range(60): r = (flat - 2 * straight_m) / (2 * math.pi * turns + math.pi + 2 * math.atan(r / straight_m))
    whole = 2 * math.pi * turns + math.pi + 2 * math.atan(r / straight_m)
    n = max(1, math.ceil(whole / math.radians(3.5)))
    x, y = a[0] + straight_m * math.cos(out) - side * r * math.sin(out), a[1] + straight_m * math.sin(out) + side * r * math.cos(out)
    way = lambda i: out + side * whole * i / n
    bends = [(x + side * r * math.sin(way(i)), y - side * r * math.cos(way(i)), a[2] + (b[2] - a[2]) * (straight_m + r * whole * i / n) / flat) for i in range(n + 1)]
    return [a] + bends + [b]
def path_of(net):
    """A function that gives every bend of a line, from end to end."""
    at = {p['id']: pos(p) for p in net['points']}
    def path(e):
        if 'spiral' in e: return spiral(at[e['from']], at[e['to']], e['length_m'], **e['spiral'])
        return [at[e['from']]] + [pos(v) for v in e.get('via', [])] + [at[e['to']]]
    return path
