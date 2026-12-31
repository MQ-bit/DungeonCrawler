"""무기 메시를 손에 맞춰 놓는 에디터 도구.

메시를 길이 방향으로 잘라 손으로 쥘 수 있는 구간(손잡이)을 찾고,
무기 블루프린트의 메시 위치·회전, 판정 상자, 아이템 정의의 바닥 배치를 계산한다.

에디터의 Python 콘솔에서:

    import weapon_fit
    weapon_fit.fit('/Game/DungeonCrawler/Characters/Hero/HeroWeapon/BP_HeroAxe_Swift',
                   '/Game/DungeonCrawler/Items/Definitions/DA_Item_Axe_Swift', 'hafted')

apply=True를 주기 전에는 계산한 값만 돌려준다. 메시를 바꾸려면 mesh_path를 준다.
자동으로 찾은 자리가 틀리면 grip_ref, hit_start를 메시의 길이 축 좌표(cm)로 직접 준다.
kind: 'sword'(손잡이의 날 쪽 끝을 쥐는 칼), 'hafted'(자루 끝을 쥐는 도끼·철퇴).
자동으로 찾은 자리는 selftest()와 같은 규칙이니, 새 메시는 적용한 뒤 PIE에서 손을 한 번 본다.
"""
import unreal

# 오른손은 어떤 무기든 뿌리 기준 이 높이를 쥔다. PIE에서 오른손 손가락 뼈로 잰 값이다.
HAND_Z = (-14.0, -5.0)
# 가드의 손잡이 쪽 끝이 오는 높이. 손 바로 위다.
SWORD_GUARD_Z = -2.0
# 자루 끝이 오는 높이. 끝이 아니라 조금 안쪽을 쥐게 손 아래로 6cm 남긴다(방패 모션 평가에서 정한 값).
HAFT_END_Z = -19.8
GROUND_SCALE = {'sword': 0.68, 'hafted': 0.80}
# 쥘 수 있는 단면의 최대 굵기
GRIP_MAX = 6.5
STEP = 1.0


def _profile(tris, L, W, T):
    lo = min(p[L] for t in tris for p in t)
    n = int((max(p[L] for t in tris for p in t) - lo) / STEP) + 1
    rows = [[1e9, -1e9, 1e9, -1e9] for _ in range(n)]
    # 긴 날은 양 끝에만 정점이 있어서, 정점이 아니라 모서리가 구간마다 지나는 범위를 쌓는다
    for tri in tris:
        for p, q in ((tri[0], tri[1]), (tri[1], tri[2]), (tri[2], tri[0])):
            if p[L] > q[L]:
                p, q = q, p
            for k in range(min(int((p[L] - lo) / STEP), n - 1), min(int((q[L] - lo) / STEP), n - 1) + 1):
                for u in (max(p[L], lo + k * STEP), min(q[L], lo + (k + 1) * STEP)):
                    f = (u - p[L]) / (q[L] - p[L]) if q[L] > p[L] else 0.0
                    r = rows[k]
                    cw = p[W] + (q[W] - p[W]) * f
                    ct = p[T] + (q[T] - p[T]) * f
                    r[0] = min(r[0], cw); r[1] = max(r[1], cw); r[2] = min(r[2], ct); r[3] = max(r[3], ct)
    return lo, [r if r[0] <= r[1] else [0.0, 0.0, 0.0, 0.0] for r in rows]


def _handle(w, t):
    """손으로 쥘 수 있는 구간(가늘고 단면이 둥근 곳) 가운데 가장 긴 것. 구간 번호로 돌려준다."""
    ok = [1.5 <= max(a, b) <= GRIP_MAX and min(a, b) >= 0.4 * max(a, b) for a, b in zip(w, t)]
    best = (0, -1)
    k = 0
    while k < len(ok):
        if not ok[k]:
            k += 1
            continue
        end = j = k
        # 손잡이에 감긴 고리 같은 짧은 턱은 건너뛴다
        while j < len(ok) and j - end <= 3:
            if ok[j]:
                end = j
            j += 1
        if end - k > best[1] - best[0]:
            best = (k, end)
        k = end + 1
    if best[1] - best[0] < 8:
        raise RuntimeError('손잡이를 찾지 못했다. profile()로 단면을 보고 grip_ref와 hit_start를 직접 줘라')
    return best


def measure(tris, kind, grip_ref=None, hit_start=None):
    """삼각형 목록(세 점씩)에서 축, 쥐는 기준, 판정이 시작하는 곳, 끝을 찾는다. 좌표는 메시 기준."""
    assert kind in GROUND_SCALE, kind
    lows = [min(p[i] for t in tris for p in t) for i in range(3)]
    highs = [max(p[i] for t in tris for p in t) for i in range(3)]
    L, W, T = sorted(range(3), key=lambda i: lows[i] - highs[i])
    lo, rows = _profile(tris, L, W, T)
    n = len(rows)
    w = [r[1] - r[0] for r in rows]
    if grip_ref is not None and hit_start is not None:
        tip_high = hit_start > grip_ref
        ref, start = grip_ref, hit_start
    else:
        h0, h1 = _handle(w, [r[3] - r[2] for r in rows])
        # 손잡이 밖으로 길게 남는 쪽이 날이나 머리다
        tip_high = n - 1 - h1 > h0
        edge = h1 + 1 if tip_high else h0
        if kind == 'sword':
            ref = start = lo + edge * STEP
            blade = list(range(edge, n)) if tip_high else list(range(edge - 1, -1, -1))
            limit = 1.5 * sorted(w[k] for k in blade)[len(blade) // 2]
            # 손잡이 바로 다음의 넓은 구간이 가드다. 날 길이의 30% 안에서 끝나지 않으면 가드가 없는 칼로 본다
            guard = next((i for i, k in enumerate(blade) if w[k] <= limit), len(blade))
            if guard <= 0.3 * len(blade):
                start = lo + (edge + guard if tip_high else edge - guard) * STEP
        else:
            ref = lows[L] if tip_high else highs[L]
            start = lo + edge * STEP
        ref = ref if grip_ref is None else grip_ref
        start = start if hit_start is None else hit_start
    s = 1 if tip_high else -1
    tip, bottom = (highs[L], lows[L]) if tip_high else (lows[L], highs[L])
    z_ref = SWORD_GUARD_Z if kind == 'sword' else HAFT_END_Z

    def z_of(u):
        return s * (u - ref) + z_ref

    hand = [r for k, r in enumerate(rows) if HAND_Z[0] <= z_of(lo + (k + 0.5) * STEP) <= HAND_Z[1]] or rows
    cw = sum((r[0] + r[1]) / 2 for r in hand) / len(hand)
    ct = sum((r[2] + r[3]) / 2 for r in hand) / len(hand)
    hit = [r for k, r in enumerate(rows) if min(start, tip) <= lo + (k + 0.5) * STEP <= max(start, tip)]
    # 도끼날처럼 한쪽으로 치우친 머리는 +Y를 보게 한다
    sw = 1 if max(r[1] - cw for r in hit) >= max(cw - r[0] for r in hit) else -1
    return {
        'kind': kind, 'L': L, 'W': W, 'T': T, 's': s, 'sw': sw, 'ref': ref, 'start': start,
        'cw': cw, 'ct': ct, 'lows': lows, 'highs': highs,
        'z_bottom': z_of(bottom), 'z_start': z_of(start), 'z_tip': z_of(tip),
        'half_width': max(max(abs(r[0] - cw), abs(r[1] - cw)) for r in rows),
    }


def _proper(img, free):
    # 거울상이 되지 않게 남은 축의 부호를 정한다
    a, b, c = img
    det = (a[0] * (b[1] * c[2] - b[2] * c[1]) - b[0] * (a[1] * c[2] - a[2] * c[1]) + c[0] * (a[1] * b[2] - a[2] * b[1]))
    if det < 0:
        img[free] = tuple(-v for v in img[free])
    return img


def placement(m):
    """뿌리 기준 메시의 축 방향과 위치, 판정 상자. +Z가 날, Y가 폭, X가 두께."""
    img = [None] * 3
    img[m['L']] = (0, 0, m['s'])
    img[m['W']] = (0, m['sw'], 0)
    img[m['T']] = (1, 0, 0)
    _proper(img, m['T'])
    st = img[m['T']][0]
    z_ref = SWORD_GUARD_Z if m['kind'] == 'sword' else HAFT_END_Z
    return {
        'axes': img,
        'location': (-st * m['ct'], -m['sw'] * m['cw'], -m['s'] * m['ref'] + z_ref),
        'box_location': (0.0, 0.0, (m['z_start'] + m['z_tip']) / 2),
        # 폭과 두께는 빠른 휘두름이 빠져나가지 않게 넉넉히 둔다(기존 무기들의 값)
        'box_extent': (10.0, float(round(max(15.0, m['half_width'] + 3.0))), (m['z_tip'] - m['z_start']) / 2),
    }


def ground(m, scale):
    """바닥에 눕힌 배치. 날이 +X, 넓은 면이 바닥, 가운데 정렬."""
    L, W, T = m['L'], m['W'], m['T']
    img = [None] * 3
    img[L] = (m['s'], 0, 0)
    img[T] = (0, 0, 1)
    img[W] = (0, 1, 0)
    _proper(img, W)
    mid = lambda i: (m['lows'][i] + m['highs'][i]) / 2
    return {
        'axes': img,
        'location': (-scale * m['s'] * mid(L), -scale * img[W][1] * mid(W), -scale * m['lows'][T]),
        'scale': scale,
    }


def _rotation(axes):
    return unreal.MathLibrary.make_rotation_from_axes(*[unreal.Vector(*a) for a in axes])


def _tris(mesh):
    tris = []
    for sec in range(mesh.get_num_sections(0)):
        verts, idx = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, sec)[:2]
        pts = [(v.x, v.y, v.z) for v in verts]
        tris += [(pts[idx[i]], pts[idx[i + 1]], pts[idx[i + 2]]) for i in range(0, len(idx), 3)]
    return tris


def _components(bp):
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    objs = [lib.get_object(lib.get_data(h)) for h in unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem).k2_gather_subobject_data_for_blueprint(bp)]
    objs = [o for o in objs if o]
    # 뿌리(WeaponMesh)와 칼집은 메시를 두는 자리가 아니다
    meshes = [o for o in objs if isinstance(o, unreal.StaticMeshComponent) and not o.get_name().startswith(('WeaponMesh', 'ScabbardMesh'))]
    boxes = [o for o in objs if o.get_name() == 'WeaponCollisionBox']
    if len(meshes) != 1 or len(boxes) != 1:
        raise RuntimeError('%s: 뿌리 아래에 메시 컴포넌트 하나와 WeaponCollisionBox가 있어야 한다' % bp.get_name())
    return meshes[0], boxes[0]


def profile(mesh_path, step=5):
    """길이 방향 단면을 글로 돌려준다. 자동으로 찾은 자리가 틀릴 때 값을 직접 고르는 데 쓴다."""
    tris = _tris(unreal.load_asset(mesh_path))
    L, W, T = sorted(range(3), key=lambda i: min(p[i] for t in tris for p in t) - max(p[i] for t in tris for p in t))
    lo, rows = _profile(tris, L, W, T)
    return '\n'.join('%s %7.1f  폭 %5.1f  두께 %4.1f' % ('xyz'[L], lo + k * STEP, rows[k][1] - rows[k][0], rows[k][3] - rows[k][2]) for k in range(0, len(rows), step))


def fit(bp_path, item_path, kind, mesh_path=None, apply=False, ground_scale=None, grip_ref=None, hit_start=None):
    bp = unreal.load_asset(bp_path)
    item = unreal.load_asset(item_path)
    comp, box = _components(bp)
    mesh = unreal.load_asset(mesh_path) if mesh_path else comp.static_mesh
    m = measure(_tris(mesh), kind, grip_ref, hit_start)
    p = placement(m)
    g = ground(m, ground_scale or GROUND_SCALE[kind])
    v = lambda x: [round(c, 1) for c in ((x.x, x.y, x.z) if hasattr(x, 'x') else x)]
    report = {
        'mesh': mesh.get_name(), 'grip_ref': round(m['ref'], 1), 'hit_start': round(m['start'], 1),
        'bottom_z': round(m['z_bottom'], 1), 'hit_z': [round(m['z_start'], 1), round(m['z_tip'], 1)],
        'location': [v(comp.relative_location), v(p['location'])],
        'box_location': [v(box.relative_location), v(p['box_location'])],
        'box_extent': [v(box.box_extent), v(p['box_extent'])],
        'ground_location': [v(item.get_editor_property('ground_transform').translation), v(g['location'])],
    }
    if not apply:
        return report
    bp.modify()
    comp.modify()
    comp.set_editor_property('static_mesh', mesh)
    comp.set_editor_property('relative_rotation', _rotation(p['axes']))
    comp.set_editor_property('relative_location', unreal.Vector(*p['location']))
    comp.set_editor_property('relative_scale3d', unreal.Vector(1.0, 1.0, 1.0))
    box.modify()
    box.set_editor_property('relative_location', unreal.Vector(*p['box_location']))
    box.set_editor_property('box_extent', unreal.Vector(*p['box_extent']))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    item.modify()
    item.set_editor_property('weapon_mesh', mesh)
    item.set_editor_property('ground_transform', unreal.Transform(location=unreal.Vector(*g['location']), rotation=_rotation(g['axes']), scale=unreal.Vector(g['scale'], g['scale'], g['scale'])))
    report['saved'] = [unreal.EditorAssetLibrary.save_loaded_asset(bp, False), unreal.EditorAssetLibrary.save_loaded_asset(item, False)]
    return report


def selftest():
    """삼각형을 만들어 넣고 찾은 자리를 확인한다. 메시 에셋 없이 돈다."""
    def bar(x0, x1, z0, z1):
        return [t for y in (-1.0, 1.0) for t in (((x0, y, z0), (x1, y, z0), (x1, y, z1)), ((x0, y, z0), (x1, y, z1), (x0, y, z1)))]
    sword = bar(-1.5, 1.5, 0, 20) + bar(-10, 10, 20, 23) + bar(-3, 3, 23, 100)
    axe = bar(-1.5, 1.5, 0, 60) + bar(-2, 15, 60, 75)
    for flip in (1, -1):
        m = measure([[(x, y, z * flip) for x, y, z in t] for t in sword], 'sword')
        p = placement(m)
        assert m['L'] == 2 and m['s'] == flip, m
        assert abs(m['z_bottom'] - (SWORD_GUARD_Z - 20)) <= 1.5 and abs(p['location'][2] - m['z_bottom']) < 0.01, (m, p)
        assert abs(m['z_start'] - (SWORD_GUARD_Z + 3)) <= 1.5 and abs(m['z_tip'] - (SWORD_GUARD_Z + 80)) <= 1.5, m
        assert p['box_extent'][1] == 15.0, p
        m = measure([[(x, y, z * flip) for x, y, z in t] for t in axe], 'hafted')
        p = placement(m)
        assert abs(m['z_bottom'] - HAFT_END_Z) < 0.01 and abs(m['z_start'] - (HAFT_END_Z + 60)) <= 1.5 and abs(m['z_tip'] - (HAFT_END_Z + 75)) <= 1.5, m
        assert m['sw'] == 1 and p['axes'][0] == (0, 1, 0) and p['box_extent'][1] == 18.0, (m, p)
        g = ground(m, 0.8)
        assert g['axes'][2] == (flip, 0, 0) and abs(g['location'][0] + 0.8 * 37.5) < 0.01 and abs(g['location'][2] - 0.8) < 0.01, g
    return 'ok'
