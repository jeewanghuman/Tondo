#!/usr/bin/env python3
"""Export the 3.4C gauge case's print files from its OpenSCAD source.

usage: tools/case_3mf.py [-D name=value ...] [--out DIR] [--only FILE ...]

Runs OpenSCAD on hardware/3d-prints/esp32-p4-3.4c-shell.scad for every part
and piece, then packs the meshes into the .3mf files in hardware/3d-prints/
(or DIR). -D passes a setting through, the same as OpenSCAD's own, e.g.

    tools/case_3mf.py -D 'logo="logo.svg"' --out ~/my-case

builds the case with your logo on the crown (a relative path is read beside
the .scad). The multi-colour files hold each part as ONE object made of its
pieces (3MF core <components>, shared coordinates), so a slicer loads it as
an object with parts and each part takes its own filament.

Needs `openscad` on the PATH (2021.01 or later). The parts render in
parallel; the stem takes a minute or two.
"""
import argparse, concurrent.futures, os, re, subprocess, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PRINTS = os.path.join(HERE, '..', 'hardware', '3d-prints')
SCAD = os.path.join(PRINTS, 'esp32-p4-3.4c-shell.scad')

# file -> [(object name, [(part name, scad part), ...]), ...]
FILES = {
    'esp32-p4-3.4c-shell.3mf': [('shell', [('shell', 'shell')]), ('cover', [('cover', 'cover')])],
    'esp32-p4-3.4c-stem.3mf': [('stem', [('stem', 'stem')])],
    'esp32-p4-3.4c-springs.3mf': [('springs', [('springs', 'springs')])],
    'esp32-p4-3.4c-fit-gauge.3mf': [('fit-gauge', [('fit-gauge', 'fit')])],
    'esp32-p4-3.4c-shell-multicolor.3mf': [
        ('shell', [('bezel', 'shell_bezel'), ('can', 'shell_can')]),
        ('cover', [('cover', 'cover'), ('name', 'cover_name')])],
    'esp32-p4-3.4c-stem-multicolor.3mf': [
        ('stem', [('base', 'stem_base'), ('column', 'stem_column')])],
}


def render(part, defines, tmp):
    out = os.path.join(tmp, part + '.stl')
    cmd = ['openscad', '-D', 'part="%s"' % part] + sum((['-D', d] for d in defines), []) + ['-o', out, SCAD]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(out):
        sys.exit('openscad failed on %s:\n%s' % (part, r.stderr[-2000:]))
    warn = [l for l in r.stderr.splitlines() if 'WARNING' in l]
    for l in warn:
        print('  %s: %s' % (part, l))
    return out


def load_stl(path):
    """ASCII STL -> (vertices, triangles), vertices shared."""
    vs = re.findall(r'vertex\s+(\S+)\s+(\S+)\s+(\S+)', open(path).read())
    idx, verts, tris = {}, [], []
    for i in range(0, len(vs), 3):
        t = []
        for v in vs[i:i + 3]:
            k = tuple(round(float(c), 5) for c in v)
            if k not in idx:
                idx[k] = len(verts)
                verts.append(k)
            t.append(idx[k])
        if len(set(t)) == 3:
            tris.append(t)
    return verts, tris


def manifold_errors(tris):
    """Edges not in exactly two triangles, in opposite directions."""
    seen = {}
    for a, b, c in tris:
        for e in ((a, b), (b, c), (c, a)):
            seen[e] = seen.get(e, 0) + 1
    return sum(1 for (a, b), n in seen.items() if n != 1 or seen.get((b, a), 0) != 1)


def mesh_xml(oid, name, verts, tris, mn):
    o = ['  <object id="%d" name="%s" type="model">\n   <mesh>\n    <vertices>\n' % (oid, name)]
    o += ['     <vertex x="%g" y="%g" z="%g"/>\n' % (v[0] - mn[0], v[1] - mn[1], v[2] - mn[2]) for v in verts]
    o.append('    </vertices>\n    <triangles>\n')
    o += ['     <triangle v1="%d" v2="%d" v3="%d"/>\n' % tuple(t) for t in tris]
    o.append('    </triangles>\n   </mesh>\n  </object>\n')
    return ''.join(o)


def write_3mf(out, objects, meshes):
    res, build, oid, xoff = [], [], 0, 0.0
    for oname, parts in objects:
        ms = [(pn, *meshes[sp]) for pn, sp in parts]
        allv = [v for _, V, _ in ms for v in V]
        mn = [min(v[i] for v in allv) for i in range(3)]
        mx = [max(v[i] for v in allv) for i in range(3)]
        if len(ms) == 1:
            oid += 1
            res.append(mesh_xml(oid, oname, ms[0][1], ms[0][2], mn))
        else:
            ids = []
            for pn, V, T in ms:
                oid += 1
                ids.append(oid)
                res.append(mesh_xml(oid, pn, V, T, mn))
            oid += 1
            res.append('  <object id="%d" name="%s" type="model">\n   <components>\n' % (oid, oname)
                       + ''.join('    <component objectid="%d"/>\n' % i for i in ids)
                       + '   </components>\n  </object>\n')
        build.append('  <item objectid="%d" transform="1 0 0 0 1 0 0 0 1 %g 0 0"/>\n' % (oid, xoff))
        xoff += mx[0] - mn[0] + 10
    model = ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">\n <resources>\n'
             + ''.join(res) + ' </resources>\n <build>\n' + ''.join(build) + ' </build>\n</model>\n')
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', '<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>\n')
        z.writestr('_rels/.rels', '<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>\n')
        z.writestr('3D/3dmodel.model', model)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-D', dest='defines', action='append', default=[], metavar='name=value')
    ap.add_argument('--out', default=PRINTS, help='where the .3mf files go (default: hardware/3d-prints)')
    ap.add_argument('--only', nargs='+', choices=sorted(FILES), help='build just these files')
    a = ap.parse_args()
    files = {f: FILES[f] for f in (a.only or FILES)}
    parts = sorted({sp for objs in files.values() for _, ps in objs for _, sp in ps})
    os.makedirs(a.out, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        print('rendering %d parts...' % len(parts))
        with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as ex:
            stls = dict(zip(parts, ex.map(lambda p: render(p, a.defines, tmp), parts)))
        meshes, bad = {}, False
        for p in parts:
            meshes[p] = load_stl(stls[p])
            n = manifold_errors(meshes[p][1])
            print('  %-12s %6d triangles%s' % (p, len(meshes[p][1]), '' if n == 0 else '  NOT MANIFOLD: %d bad edges' % n))
            bad |= n > 0
        for f, objs in files.items():
            write_3mf(os.path.join(a.out, f), objs, meshes)
            print('wrote', os.path.join(a.out, f))
    if bad:
        sys.exit('some parts are not manifold -- a slicer will complain')


if __name__ == '__main__':
    main()
