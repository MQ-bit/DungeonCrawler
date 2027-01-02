"""가벼운 방어구 두 벌의 메시와 재질을 만드는 에디터 도구. 가죽 한 벌은 Rogue Character Model, 천 옷 한 벌은 ROG Scout Base Set에서 나온다.

원본과 결과물은 공개 레포에 올리지 않으므로, 새 PC에서는 ROG_Modular_Assets를 넣고 이것을 한 번 돌린다.
bare_body.build()를 먼저 돌려 둬야 한다. 에디터의 Python 콘솔에서:

    import light_armor
    light_armor.import_rogue('Fab에서 받은 rogue_all.fbx와 텍스처 png가 든 폴더')
    light_armor.build()

이미 있는 것은 건너뛴다. 다시 만들려면 Content/DungeonCrawler/Characters/Hero/Appearance/Light를 지우고 돌린다.
"""
import glob
import os

import unreal

import bare_body as body

OUT = '/Game/DungeonCrawler/Characters/Hero/Appearance/Light/'
ROGUE = '/Game/Rogue_Character_Model/'
ROG = '/Game/ROG_Modular_Assets/'
MANNY = '/Characters_UE5_Mannequins/Manny/'
EQUIPMENT = ROG + 'Common/Equipment/'

# Rogue는 한 메시에 다 들어 있어서, 떨어진 조각의 번호로 부위를 나눈다. 망토(43~45)는 팔을 내리면 몸에 찢겨 쓰지 않는다.
ROGUE_PIECES = 58
HOOD = (39,)
JACKET = (*range(0, 8), 40, 46, *range(48, 58))
ELBOW_STRAPS = tuple(range(26, 36))
GLOVES = (36, 37)
PANTS = (41, 42, 47)
BOOTS = tuple(range(8, 26))

# 바지 윗부분(윗옷에 가려지는 높이)을 안으로 들이는 (높이, 거리). 그대로 두면 재킷과 튜닉 자락을 뚫는다.
LEATHER_PANTS_OFFSETS = ((76.0, 0.0), (84.0, -1.8), (110.0, -1.8))
CLOTH_PANTS_OFFSETS = ((74.0, 0.0), (82.0, -2.4), (110.0, -2.4))
# 몸통은 장갑을 끼면 소매가 팔꿈치 아래에서 사라진다. 그 자리를 채우는 소매를 장갑에 붙이는데, 팔꿈치에서 이만큼 아래에서 시작한다.
SLEEVE_START = 1.5
# 철갑의 소매가 팔꿈치 아래 10cm까지 내려오고 가장 좁은 곳의 반지름이 3.6cm다. 그보다 굵으면 철갑을 뚫는다.
SLEEVE_RADIUS, IRON_SLEEVE_END = 3.5, 10.0
# 바닥에 놓을 때 장갑을 모으는 거리. 쇠 건틀릿보다 짧아서 더 모은다.
GLOVE_SHIFT = 34.0
# 머리에 붙은 어깨 살이 재킷의 깃 양옆을 뚫어서 이 높이부터 재킷을 밖으로 민다.
JACKET_OFFSETS = ((146.0, 0.0), (150.0, 1.0))

CLOTH_HOOD = ('Armor|Helms/SK_Helm_01_1_Type1_Light_T1_m1', 'ClothHood')
CLOTH_SHOULDERS = ('Accessories_Robes|Shoulders/SK_Shoulders_03_Light_T2', 'ClothShoulders')
CLOTH_GLOVES = ('Accessories_Robes|Gloves/SK_Gloves_01_Type1_Light_T1', 'ClothGloves')

# 재질: (색, 노멀, ORM 텍스처, 곱하는 색, 채도를 빼는 비율). 가죽은 원래 색이 던전의 주황 조명에서 빨갛게 떠서 채도를 뺀다.
ROGUE_TEXTURE = ROGUE + 'Textures/T_rogueCH_%s_%s'
MATERIALS = {
    'LeatherA': ([ROGUE_TEXTURE % ('LeatherA', n) for n in ('BaseColor', 'Normal', 'ORM')], (0.64, 0.62, 0.57), 0.6),
    'LeatherB': ([ROGUE_TEXTURE % ('LeatherB', n) for n in ('BaseColor', 'Normal', 'ORM')], (0.72, 0.7, 0.66), 0.6),
    'LeatherCloth': ([ROGUE_TEXTURE % ('Cloth', n) for n in ('BaseColor', 'Normal', 'ORM')], (0.5, 0.46, 0.4), 0.65),
    'LeatherMetal': ([ROGUE_TEXTURE % ('Metal', n) for n in ('BaseColor', 'Normal', 'ORM')], (1.0, 1.0, 1.0), 0.0),
    'ClothHood': ([EQUIPMENT + 'Helms/Textures/T_Helm_01_Light_T1_m1_' + n for n in ('D', 'N', 'ORM')], (0.85, 0.82, 0.78), 0.25),
    'ClothTunic': (body.TUNIC_TEXTURES, (0.85, 0.82, 0.78), 0.25),
    'ClothShoulders': ([EQUIPMENT + 'Shoulders/Textures/T_Shoulders_Quilted_Leather_Pack_m2_' + n for n in ('D', 'N', 'ORM')], (1.0, 1.0, 1.0), 0.0),
    'ClothGloves': ([EQUIPMENT + 'Gloves/Textures/T_Gloves_01_m1_' + n for n in ('D', 'N', 'ORM')], (0.8, 0.78, 0.74), 0.5),
    'ClothPants': ([EQUIPMENT + 'Pants/Textures/T_Pants_04_1_Cloth_Commoner_' + n for n in ('D', 'N', 'ORM')], (1.0, 1.0, 1.0), 0.0),
    'ClothShoes': ([EQUIPMENT + 'Boots/Textures/T_Boots_01_02_10_14_' + n for n in ('D', 'N', 'ORM')], (1.0, 1.0, 1.0), 0.0),
}
# 주인공의 머리가 두 두건보다 크다. 목 위(이 높이부터)를 이 배율까지 키운다.
HOOD_Z = (150.0, 158.0)
LEATHER_HOOD_SCALE, CLOTH_HOOD_SCALE = 1.14, 1.16
# 두건에 가려지는 뒤통수는 이 높이 위에서 이 앞뒤 위치를 기준으로 잘라 낸다. 목은 두건 아래로 보여서 남긴다.
FACE_BACK_Y, NECK_TOP = 1.0, 160.0

SPARE_SLOT = 100

ROGUE_SLOTS = ('LeatherB', 'LeatherMetal', 'LeatherB', 'LeatherA', 'LeatherCloth')


def import_rogue(folder):
    """FBX와 텍스처를 들여온다. 텍스처 이름은 rogueCH_<재질>_<종류>.1001.png다."""
    tasks = []
    for path in glob.glob(os.path.join(folder, 'rogueCH_*.png')) + [os.path.join(folder, 'rogue_all.fbx')]:
        task = unreal.AssetImportTask()
        texture = path.endswith('.png')
        task.filename = path.replace('\\', '/')
        task.destination_path = ROGUE + ('Textures' if texture else 'Meshes')
        task.destination_name = 'T_' + os.path.basename(path).split('.')[0] if texture else 'SK_Rogue'
        task.automated = True
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    compression = unreal.TextureCompressionSettings
    for path in unreal.EditorAssetLibrary.list_assets(ROGUE):
        asset = unreal.load_asset(path)
        if isinstance(asset, unreal.Texture2D):
            asset.set_editor_property('max_texture_size', 2048)
            if not asset.get_name().endswith('BaseColor'):
                asset.set_editor_property('srgb', False)
                asset.set_editor_property('compression_settings', compression.TC_NORMALMAP if asset.get_name().endswith('Normal') else compression.TC_MASKS)
        body._save(asset)


def _parent_material():
    lib, prop, sampler = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType
    material = body._new_material('M_LightArmor', OUT)
    material.set_editor_property('used_with_skeletal_mesh', True)
    # 두건 안쪽과 옷자락 안쪽이 보인다
    material.set_editor_property('two_sided', True)

    def node(kind, x, y, **settings):
        made = lib.create_material_expression(material, kind, x, y)
        for key, value in settings.items():
            made.set_editor_property(key, value)
        return made

    color, normal, orm = (
        node(unreal.MaterialExpressionTextureSampleParameter2D, -900, 300 * i, parameter_name=name, texture=unreal.load_asset(path), sampler_type=kind)
        for i, (name, path, kind) in enumerate(zip(('BaseColor', 'Normal', 'ORM'), body.TUNIC_TEXTURES,
                                                   (sampler.SAMPLERTYPE_COLOR, sampler.SAMPLERTYPE_NORMAL, sampler.SAMPLERTYPE_MASKS))))
    gray = node(unreal.MaterialExpressionDesaturation, -600, 0)
    fraction = node(unreal.MaterialExpressionScalarParameter, -800, -150, parameter_name='Desaturation', default_value=0.0)
    tint = node(unreal.MaterialExpressionVectorParameter, -600, -250, parameter_name='Tint', default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    multiply = node(unreal.MaterialExpressionMultiply, -300, 0)
    lib.connect_material_expressions(color, 'RGB', gray, '')
    lib.connect_material_expressions(fraction, '', gray, 'Fraction')
    lib.connect_material_expressions(gray, '', multiply, 'A')
    lib.connect_material_expressions(tint, '', multiply, 'B')
    lib.connect_material_property(multiply, '', prop.MP_BASE_COLOR)
    lib.connect_material_property(normal, 'RGB', prop.MP_NORMAL)
    for channel, target in (('R', prop.MP_AMBIENT_OCCLUSION), ('G', prop.MP_ROUGHNESS), ('B', prop.MP_METALLIC)):
        lib.connect_material_property(orm, channel, target)
    body._constant(material, 0.3, prop.MP_SPECULAR)
    lib.recompile_material(material)
    body._save(material)
    return material


def _get_or_make(name, make):
    path = OUT + name
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else make()


def _material(name):
    def make():
        lib = unreal.MaterialEditingLibrary
        textures, tint, desaturation = MATERIALS[name]
        instance = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            'MI_' + name, OUT[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        lib.set_material_instance_parent(instance, _get_or_make('M_LightArmor', _parent_material))
        for parameter, path in zip(('BaseColor', 'Normal', 'ORM'), textures):
            lib.set_material_instance_texture_parameter_value(instance, parameter, unreal.load_asset(path))
        lib.set_material_instance_vector_parameter_value(instance, 'Tint', unreal.LinearColor(*tint, 1.0))
        lib.set_material_instance_scalar_parameter_value(instance, 'Desaturation', desaturation)
        lib.update_material_instance(instance)
        body._save(instance)
        return instance

    return _get_or_make('MI_' + name, make)


def _join(*parts):
    """(메시, 그 메시의 재질 번호 순서대로 적은 재질)들을 하나로 합친다. 이름이 같은 재질은 번호도 하나로 모은다."""
    joined, materials = body._copy(parts[0][0]), dict(parts[0][1])
    for mesh, slots in parts[1:]:
        mesh = body._copy(mesh)
        materials.update({name: material for name, material in slots.items() if name not in materials})
        # 옮길 번호가 아직 안 옮긴 번호와 겹치면 섞이므로, 쓰지 않는 번호를 거쳐 옮긴다
        for slot in range(len(slots)):
            body._remap(mesh, slot, SPARE_SLOT + slot)
        for slot, name in enumerate(slots):
            body._remap(mesh, SPARE_SLOT + slot, list(materials).index(name))
        body._append(joined, mesh)
    return joined, materials


def _rogue_pieces():
    mesh = body._read_standard(ROGUE + 'Meshes/SK_Rogue')
    pieces = body._first(unreal.GeometryScript_MeshDecomposition.split_mesh_by_components(mesh, None), unreal.Array)
    if len(pieces) != ROGUE_PIECES:
        raise RuntimeError('Rogue 조각이 %d개다. 조각 번호가 맞지 않는다' % len(pieces))
    return pieces


def _rogue(skin, pieces, numbers):
    # 나눈 조각 위에 쌓아 만든 메시는 자세를 따라 움직이지 않는다. 면을 비운 몸 메시에 붙인다.
    part = body._keep(body._copy(skin), (0.0, 0.0, 1000.0), (0.0, 0.0, 1.0))
    for number in numbers:
        body._append(part, pieces[number])
    return part, {'Rogue%d' % i: _material(slot) for i, slot in enumerate(ROGUE_SLOTS)}


def _rog(frame, path, material):
    mesh = body._read(ROG + path.replace('|', MANNY))
    for slot in (0, 1):
        body._remap(mesh, slot, 0)
    body._copy_bones(frame, mesh)
    return mesh, {material: _material(material)}


def _face(skin):
    """두건 안에 보일 얼굴. 머리카락은 두건을 뚫어서 뺀다."""
    head, slots = body._head(skin, None)
    library = unreal.GeometryScript_Materials
    library.delete_triangles_by_material_id(head, list(slots).index('Hair'))
    face, cut = body._copy(head), (0.0, 0.0, NECK_TOP)
    body._keep(body._keep(face, cut, (0.0, 0.0, 1.0)), (0.0, FACE_BACK_Y, 0.0), (0.0, 1.0, 0.0))
    body._append(face, body._keep(head, cut, (0.0, 0.0, -1.0)))
    return face, slots


def _grow(part, scale):
    mesh, slots = part
    bottom, top = HOOD_Z
    points = body._vectors(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False))
    grown = []
    for p in points:
        factor = 1.0 + (scale - 1.0) * min(max((p.z - bottom) / (top - bottom), 0.0), 1.0)
        grown.append(unreal.Vector(p.x * factor, p.y * factor, bottom + (p.z - bottom) * factor))
    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, unreal.GeometryScript_List.convert_array_to_vector_list(grown))
    return mesh, slots


def _pushed(part, offsets):
    return body._push(part[0], offsets), part[1]


def _jacket(skin, pieces, tucked=False):
    jacket, slots = _pushed(_rogue(skin, pieces, JACKET), JACKET_OFFSETS)
    if tucked:
        body._tuck_sleeves(jacket)
    return _join((jacket, slots), _rogue(skin, pieces, ELBOW_STRAPS))


def _gloves(shirt, gloves):
    """장갑 위에 그 옷의 아래 소매를 붙인다."""
    shirt, slots = shirt
    sleeves = None
    for side in (1.0, -1.0):
        elbow, wrist = (unreal.Vector(*body._side(point, side)) for point in (body.ELBOW, body.WRIST))
        axis = unreal.MathLibrary.normal(wrist - elbow)
        sleeve = body._keep(body._copy(shirt), (body.ARM_SPLIT_X * side, 0.0, 0.0), (side, 0.0, 0.0))
        body._keep(sleeve, (elbow + axis * SLEEVE_START).to_tuple(), axis.to_tuple())
        points = body._vectors(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(sleeve, False))
        for index, point in enumerate(points):
            along = unreal.MathLibrary.dot_vector_vector(point - elbow, axis)
            center = elbow + axis * along
            radius = unreal.MathLibrary.v_size(point - center)
            limit = SLEEVE_RADIUS + max(along - IRON_SLEEVE_END, 0.0)
            if radius > limit:
                points[index] = center + (point - center) * (limit / radius)
        unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(sleeve, unreal.GeometryScript_List.convert_array_to_vector_list(points))
        if sleeves is None:
            sleeves = sleeve
        else:
            body._append(sleeves, sleeve)
    return _join((sleeves, slots), gloves)


def _cloth_shirt(skin):
    shirt = body._read(body.TUNIC)
    unreal.GeometryScript_Materials.delete_triangles_by_material_id(shirt, 0)
    body._remap(shirt, 1, 0)
    body._copy_bones(skin, shirt)
    return shirt, {'ClothTunic': _material('ClothTunic')}


def _cloth_tunic(skin, tucked=False):
    tunic, slots = body._tunic(skin, None, tucked)
    return _join((tunic, {**slots, 'Tunic': _material('ClothTunic')}), _rog(skin, *CLOTH_SHOULDERS))


def build():
    skin = body._read_skin()
    pieces = _rogue_pieces()
    face, made = _face(skin), []

    def leather_hood():
        return _grow(_rogue(skin, pieces, HOOD), LEATHER_HOOD_SCALE)

    def cloth_hood():
        return _grow(_rog(skin, *CLOTH_HOOD), CLOTH_HOOD_SCALE)

    def pair(part):
        return body._bring_together(part[0], GLOVE_SHIFT), part[1]

    meshes = {
        'SKM_Leather_Hood': lambda: _join(face, leather_hood()),
        'SKM_Leather_Jacket': lambda: _jacket(skin, pieces),
        'SKM_Leather_Jacket_Gloved': lambda: _jacket(skin, pieces, tucked=True),
        'SKM_Leather_Gloves': lambda: _gloves(_rogue(skin, pieces, (54,)), _rogue(skin, pieces, GLOVES)),
        'SKM_Leather_Pants': lambda: _pushed(_rogue(skin, pieces, PANTS), LEATHER_PANTS_OFFSETS),
        'SKM_Leather_Boots': lambda: _rogue(skin, pieces, BOOTS),
        'SKM_Cloth_Hood': lambda: _join(face, cloth_hood()),
        'SKM_Cloth_Tunic': lambda: _cloth_tunic(skin),
        'SKM_Cloth_Tunic_Gloved': lambda: _cloth_tunic(skin, tucked=True),
        'SKM_Cloth_Gloves': lambda: _gloves(_cloth_shirt(skin), _rog(skin, *CLOTH_GLOVES)),
        'SKM_Cloth_Pants': lambda: _pushed(_rog(skin, 'Clothing|Pants/SK_Pants_04_1_Cloth_Commoner', 'ClothPants'), CLOTH_PANTS_OFFSETS),
        'SKM_Cloth_Shoes': lambda: _rog(skin, 'Clothing|Boots/SK_Boots_02_Type4_Cloth', 'ClothShoes'),
        # 바닥에 놓을 것. 입는 메시에는 얼굴과 목, 소매가 들어 있다.
        'SKM_Ground_Leather_Hood': leather_hood,
        'SKM_Ground_Leather_Gloves': lambda: pair(_rogue(skin, pieces, GLOVES)),
        'SKM_Ground_Cloth_Hood': cloth_hood,
        'SKM_Ground_Cloth_Tunic': lambda: _join(_rog(skin, 'Armor|Chests/SK_Chest_02_Type1_Light_T2_set_Scout', 'ClothTunic'), _rog(skin, *CLOTH_SHOULDERS)),
        'SKM_Ground_Cloth_Gloves': lambda: pair(_rog(skin, *CLOTH_GLOVES)),
    }
    for name in (name for name in meshes if not unreal.EditorAssetLibrary.does_asset_exist(OUT + name)):
        body._write(name, *meshes[name](), folder=OUT)
        made.append(name)
    return made
