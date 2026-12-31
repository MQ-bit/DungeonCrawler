"""주인공의 뼈대가 되는 몸(SKM_Body)과, 벗은 칸에 보일 여섯 조각(맨몸 넷, 헌 튜닉, 장갑을 꼈을 때의 튜닉), 바닥에 놓을 장갑, 그 재질을 만드는 에디터 도구.

몸은 CoreCharacters 키트(Content/CoreC), 튜닉은 ROG Scout Base Set(Content/ROG_Modular_Assets)에서 나온다.
원본과 결과물은 공개 레포에 올리지 않으므로, 새 PC에서는 둘을 넣고 이것을 한 번 돌린다.
에디터의 Python 콘솔에서:

    import bare_body
    bare_body.build()

이미 있는 조각은 건너뛴다. 다시 만들려면 Content/DungeonCrawler/Characters/Hero/Appearance/Bare를 지우고 돌린다.
"""
import unreal

OUT = '/Game/DungeonCrawler/Characters/Hero/Appearance/Bare/'
KIT = '/Game/CoreC/02BaseBody/SKM/SKM_CoreC_M_Base_'
HAIR = '/Game/CoreC/04Hairstyle/Male/SKM_CoreC_Male_HairA05'
TEXTURE = '/Game/CoreC/02BaseBody/Textures/T_CoreC_M_%s_Mat_%s'
TUNIC = '/Game/ROG_Modular_Assets/Armor/Characters_UE5_Mannequins/Manny/Chests/SK_Chest_02_Type1_Light_T2_set_Scout'
TUNIC_TEXTURES = ['/Game/ROG_Modular_Assets/Common/Equipment/Chests/Textures/T_Chest_02_' + n for n in ('Light_T2_D', 'N', 'ORM')]
KNIGHT = '/Game/Dark_Knight/Dark_Knight_Male/Meshes/Parts/SKM_DKM_Armor'
GAUNTLETS = '/Game/Dark_Knight/Dark_Knight_Male/Meshes/Parts/SKM_DKM_Gauntlets'

SKIN_TINT = (0.66, 0.54, 0.47)
SKIN_DESATURATION = 0.4
CLOTH_COLOR = (0.07, 0.05, 0.035)
# 원본은 초록과 황토 반반이라, 색을 다 빼고 한 가지 색을 입혀 단색으로 만든다
TUNIC_TINT = (1.15, 0.94, 0.72)
# 초록 쪽이 황토 쪽보다 두 배쯤 어두워서, 채도만 빼면 반반인 티가 남는다. 초록일수록 밝게 올린다.
TUNIC_GAIN = 'return lerp(1.0, 1.9, saturate(((C.g - C.r) / max(C.g + C.r, 0.001) + 0.1) / 0.2));'

# 자르는 평면(점, 법선)은 기준 자세의 좌표(cm)다. 머리와 목은 같은 평면에서 잘라야 이어진다.
# 목: 기사 갑옷의 깃 바로 안쪽. 앞이 낮고 뒤가 높다.
NECK = ((0.0, -1.0, 153.2), (0.0, 0.6, 1.0))
# 팔뚝: 갑옷 소매가 끝나는 곳. x는 왼팔 기준이고 오른팔은 뒤집는다.
FOREARM = ((39.2, 3.9, 115.5), (0.467, 0.646, -0.602))
# 평면은 끝이 없어서 팔을 몸에서 먼저 떼어 내고 자른다.
ARM_SPLIT_X = 28.0
# (높이, 살 표면에서 떨어진 거리). 골반은 기사 갑옷의 치마가 몸에 붙어 있어서 그 안쪽으로 들여야 뚫고 나오지 않는다.
CLOTH_OFFSETS = ((72.0, 0.5), (78.0, -1.3), (101.0, -1.3), (106.0, -0.3))
# 튜닉의 목둘레로 보이는 살(가운데에서 좌우로, 이 높이 위로). 더 넓게 남기면 팔을 움직일 때 옷을 뚫는다.
COLLAR_SKIN = (10.0, 138.0)
# 장갑을 꼈을 때의 소매. 팔꿈치와 손목 관절(왼팔)을 잇는 선에서, 팔꿈치부터 잰 거리(cm)로 적는다.
ELBOW, WRIST = (35.0, -1.9, 120.9), (47.8, 15.8, 104.4)
# 장갑은 팔꿈치에서 5cm쯤에 시작하고 안쪽 반지름이 가장 좁은 곳이 4.6cm다. 그 앞에서 4.2cm로 오므려 넣고, 안 보이는 데서 자른다.
TUCK_START, TUCK_END, TUCK_CUT, TUCK_RADIUS = 1.0, 4.5, 9.0, 4.2
# 기준 자세에서는 두 짝이 팔 폭만큼(80cm쯤) 떨어져 있어, 한 켤레로 보이게 각각 이만큼 가운데로 옮긴다.
GLOVE_SHIFT = 27.0
LOD_COUNT = 4

# 옷 조각과 무기가 따르는 몸. 팩 동작을 변환 없이 쓰려고 팩과 같은 표준 마네킹 골격에 얹는다.
BODY_SKELETON = '/Game/Characters/Mannequins/Meshes/SK_Mannequin'
# (소켓, 뼈, 위치, 회전(pitch, yaw, roll)). 이름은 무기 데이터와 몽타주의 궤적 노티파이가 찾는 것이다.
# 손 소켓은 팩 동작의 무기 뼈(weapon_r)와 날 방향이 같고, 자루가 주먹 가운데를 지난다.
BODY_SOCKETS = (
    ('AxeRightHandSocket', 'hand_r', (-9.68, 2.15, 8.97), (9.06, 91.89, 17.41)),
    ('WeaponTrailSocket', 'hand_r', (-33.87, -13.91, 74.27), (16.61, -4.37, -10.49)),
    ('MagicShieldSocket', 'hand_l', (0.0, 0.0, 0.0), (12.19, -3.59, -8.95)),
    ('AxeBackSocket', 'spine_04', (-4.64, -26.94, 15.23), (15.07, -77.66, 119.08)),
)


def _read(path):
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        unreal.load_asset(path), mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    return mesh


def _keep(mesh, point, normal):
    """평면에서 법선 쪽만 남긴다."""
    options = unreal.GeometryScriptMeshPlaneCutOptions()
    options.set_editor_property('fill_holes', False)
    away = unreal.Vector(*[-c for c in normal])
    frame = unreal.Transform(location=unreal.Vector(*point), rotation=unreal.MathLibrary.make_rot_from_z(away))
    unreal.GeometryScript_MeshBooleans.apply_mesh_plane_cut(mesh, frame, options)
    return mesh


def _flip(normal):
    return tuple(-c for c in normal)


def _side(vector, side):
    return (vector[0] * side, vector[1], vector[2])


def _append(target, mesh):
    unreal.GeometryScript_MeshEdits.append_mesh(target, mesh, unreal.Transform())


def _offset_at(profile, z):
    if z <= profile[0][0]:
        return profile[0][1]
    for (z0, a), (z1, b) in zip(profile, profile[1:]):
        if z < z1:
            return a + (b - a) * (z - z0) / (z1 - z0)
    return profile[-1][1]


def _vectors(result):
    found = result if isinstance(result, tuple) else (result,)
    return unreal.GeometryScript_List.convert_vector_list_to_array(next(x for x in found if isinstance(x, unreal.GeometryScriptVectorList)))


def _push(mesh, profile):
    """정점을 법선 방향으로 높이에 따라 다르게 민다."""
    points = _vectors(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False))
    normals = _vectors(unreal.GeometryScript_Normals.get_mesh_per_vertex_normals(mesh))
    moved = [p + n * _offset_at(profile, p.z) for p, n in zip(points, normals)]
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, unreal.GeometryScript_List.convert_array_to_vector_list(moved))
    return mesh


def _tuck_sleeves(mesh):
    """아래 소매를 장갑 입구 안으로 오므리고 그 뒤는 지운다."""
    lists = unreal.GeometryScript_List
    points = _vectors(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False))
    hidden = []
    for index, point in enumerate(points):
        side = 1.0 if point.x > 0.0 else -1.0
        elbow, wrist = unreal.Vector(*_side(ELBOW, side)), unreal.Vector(*_side(WRIST, side))
        axis = unreal.MathLibrary.normal(wrist - elbow)
        along = unreal.MathLibrary.dot_vector_vector(point - elbow, axis)
        center = elbow + axis * along
        out = point - center
        radius = unreal.MathLibrary.v_size(out)
        # 반지름을 함께 보지 않으면 같은 평면에 걸리는 치맛자락까지 지운다
        if along <= TUCK_START or radius > 10.0:
            continue
        if along > TUCK_CUT:
            hidden.append(index)
            continue
        if radius > TUCK_RADIUS:
            blend = min((along - TUCK_START) / (TUCK_END - TUCK_START), 1.0)
            points[index] = center + out * (1.0 + (TUCK_RADIUS / radius - 1.0) * blend)
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, lists.convert_array_to_vector_list(points))
    unreal.GeometryScript_MeshEdits.delete_vertices_from_mesh(mesh, lists.convert_array_to_index_list(hidden, unreal.GeometryScriptIndexType.VERTEX))
    return mesh


def _remap(mesh, old, new):
    lib = unreal.GeometryScript_Materials
    getattr(lib, next(n for n in dir(lib) if n.startswith('remap_material')))(mesh, old, new)


def _arm(side):
    arm = _keep(_read(KIT + 'Torso'), (ARM_SPLIT_X * side, 0.0, 0.0), (side, 0.0, 0.0))
    return _keep(arm, _side(FOREARM[0], side), _side(FOREARM[1], side))


def _save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError('%s: 저장하지 못했다' % asset.get_name())


def _write(name, mesh, materials, skeleton=None):
    options = unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    options.set_editor_property('materials', materials)
    # 키트와 기사는 관절 위치가 조금 달라서, 키트의 비율을 남겨야 스킨이 틀어지지 않는다
    options.set_editor_property('use_mesh_bone_proportions', True)
    result = unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(
        mesh, skeleton or unreal.load_asset(KNIGHT).skeleton, OUT + name, options)
    asset = result[0] if isinstance(result, tuple) else result
    if not asset:
        raise RuntimeError('%s: 메시를 만들지 못했다' % name)
    unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(asset, LOD_COUNT)
    _save(asset)


def _new_material(name):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    return tools.create_asset(name, OUT[:-1], unreal.Material, unreal.MaterialFactoryNew())


def _constant(material, value, prop):
    node = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 400)
    node.set_editor_property('r', value)
    if prop:
        unreal.MaterialEditingLibrary.connect_material_property(node, '', prop)
    return node


def _textured_material(name, textures, tint_color, desaturation, specular, gain_code=None, **settings):
    lib, prop, sampler = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType
    material = _new_material(name)
    material.set_editor_property('used_with_skeletal_mesh', True)
    for key, value in settings.items():
        material.set_editor_property(key, value)

    def texture(name, path, sampler_type, y):
        node = lib.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -900, y)
        node.set_editor_property('parameter_name', name)
        node.set_editor_property('texture', unreal.load_asset(path))
        node.set_editor_property('sampler_type', sampler_type)
        return node

    color = texture('BaseColor', textures[0], sampler.SAMPLERTYPE_COLOR, 0)
    normal = texture('Normal', textures[1], sampler.SAMPLERTYPE_NORMAL, 300)
    orm = texture('ORM', textures[2], sampler.SAMPLERTYPE_MASKS, 600)
    tint = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -600, -250)
    tint.set_editor_property('parameter_name', 'Tint')
    tint.set_editor_property('default_value', unreal.LinearColor(*tint_color, 1.0))
    gray = lib.create_material_expression(material, unreal.MaterialExpressionDesaturation, -600, 0)
    multiply = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 0)
    lib.connect_material_expressions(color, 'RGB', gray, '')
    lib.connect_material_expressions(_constant(material, desaturation, None), '', gray, 'Fraction')
    lib.connect_material_expressions(gray, '', multiply, 'A')
    lib.connect_material_expressions(tint, '', multiply, 'B')
    if gain_code:
        gain = lib.create_material_expression(material, unreal.MaterialExpressionCustom, -600, 150)
        source = unreal.CustomInput()
        source.set_editor_property('input_name', 'C')
        gain.set_editor_property('inputs', [source])
        gain.set_editor_property('code', gain_code)
        gain.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        lib.connect_material_expressions(color, 'RGB', gain, 'C')
        tinted, multiply = multiply, lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -150, 0)
        lib.connect_material_expressions(tinted, '', multiply, 'A')
        lib.connect_material_expressions(gain, '', multiply, 'B')
    lib.connect_material_property(multiply, '', prop.MP_BASE_COLOR)
    lib.connect_material_property(normal, 'RGB', prop.MP_NORMAL)
    lib.connect_material_property(orm, 'R', prop.MP_AMBIENT_OCCLUSION)
    lib.connect_material_property(orm, 'G', prop.MP_ROUGHNESS)
    _constant(material, specular, prop.MP_SPECULAR)
    lib.recompile_material(material)
    _save(material)
    return material


def _skin_material():
    textures = [TEXTURE % ('Body', suffix) for suffix in ('BaseColor', 'N', 'ORM')]
    return _textured_material('M_BareSkin', textures, SKIN_TINT, SKIN_DESATURATION, 0.35,
                              shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)


def _tunic_material():
    # 치마 안쪽이 보이는 옷이라 양면이어야 한다
    return _textured_material('M_WornTunic', TUNIC_TEXTURES, TUNIC_TINT, 1.0, 0.2, TUNIC_GAIN, two_sided=True)


def _skin_instance(parent, part):
    lib = unreal.MaterialEditingLibrary
    instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        'MI_BareSkin_' + part, OUT[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(instance, parent)
    for name, suffix in (('BaseColor', 'BaseColor'), ('Normal', 'N'), ('ORM', 'ORM')):
        lib.set_material_instance_texture_parameter_value(instance, name, unreal.load_asset(TEXTURE % (part, suffix)))
    lib.update_material_instance(instance)
    _save(instance)
    return instance


def _cloth_material():
    lib, prop = unreal.MaterialEditingLibrary, unreal.MaterialProperty
    material = _new_material('M_BareCloth')
    material.set_editor_property('used_with_skeletal_mesh', True)
    color = lib.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -300, 0)
    color.set_editor_property('constant', unreal.LinearColor(*CLOTH_COLOR, 1.0))
    lib.connect_material_property(color, '', prop.MP_BASE_COLOR)
    _constant(material, 0.95, prop.MP_ROUGHNESS)
    lib.recompile_material(material)
    _save(material)
    return material


def _head(skin, _body, _cloth):
    head = _keep(_read(KIT + 'Face'), *NECK)
    eyes = _read(KIT + 'Eyes')
    _remap(eyes, 0, 1)
    _append(head, eyes)

    # 머리카락은 자기 골격을 따로 가져서, 머리뼈에 통째로 붙여야 몸과 한 메시가 된다
    weights = unreal.GeometryScript_BoneWeights
    hair = _read(HAIR)
    hair_materials = [m.material_interface for m in unreal.load_asset(HAIR).materials]
    for index in reversed(range(len(hair_materials))):
        _remap(hair, index, 2 + index)
    weights.copy_bones_from_mesh(head, hair)
    found = weights.get_bone_index(head, 'head')
    weight = unreal.GeometryScriptBoneWeight()
    weight.set_editor_property('bone_index', next(x for x in (found if isinstance(found, tuple) else (found,)) if type(x) is int))
    weight.set_editor_property('weight', 1.0)
    weights.set_all_vertex_bone_weights(hair, [weight])
    _append(head, hair)

    materials = {'Face': skin, 'Eyes': unreal.load_asset(KIT + 'Eyes').materials[0].material_interface}
    materials.update({'Hair%d' % i: m for i, m in enumerate(hair_materials)})
    return head, materials


def _tunic(skin, body, _cloth, tucked=False):
    tunic = _tuck_sleeves(_read(TUNIC)) if tucked else _read(TUNIC)
    for slot in (0, 1):
        _remap(tunic, slot, 2)
    half_width, bottom = COLLAR_SKIN
    neck = _keep(_read(KIT + 'Torso'), (0.0, 0.0, bottom), (0.0, 0.0, 1.0))
    for side in (1.0, -1.0):
        _keep(neck, (half_width * side, 0.0, 0.0), (-side, 0.0, 0.0))
    _append(neck, _keep(_read(KIT + 'Face'), NECK[0], _flip(NECK[1])))
    # 튜닉은 쓰는 뼈만 들어 있어 번호가 다르다. 맞추지 않고 합치면 엉뚱한 뼈를 따라간다.
    options = unreal.GeometryScriptCopyBonesFromMeshOptions()
    options.set_editor_property('reindex_weights', True)
    unreal.GeometryScript_BoneWeights.copy_bones_from_mesh(neck, tunic, options)
    _append(neck, tunic)
    return neck, {'Face': skin, 'Body': body, 'Tunic': _get_or_make('M_WornTunic', _tunic_material)}


def _arms(_skin, body, _cloth):
    arms = _arm(1.0)
    _append(arms, _arm(-1.0))
    _remap(arms, 1, 0)
    _append(arms, _read(KIT + 'Hands'))
    return arms, {'Body': body}


def _legs(_skin, body, cloth):
    hem = CLOTH_OFFSETS[0][0]
    # 천 밑단 안으로 살이 조금 들어가야 밑단에서 속이 비어 보이지 않는다
    legs = _keep(_read(KIT + 'Legs'), (0.0, 0.0, hem + 0.8), (0.0, 0.0, -1.0))
    wrap = _push(_keep(_read(KIT + 'Legs'), (0.0, 0.0, hem), (0.0, 0.0, 1.0)), CLOTH_OFFSETS)
    _remap(wrap, 0, 1)
    _append(legs, wrap)
    return legs, {'Body': body, 'Cloth': cloth}


def _feet(_skin, body, _cloth):
    return _read(KIT + 'Feet'), {'Body': body}


def _ground_gloves(*_skins):
    mesh = _read(GAUNTLETS)
    points = _vectors(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False))
    moved = [p - unreal.Vector(GLOVE_SHIFT if p.x > 0.0 else -GLOVE_SHIFT, 0.0, 0.0) for p in points]
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, unreal.GeometryScript_List.convert_array_to_vector_list(moved))
    return mesh, {str(m.material_slot_name): m.material_interface for m in unreal.load_asset(GAUNTLETS).materials}


def _make_body():
    _write('SKM_Body', _read(KIT + 'Body_Combined'), {m.material_slot_name: m.material_interface for m in unreal.load_asset(KIT + 'Body_Combined').materials},
           unreal.load_asset(BODY_SKELETON))
    body = unreal.load_asset(OUT + 'SKM_Body')
    sockets = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    for name, bone, location, (pitch, yaw, roll) in BODY_SOCKETS:
        sockets.add_socket(body, name, bone, unreal.Transform(location, unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll), (1.0, 1.0, 1.0)))
    _save(body)


def _get_or_make(name, make):
    path = OUT + name
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else make()


def build():
    parent = _get_or_make('M_BareSkin', _skin_material)
    face = _get_or_make('MI_BareSkin_Face', lambda: _skin_instance(parent, 'Face'))
    body = _get_or_make('MI_BareSkin_Body', lambda: _skin_instance(parent, 'Body'))
    cloth = _get_or_make('M_BareCloth', _cloth_material)
    made = []
    if not unreal.EditorAssetLibrary.does_asset_exist(OUT + 'SKM_Body'):
        _make_body()
        made.append('SKM_Body')
    for name, make in (('SKM_Bare_Head', _head), ('SKM_Worn_Tunic', _tunic), ('SKM_Worn_Tunic_Gloved', lambda *skins: _tunic(*skins, tucked=True)),
                       ('SKM_Bare_Arms', _arms), ('SKM_Bare_Legs', _legs), ('SKM_Bare_Feet', _feet), ('SKM_Ground_Gauntlets', _ground_gloves)):
        if not unreal.EditorAssetLibrary.does_asset_exist(OUT + name):
            _write(name, *make(face, body, cloth))
            made.append(name)
    return made
