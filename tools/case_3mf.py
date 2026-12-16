#!/usr/bin/env python3
"""Export the 3.4C gauge case's print files from its OpenSCAD source.

usage: tools/case_3mf.py [-D name=value ...] [--out DIR] [--only FILE ...]

Runs OpenSCAD on hardware/3d-prints/esp32-p4-3.4c-shell.scad for every part
and piece, then packs the meshes into the .3mf files in hardware/3d-prints/
(or DIR). -D passes a setting through, the same as OpenSCAD's own, e.g.

    tools/case_3mf.py -D 'logo="logo.svg"' --out ~/my-case

builds the case with your logo on the crown (a relative path is read beside
the .scad).

The multi-colour files hold ONE printed part each, its pieces as separate
top-level objects in shared coordinates, each with a colour (3MF materials
extension, m:colorgroup). Bambu Studio (read from its source, 2.8 and 2.9):
an object's colour picks its filament, numbered by the colour's place in the
group -- so every file lists the same PALETTE in the same order and white is
filament 1 in all of them -- and a non-project file of single-mesh objects
that don't share a bottom is merged into one object with those parts
(Model::looks_like_multipart_object), each keeping its filament. That is
also why each part needs its own file: everything in one file would merge.
(The first version put the pieces in <components> of one object: Bambu
keeps those as parts but gives them no colour, so all took filament 1.)

Needs `openscad` on the PATH (2021.01 or later). The parts render in
parallel; the stem takes a minute or two.
"""
import argparse, concurrent.futures, os, re, subprocess, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PRINTS = os.path.join(HERE, '..', 'hardware', '3d-prints')
SCAD = os.path.join(PRINTS, 'esp32-p4-3.4c-shell.scad')

# The suggested colours (the .scad's c_body / c_bezel / c_name, white Micra),
# in filament order. Every multi-colour file carries the whole list.
PALETTE = [('white', '#F2F2EDFF'), ('silver', '#BDBFC4FF'), ('black', '#1A1A1CFF')]
COLOR_GROUP = 1000

# Single-colour files: file -> [(object name, [(part name, scad part)]), ...]
FILES = {
    'esp32-p4-3.4c-shell.3mf': [('shell', [('shell', 'shell')]), ('cover', [('cover', 'cover')])],
    'esp32-p4-3.4c-stem.3mf': [('stem', [('stem', 'stem')])],
    'esp32-p4-3.4c-springs.3mf': [('springs', [('springs', 'springs')])],
    'esp32-p4-3.4c-fit-gauge.3mf': [('fit-gauge', [('fit-gauge', 'fit')])],
}
# Multi-colour files, one printed part each: file -> [(piece, scad part, colour), ...]
MULTI = {
    'esp32-p4-3.4c-shell-multicolor.3mf': [('bezel', 'shell_bezel', 'silver'), ('can', 'shell_can', 'white')],
    'esp32-p4-3.4c-cover-multicolor.3mf': [('cover', 'cover', 'white'), ('lion', 'cover_name', 'black')],
    'esp32-p4-3.4c-stem-multicolor.3mf': [('base', 'stem_base', 'white'), ('column', 'stem_column', 'silver')],
}
ALL = sorted(list(FILES) + list(MULTI))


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


def mesh_xml(oid, name, verts, tris, mn, colour=None):
    pid = '' if colour is None else ' pid="%d" pindex="%d"' % (COLOR_GROUP, [c for c, _ in PALETTE].index(colour))
    o = ['  <object id="%d" name="%s" type="model"%s>\n   <mesh>\n    <vertices>\n' % (oid, name, pid)]
    o += ['     <vertex x="%g" y="%g" z="%g"/>\n' % (v[0] - mn[0], v[1] - mn[1], v[2] - mn[2]) for v in verts]
    o.append('    </vertices>\n    <triangles>\n')
    o += ['     <triangle v1="%d" v2="%d" v3="%d"/>\n' % tuple(t) for t in tris]
    o.append('    </triangles>\n   </mesh>\n  </object>\n')
    return ''.join(o)


def write_multi_3mf(out, pieces, meshes):
    """One part's pieces as coloured top-level objects, all in place."""
    allv = [v for _, sp, _ in pieces for v in meshes[sp][0]]
    mn = [min(v[i] for v in allv) for i in range(3)]
    res = ['  <m:colorgroup id="%d">\n' % COLOR_GROUP
           + ''.join('   <m:color color="%s"/>\n' % hexa for _, hexa in PALETTE) + '  </m:colorgroup>\n']
    build = []
    for oid, (pn, sp, colour) in enumerate(pieces, 1):
        res.append(mesh_xml(oid, pn, meshes[sp][0], meshes[sp][1], mn, colour))
        build.append('  <item objectid="%d"/>\n' % oid)
    model = ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" '
             'xmlns:m="http://schemas.microsoft.com/3dmanufacturing/material/2015/02">\n <resources>\n'
             + ''.join(res) + ' </resources>\n <build>\n' + ''.join(build) + ' </build>\n</model>\n')
    write_zip(out, model)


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
    write_zip(out, model)


def write_zip(out, model):
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', '<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>\n')
        z.writestr('_rels/.rels', '<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>\n')
        z.writestr('3D/3dmodel.model', model)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-D', dest='defines', action='append', default=[], metavar='name=value')
    ap.add_argument('--out', default=PRINTS, help='where the .3mf files go (default: hardware/3d-prints)')
    ap.add_argument('--only', nargs='+', choices=ALL, help='build just these files')
    a = ap.parse_args()
    want = a.only or ALL
    files = {f: FILES[f] for f in want if f in FILES}
    multi = {f: MULTI[f] for f in want if f in MULTI}
    parts = sorted({sp for objs in files.values() for _, ps in objs for _, sp in ps}
                   | {sp for ps in multi.values() for _, sp, _ in ps})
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
        for f, pieces in multi.items():
            zmins = {round(min(v[2] for v in meshes[sp][0]), 3) for _, sp, _ in pieces}
            if len(zmins) < len(pieces):
                sys.exit('%s: two pieces start at the same height -- Bambu Studio would not merge them' % f)
            write_multi_3mf(os.path.join(a.out, f), pieces, meshes)
            print('wrote', os.path.join(a.out, f))
    if bad:
        sys.exit('some parts are not manifold -- a slicer will complain')


if __name__ == '__main__':
    main()
