"""Draws effects of the original Metin2 client from their .mse scripts, with the client's own rules.

The pictures are the reference the imported Unreal effects are compared with.
usage: reference.py <list.txt> <out dir>   (list: path below the dump|distance|height|time,time,...)
"""
import math, os, random, struct, sys
import numpy as np
from PIL import Image

DUMP = os.environ.get('MT2_CLIENT_DUMP', 'D:/Giochi/Metin2/Development/Dumps/my_dump')
SIZE, FOV, BACK, DT = 220, 60.0, 0.3, 1 / 60


def split(line):
    out, i = [], 0
    while i < len(line):
        c = line[i]
        if c.isspace(): i += 1; continue
        if c == '#': break
        if c == '"':
            j = line.find('"', i + 1); j = len(line) if j < 0 else j
            out.append(line[i + 1:j]); i = j + 1
        else:
            j = i
            while j < len(line) and not line[j].isspace(): j += 1
            out.append(line[i:j]); i = j
    return out


def script(path):
    lines = iter(open(path, encoding='cp949', errors='ignore').read().splitlines())
    def group():
        node = {'groups': []}
        for line in lines:
            w = split(line)
            if not w or w[0] == '{': continue
            if w[0] == '}': break
            k = w[0].lower()
            if k == 'group': node['groups'].append((w[1].lower(), group()))
            elif k == 'list':
                items = []
                for sub in lines:
                    s = split(sub)
                    if s and s[0] == '}': break
                    if s and s[0] != '{': items += s
                node[w[1].lower()] = items
            else: node[k] = w[1:]
        return node
    return group()


def num(n, k, d=0.0): return float(n[k][0]) if n.get(k) else d
def vec(n, k): return np.array([float(x) for x in n[k][:3]]) if n.get(k) else np.zeros(3)
def curve(n, k): v = n.get(k) or []; return [(float(v[i]), float(v[i + 1])) for i in range(0, len(v) - 1, 2)]


def at(c, t, d=0.0):
    if not c: return d
    if t <= c[0][0]: return c[0][1]
    for a, b in zip(c, c[1:]):
        if t < b[0]: return a[1] + (b[1] - a[1]) * (t - a[0]) / (b[0] - a[0])
    return c[-1][1]


def path_of(n):
    v, i, out = n.get('timeeventposition') or [], 0, []
    while i + 4 < len(v):
        bez = 'BEZIER' in v[i + 1].upper()
        p = np.array([float(x) for x in v[i + 2:i + 5]]); c = np.zeros(3); t = float(v[i]); i += 5
        if bez: c = np.array([float(x) for x in v[i:i + 3]]); i += 3
        out.append((t, p, c, bez))
    return out


def place(p, t):
    if not p: return np.zeros(3)
    if t <= p[0][0]: return p[0][1]
    for a, b in zip(p, p[1:]):
        if t < b[0]:
            u = (t - a[0]) / (b[0] - a[0])
            if a[3]: return a[1] * (1 - u) ** 2 + (a[1] + a[2]) * 2 * u * (1 - u) + b[1] * u * u
            return a[1] + (b[1] - a[1]) * u
    return p[-1][1]


INDEX = {}
def texture(name, folder):
    if not INDEX:
        for d, _, fs in os.walk(DUMP + '/ymir work'):
            for f in fs:
                if f.lower().endswith(('.dds', '.tga', '.jpg', '.bmp', '.png', '.ifl', '.mde')): INDEX.setdefault(f.lower(), []).append(d.replace('\\', '/') + '/' + f)
    name = name.replace('\\', '/'); low = name.lower()
    k = low.find('ymir work/')
    full = DUMP + '/' + name[k:] if k >= 0 else folder + '/' + name
    if not os.path.exists(full): full = INDEX.get(os.path.basename(low), [None])[0]
    return full


PICTURES = {}
def picture(path):
    if path not in PICTURES:
        t = np.asarray(Image.open(path).convert('RGBA'), dtype=np.float32) / 255; levels = [t]
        while min(t.shape[:2]) >= 2:
            t = (t[::2, ::2][:t.shape[0] // 2, :t.shape[1] // 2] + t[1::2, ::2][:, :t.shape[1] // 2] + t[::2, 1::2][:t.shape[0] // 2] + t[1::2, 1::2]) / 4; levels.append(t)
        PICTURES[path] = levels
    return PICTURES[path]


def norm(v): l = np.linalg.norm(v); return v / l if l > 1e-9 else v * 0


class Camera:
    def __init__(s, eye, target):
        s.eye = np.array(eye, float); s.view = norm(np.array(target, float) - s.eye)
        s.right = norm(np.cross(s.view, [0, 0, 1])); s.up = np.cross(s.right, s.view)
        s.f = (SIZE / 2) / math.tan(math.radians(FOV / 2))
    def project(s, p):
        d = p - s.eye; z = d @ s.view
        return np.stack([SIZE / 2 + s.f * (d @ s.right) / z, SIZE / 2 - s.f * (d @ s.up) / z, z], -1)


def mix(img, ys, xs, uv, tex, factor, op, src, dst):
    h, w = tex.shape[:2]
    u, v = uv[:, 0] * w - .5, uv[:, 1] * h - .5
    x0, y0 = np.floor(u).astype(int), np.floor(v).astype(int); fx, fy = (u - x0)[:, None], (v - y0)[:, None]
    T = lambda y, x: tex[y % h, x % w]
    t = (T(y0, x0) * (1 - fx) + T(y0, x0 + 1) * fx) * (1 - fy) + (T(y0 + 1, x0) * (1 - fx) + T(y0 + 1, x0 + 1) * fx) * fy
    c, f = t[:, :3], factor[:3]
    c = {2: c * 0 + f, 3: c, 4: c * f, 5: c * f * 2, 6: c * f * 4, 7: c + f, 8: c + f - .5}.get(op, c * f).clip(0, 1)
    a = (t[:, 3:] * factor[3]).clip(0, 1); D = img[ys, xs]
    if src == 12: dst = 6
    W = lambda k: {1: 0, 2: 1, 3: c, 4: 1 - c, 5: a, 6: 1 - a, 7: 1, 8: 0, 9: D, 10: 1 - D, 12: a}[k]
    img[ys, xs] = (c * W(src) + D * W(dst)).clip(0, 1)


def triangle(img, cam, P, UV, *rest):
    S = cam.project(P)
    if (S[:, 2] < 5).any(): return
    x0, y0 = np.floor(S[:, :2].min(0)).astype(int).clip(0, SIZE); x1, y1 = (np.ceil(S[:, :2].max(0)).astype(int) + 1).clip(0, SIZE)
    if x1 <= x0 or y1 <= y0: return
    ys, xs = np.mgrid[y0:y1, x0:x1]; ys, xs = ys.ravel(), xs.ravel(); px, py = xs + .5, ys + .5
    (ax, ay, _), (bx, by, _), (cx, cy, _) = S
    det = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
    if abs(det) < 1e-6: return
    l0 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / det; l1 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / det; l2 = 1 - l0 - l1
    e = 1e-9 if det > 0 else 0
    m = (l0 >= -e) & (l1 >= -e) & (l2 > e if det > 0 else l2 >= 0)
    if not m.any(): return
    L = np.stack([l0, l1, l2], -1)[m] / S[:, 2]; L /= L.sum(1, keepdims=True)
    uv = L @ UV; tex, *rest = rest
    if len(xs) and isinstance(tex, list):  # the smaller pictures the graphics card picks for small triangles
        (a, b, c), h = UV, tex[0].shape; texels = abs((b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])) * h[0] * h[1] / abs(det)
        tex = tex[min(len(tex) - 1, max(0, int(math.log2(max(texels, 1)) / 2 + .5)))]
    mix(img, ys[m], xs[m], uv, tex, *rest)


class Particles:
    def __init__(s, g, folder, rng):
        s.r = rng; s.start = num(g, 'starttime'); s.path = path_of(g); d = dict(g['groups']); s.e, s.p = d['emitterproperty'], d['particleproperty']
        s.tex = [picture(t) for t in (texture(n, folder) for n in s.p.get('texturefiles', [])) if t]
        s.t, s.left, s.res, s.live, s.on = 0.0, int(num(s.e, 'loopcount')), 0.0, [], s.start <= 0
        s.c = {k: curve(s.e, 'timeevent' + k) for k in ('emittingsize', 'emittingangularvelocity', 'emittingdirectionx', 'emittingdirectiony', 'emittingdirectionz', 'emittingvelocity', 'emissioncountpersecond', 'lifetime', 'sizex', 'sizey')}
        s.c.update({k: curve(s.p, 'timeevent' + k) for k in ('gravity', 'airresistance', 'scalex', 'scaley', 'colorred', 'colorgreen', 'colorblue', 'alpha', 'rotation')})
    def step(s):
        if not s.on:
            s.start -= DT; s.on = s.start <= 0; return
        s.t += DT; cyc = num(s.e, 'cyclelength', .05); make = True
        if s.t >= cyc:
            s.left -= 1
            if num(s.e, 'cycleloopenable') and s.left != 0: s.left = max(s.left, 0); s.t -= cyc
            else: s.left = 1; make = False
        ang = math.radians(at(s.c['emittingangularvelocity'], s.t)); keep = []
        for q in s.live:
            q['age'] += DT
            if q['age'] > q['life']: continue
            k = q['age'] / q['life']
            if num(s.p, 'rotationtype') == 1: q['spin'] = at(s.c['rotation'], k)
            q['rot'] += q['spin'] * DT
            n = len(s.tex); delay = num(s.p, 'texanidelay')
            if n > 1 and delay > 1e-6 and q['ani']:
                q['ft'] -= DT
                if q['ft'] < 0 and q['ani'] == 3: q['frame'] = s.r.randrange(n)
                while q['ft'] < 0:
                    q['ft'] += delay
                    if q['ani'] in (1, 2): q['frame'] = (q['frame'] + (1 if q['ani'] == 1 else -1)) % n
            q['v'][2] -= at(s.c['gravity'], k) * DT; q['v'] *= 1 - at(s.c['airresistance'], k)
            q['last'] = q['pos'].copy(); q['pos'] = q['pos'] + q['v'] * DT
            if ang:
                a = q['pos'] - q['home']; c, z = math.cos(ang), math.sin(ang)
                q['pos'] = q['home'] + np.array([c * a[0] + z * a[1], -z * a[0] + c * a[1], a[2]])
            keep.append(q)
        s.live = keep
        if make: s.create()
    def create(s):
        R = s.r.uniform; e = s.e; t = s.t
        x = at(s.c['emissioncountpersecond'], t) * DT + s.res; n = int(x); s.res = x - n; n = min(n, int(num(e, 'maxemissioncount')) - len(s.live))
        life = at(s.c['lifetime'], t)
        if n <= 0 or life == 0: return
        shape, adv, size, rad = int(num(e, 'emittershape')), int(num(e, 'emitteradvancedtype')), at(s.c['emittingsize'], t), num(e, 'emittingradius')
        for _ in range(n):
            o = np.zeros(3)
            if shape == 2: b = vec(e, 'emittingsize'); o = np.array([R(-b[i] / 2, b[i] / 2) + size for i in range(3)])
            elif shape in (1, 3):
                o = norm(np.array([R(-1, 1), R(-1, 1), R(-1, 1) if shape == 3 else 0])) * ((rad if num(e, 'emitteremitfromedgeflag') else R(0, rad)) + size)
            home = place(s.path, t); v = np.zeros(3)
            if adv == 2: v = norm(o) * -100
            elif adv == 1: v = np.array([R(-100, 100) for _ in range(3)]) if shape == 0 else norm(o) * 100
            v = v + [at(s.c['emittingdirection' + k], t) for k in 'xyz']; b = vec(e, 'emittingdirection')
            for i in range(3):
                if b[i] > 0: v[i] += R(-b[i] / 2, b[i] / 2) * 1000
            v = v * at(s.c['emittingvelocity'], t); rt, sp = int(num(s.p, 'rotationtype')), num(s.p, 'rotationspeed')
            ani, fr, cnt = int(num(s.p, 'texanitype')), 0, len(s.tex)
            if cnt > 1:
                if ani == 4: ani = s.r.choice((1, 2)); fr = 0 if ani == 1 else cnt - 1
                if num(s.p, 'texanirandomstartframeenable'): fr = s.r.randrange(cnt)
            s.live.append(dict(age=0.0, life=life, pos=home + o, last=home + o - v * DT, home=home, v=v, half=(at(s.c['sizex'], t), at(s.c['sizey'], t)),
                rot=R(num(s.p, 'rotationrandomstartingbegin'), num(s.p, 'rotationrandomstartingend')), spin={2: sp, 3: -sp, 4: sp * s.r.choice((1, -1))}.get(rt, 0.0), ani=ani, frame=fr, ft=num(s.p, 'texanidelay')))
    def draw(s, img, cam):
        bb = int(num(s.p, 'billboardtype')); Z = np.array([0, 0, 1.0])
        for q in s.live:
            if not s.tex: break
            k = q['age'] / q['life']; r = math.radians(q['rot']); c, z = math.cos(r), math.sin(r)
            if num(s.p, 'stretchenable'):
                up = q['pos'] - q['last']; l = np.linalg.norm(up); up = Z if l == 0 else up * (1 + math.log(1 + l)) / l; cross = norm(np.cross(up, cam.view))
            elif bb == 3: up, cross = np.array([c, -z, 0]), np.array([z, c, 0])
            elif bb in (2, 4, 5):
                up = Z; cross = norm(np.cross(up, [cam.view[0], cam.view[1], 0]))
                if q['rot']: up, cross = up * -z - cross * c, cross * -z + up * c
            else: up = cam.right * c - cam.up * z; cross = cam.up * c + cam.right * z
            f = np.array([at(s.c[x], k) for x in ('colorred', 'colorgreen', 'colorblue', 'alpha')]).clip(0, 1)
            for turn in {4: (-30, 30), 5: (0, -60, 60)}.get(bb, (0,)):
                tr = math.radians(turn); M = np.array([[math.cos(tr), -math.sin(tr), 0], [math.sin(tr), math.cos(tr), 0], [0, 0, 1]])
                U = M @ up * q['half'][1] * at(s.c['scaley'], k); W = M @ cross * q['half'][0] * at(s.c['scalex'], k); p = q['pos']
                V = np.array([p - U - W, p - U + W, p + U - W, p + U + W]); T = np.array([[0, 1], [0, 0], [1, 1], [1, 0.0]])
                for t in ([0, 1, 2], [2, 1, 3]): triangle(img, cam, V[t], T[t], s.tex[q['frame']], f, int(num(s.p, 'coloroperationtype', 4)), int(num(s.p, 'srcblendtype', 5)), int(num(s.p, 'destblendtype', 2)))


class Counter:
    def __init__(s, n, delay, loop, count): s.n, s.d, s.loop, s.left, s.f, s.rest, s.on = n, delay, loop, count, 0, delay, True
    def step(s):
        s.rest -= DT
        for _ in range(20):
            if s.rest >= 0: return
            s.rest += s.d; s.f += 1
            if s.f >= s.n:
                s.f = 0; s.left -= 1
                if s.loop and s.left != 0: s.left = max(s.left, 0)
                else: s.on = False; return


def mesh_file(path):
    b = open(path, 'rb').read(); new = b[:10] == b'MDEData002'; o = 11; g, n = struct.unpack_from('<ii', b, o); o += 8; out = []
    for _ in range(g):
        o += 32; t = b[o:o + 128].split(b'\0')[0].decode('cp949', 'ignore'); o += 128; fr = []
        if not new: V, I, T = struct.unpack_from('<III', b, o); o += 12
        for _ in range(n):
            if new: vis, V, I, T = struct.unpack_from('<fIII', b, o + 1); o += 17
            else: vis, = struct.unpack_from('<f', b, o); o += 4
            v = np.frombuffer(b, '<f4', V * 3, o).reshape(-1, 3); o += 12 * V; i = np.frombuffer(b, '<i4', I, o); o += 4 * I
            uv = np.frombuffer(b, '<f4', T * 2, o).reshape(-1, 2) * [1, -1]; o += 8 * T; j = np.frombuffer(b, '<i4', I, o); o += 4 * I
            fr.append((vis, v, i, uv, j))
        out.append((t, fr))
    return out


class Mesh:
    def __init__(s, g, folder):
        s.g, s.start, s.path, s.t, s.objs = g, num(g, 'starttime'), path_of(g), 0.0, []; s.on = s.start <= 0
        f = texture(g['meshfilename'][0], folder)
        if not f: return
        for (t, fr), (_, el) in zip(mesh_file(f), g['groups']):
            names = [t]
            if t.lower().endswith('.ifl'): names = [os.path.dirname(t) + '/' + x.strip() for x in open(texture(t, folder), errors='ignore') if x.strip()]
            s.objs.append((fr, el, [picture(p) for p in (texture(x, folder) for x in names) if p], Counter(max(len(names), 1), num(el, 'textureanimationframedelay'), num(el, 'textureanimationloopenable'), 0)))
        if s.objs: s.m = Counter(len(s.objs[0][0]), num(g, 'meshanimationframedelay', .02), num(g, 'meshanimationloopenable'), int(num(g, 'meshanimationloopcount')))
    def step(s):
        if not s.on: s.start -= DT; s.on = s.start <= 0; return
        if not s.objs or not s.m.on: return
        s.t += DT; s.m.step()
        for fr, el, tex, c in s.objs:
            if s.m.f >= num(el, 'textureanimationstartframe') and c.on: c.step()
    def draw(s, img, cam):
        if not s.on or not s.objs or not s.m.on: return
        for fr, el, tex, c in s.objs:
            if not tex or not c.on or s.m.f < num(el, 'textureanimationstartframe'): continue
            vis, v, i, uv, j = fr[s.m.f]; M = np.eye(3); bb = int(num(el, 'billboardtype')); here = place(s.path, s.t)
            if bb == 1: a, z = math.cos(90), math.sin(90); M = np.array([[1, 0, 0], [0, a, z], [0, -z, a]]) @ np.array([cam.right, cam.up, -cam.view])
            elif bb == 2: M = np.array([[cam.right[0], cam.right[1], 0], [cam.up[0], cam.up[1], 0], [0, 0, 1]])
            elif bb == 3:
                d = here - place(s.path, s.t - DT)
                if d @ d > .001:
                    d = norm(d); fm = np.array([0, -1.0, 0]); ax = np.cross(fm, d); w = 1 + fm @ d; K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]])
                    M = (np.eye(3) + K + K @ K / max(w, 1e-6)).T
            P = v @ M + here; col = [float(x) for x in el.get('colorfactor', ['1'] * 4)[:3]] + [min(1, max(0, at(curve(el, 'timeeventalpha'), s.t, 1.0) * vis))]
            on = num(el, 'blendingenable')
            for k in range(0, len(i) - 2, 3):
                triangle(img, cam, P[i[k:k + 3]], uv[j[k:k + 3]], tex[min(c.f, len(tex) - 1)], np.array(col), int(num(el, 'coloroperationtype', 4)), int(num(el, 'blendingsrctype', 5)) if on else 2, int(num(el, 'blendingdesttype', 6)) if on else 1)


def render(path, dist, height, times, seed=7):
    folder = DUMP + '/' + os.path.dirname(path); root = script(DUMP + '/' + path); rng = random.Random(seed)
    parts = [Particles(g, folder, rng) for n, g in root['groups'] if n == 'particle']; parts += [Mesh(g, folder) for n, g in root['groups'] if n == 'mesh']
    cam = Camera((0, -dist, height + dist * .35), (0, 0, height)); out, t = [], 0.0
    for want in times:
        while t < want - 1e-6:
            t += DT
            for p in parts: p.step()
        img = np.full((SIZE, SIZE, 3), BACK, np.float32)
        for p in parts: p.draw(img, cam)
        out.append((img * 255).astype(np.uint8))
    return np.concatenate(out, 1)


if __name__ == '__main__':
    os.makedirs(sys.argv[2], exist_ok=True)
    for line in open(sys.argv[1], encoding='utf-8'):
        if not line.strip(): continue
        p, d, h, ts = line.strip().split('|')
        try: Image.fromarray(render(p, float(d), float(h), [float(x) for x in ts.split(',')])).save(f"{sys.argv[2]}/{os.path.basename(p)[:-4]}.png")
        except Exception as e: print(p, repr(e))
