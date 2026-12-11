"""
Split a single-material GLB prop into two material slots (body + crystal).

    python split_prop_slots.py <in.glb> <out.glb> <preview.png> [threshold]

Classifies triangles by texture luminance (dark = body, bright = crystal),
cleans the boundary, and writes a 2-primitive GLB with materials
['pbr_material', 'crystal'].

Threshold defaults to Otsu over the per-triangle luminance. Pass a number to
override. ALWAYS look at the preview before reimporting into Unreal.

See notes_future/crystal-slot-split-and-theme-tint.md for the full method.
Needs: numpy, pillow, scipy, matplotlib.
"""
import json, struct, sys, io
import numpy as np
from PIL import Image

SMALL_ISLAND = 5000      # triangles; islands under this get folded into their surroundings
SMOOTH_ITERS = 12

def _chunks(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'glTF', 'not a GLB'
    off, out = 12, []
    while off < len(d):
        ln, typ = struct.unpack('<I4s', d[off:off + 8])
        out.append((typ, d[off + 8:off + 8 + ln])); off += 8 + ln
    J = json.loads([c for t, c in out if t == b'JSON'][0])
    BIN = bytearray([c for t, c in out if t.startswith(b'BIN')][0])
    return J, BIN

def _acc(J, BIN, i):
    CT = {5120:'i1',5121:'u1',5122:'i2',5123:'u2',5125:'u4',5126:'f4'}
    NC = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
    a = J['accessors'][i]; bv = J['bufferViews'][a['bufferView']]
    o = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    n = a['count'] * NC[a['type']]
    arr = np.frombuffer(bytes(BIN), dtype=np.dtype('<' + CT[a['componentType']]), count=n, offset=o)
    return arr.reshape(a['count'], NC[a['type']]) if NC[a['type']] > 1 else arr

def _otsu(v, bins=256):
    hist, edges = np.histogram(v, bins=bins, range=(0, 255))
    p = hist / max(hist.sum(), 1)
    w0 = np.cumsum(p); w1 = 1 - w0
    mids = (edges[:-1] + edges[1:]) / 2
    m0 = np.cumsum(p * mids) / np.maximum(w0, 1e-12)
    m1 = (np.cumsum((p * mids)[::-1])[::-1]) / np.maximum(w1, 1e-12)
    var = w0 * w1 * (m0 - m1) ** 2
    return float(mids[np.nanargmax(var)])

def main(src, outglb, outpng, thresh=None):
    J, BIN = _chunks(src)
    p = J['meshes'][0]['primitives'][0]
    POS = _acc(J, BIN, p['attributes']['POSITION']).astype(np.float64)
    UV  = _acc(J, BIN, p['attributes']['TEXCOORD_0']).astype(np.float64)
    tris = _acc(J, BIN, p['indices']).astype(np.int64).reshape(-1, 3)
    NT = len(tris)

    im = J['images'][0]; bv = J['bufferViews'][im['bufferView']]; o = bv.get('byteOffset', 0)
    T = np.asarray(Image.open(io.BytesIO(bytes(BIN[o:o + bv['byteLength']]))).convert('RGB')).astype(np.float64)
    H, W, _ = T.shape
    W_L = np.array([0.2126, 0.7152, 0.0722])
    samples = []
    for k in range(3):
        uv = UV[tris[:, k]]
        px = np.clip((uv[:, 0] % 1.0 * W).astype(int), 0, W - 1)
        py = np.clip((uv[:, 1] % 1.0 * H).astype(int), 0, H - 1)
        samples.append(T[py, px] @ W_L)
    uvc = UV[tris].mean(1)
    px = np.clip((uvc[:, 0] % 1.0 * W).astype(int), 0, W - 1)
    py = np.clip((uvc[:, 1] % 1.0 * H).astype(int), 0, H - 1)
    samples.append(T[py, px] @ W_L)
    lum = np.median(np.stack(samples), axis=0)

    t = _otsu(lum) if thresh is None else float(thresh)
    lab = (lum > t).astype(np.int8)
    print(f'threshold {t:.1f} -> crystal {int(lab.sum())} / {NT}')

    # triangle adjacency over welded edges
    _, inv = np.unique(np.round(POS, 5), axis=0, return_inverse=True)
    wt = inv[tris]
    e = np.sort(np.concatenate([wt[:, [0,1]], wt[:, [1,2]], wt[:, [2,0]]], 0), axis=1)
    tid = np.tile(np.arange(NT), 3)
    k = np.lexsort((e[:, 1], e[:, 0])); e, tid = e[k], tid[k]
    same = np.all(e[1:] == e[:-1], axis=1)
    na = np.concatenate([tid[:-1][same], tid[1:][same]])
    nb = np.concatenate([tid[1:][same], tid[:-1][same]])

    for _ in range(SMOOTH_ITERS):
        s = np.bincount(na, weights=lab[nb], minlength=NT)
        c = np.bincount(na, minlength=NT)
        new = np.where(c > 0, (s / np.maximum(c, 1) > 0.5).astype(np.int8), lab)
        if (new == lab).all():
            break
        lab = new

    # single-pass island fold; iterating this oscillates
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    m = lab[na] == lab[nb]
    comp = connected_components(coo_matrix((np.ones(m.sum()), (na[m], nb[m])), shape=(NT, NT)),
                                directed=False)[1]
    cs, cnt = np.unique(comp, return_counts=True)
    small = np.isin(comp, cs[cnt < SMALL_ISLAND])
    lab[small] = 1 - lab[small]
    print(f'folded {int(small.sum())} tris in {int((cnt < SMALL_ISLAND).sum())} islands')
    print(f'final: body {int(NT - lab.sum())}  crystal {int(lab.sum())}')

    import matplotlib; matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.collections import PolyCollection
    fig, axes = plt.subplots(1, 2, figsize=(11, 7), facecolor='white')
    for ax, ij, title in [(axes[0], (0, 1), 'Front (X / Y-up)'), (axes[1], (2, 1), 'Side (Z / Y-up)')]:
        V = POS[tris][:, :, ij]
        order = np.argsort(POS[tris][:, :, 2 if ij[0] == 0 else 0].mean(1))
        ax.add_collection(PolyCollection(V[order],
                          facecolors=np.where(lab[order] == 1, '#d94fd9', '#55565a'), edgecolors='none'))
        ax.autoscale_view(); ax.set_aspect('equal'); ax.set_xticks([]); ax.set_yticks([])
        ax.set_title(title + '\nmagenta = crystal, grey = body', fontsize=10)
    plt.tight_layout(); plt.savefig(outpng, dpi=110)
    print('preview ->', outpng)

    def add_idx(sel):
        arr = tris[sel].ravel().astype(np.uint32)
        while len(BIN) % 4: BIN.append(0)
        off = len(BIN); BIN.extend(arr.tobytes())
        J['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':arr.nbytes,'target':34963})
        J['accessors'].append({'bufferView':len(J['bufferViews'])-1,'componentType':5125,
                               'count':int(arr.size),'type':'SCALAR',
                               'max':[int(arr.max())],'min':[int(arr.min())]})
        return len(J['accessors']) - 1

    a_body = add_idx(np.where(lab == 0)[0]); a_cry = add_idx(np.where(lab == 1)[0])
    cry = json.loads(json.dumps(J['materials'][0])); cry['name'] = 'crystal'
    J['materials'].append(cry)
    J['meshes'][0]['primitives'] = [
        {'attributes': p['attributes'], 'indices': a_body, 'material': 0, 'mode': 4},
        {'attributes': p['attributes'], 'indices': a_cry,  'material': 1, 'mode': 4}]
    J['buffers'][0]['byteLength'] = len(BIN)
    jb = json.dumps(J, separators=(',', ':')).encode(); jb += b' ' * ((4 - len(jb) % 4) % 4)
    while len(BIN) % 4: BIN.append(0)
    open(outglb, 'wb').write(b'glTF' + struct.pack('<II', 2, 12+8+len(jb)+8+len(BIN)) +
                             struct.pack('<I', len(jb)) + b'JSON' + jb +
                             struct.pack('<I', len(BIN)) + b'BIN\x00' + bytes(BIN))
    print('wrote', outglb)

if __name__ == '__main__':
    main(*sys.argv[1:5])
