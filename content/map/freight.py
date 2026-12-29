"""Where giants are at any time, on level loops and through locks. For check_map.py. The game does the same in CabTrafficActors.cpp."""
import math
FLOOR = 3.5
class Way:
    """A closed loop of bends. At a lock a ship stops, waits, rises or sinks straight, waits, and flies on."""
    def __init__(self, w, G):
        self.speed, L = G['speed_kmh'] / 3.6, G['locks']
        self.slow, self.wait, self.rise = L['slow_ms2'], L['wait_s'], L['rise_s']
        B = [(b['x'], b['y']) for b in w['bends']]; self.flat = B + B[:1]
        self.along = [0]
        for a, b in zip(self.flat, self.flat[1:]): self.along.append(self.along[-1] + math.dist(a, b))
        self.length = self.along[-1]; z = w['floor'] * FLOOR; self.locks = []
        for l in w.get('locks', []):
            i = l['after_bend'] - 1; self.locks.append((self.along[i] + math.dist(self.flat[i], (l['x'], l['y'])), z, l['to_floor'] * FLOOR)); z = l['to_floor'] * FLOOR
        self.z = w['floor'] * FLOOR; self.closes = abs(z - self.z) < .01
        n = len(self.locks)
        self.legs = [(self.locks[k][0], (self.locks[(k + 1) % n][0] - self.locks[k][0] - 1e-9) % self.length) for k in range(n)]
        self.lost = self.speed / self.slow if n else 0
        self.period = self.length / self.speed + n * (self.lost + 2 * self.wait + self.rise)
    def on(self, s):
        s %= self.length
        for a, b, m, n in zip(self.flat, self.flat[1:], self.along, self.along[1:]):
            if s <= n: return tuple(i + (j - i) * (s - m) / (n - m) for i, j in zip(a, b))
    def at(self, t):
        """The place after so many seconds, and the lock it is in or None."""
        t %= self.period
        if not self.locks: return (*self.on(t * self.speed), self.z), None
        for k, (s, z0, z1) in enumerate(self.locks):
            if t < 2 * self.wait + self.rise:
                u = max(0, min(1, (t - self.wait) / self.rise)); return (*self.on(s), z0 + (z1 - z0) * u * u * (3 - 2 * u)), k
            t -= 2 * self.wait + self.rise; far = self.legs[k][1]; whole = far / self.speed + self.lost
            if t < whole:
                up = self.speed / self.slow
                d = self.slow * t * t / 2 if t < up else far - self.slow * (whole - t) ** 2 / 2 if whole - t < up else self.speed * (t - up / 2)
                return (*self.on(s + d), z1), None
            t -= whole
