"""Prepare and install the approved local FitLab scar material.

Run with native Python to stage masks. Then run the same file with Unreal's
Python commandlet and the private FitLab plugin mounted.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCARS = ROOT / 'Assets/Characters/Scars'
STUDY = ROOT / 'output/raven-scars-study'
WORK = ROOT / 'output/raven-scars-finish/rebuild'
MASK_NAMES = [f'T_RavenScar{i:02}' for i in range(1, 11)]


def prepare():
    from raven_scar_finish import revise
    import cv2 as cv
    import numpy as np

    cv.setNumThreads(3)
    WORK.mkdir(parents=True, exist_ok=True)
    crop = np.s_[1152:3200, 1024:3584]

    def read(path):
        image = cv.imread(str(path), cv.IMREAD_UNCHANGED)
        assert image is not None, path
        return image

    def linear(rgb):
        srgb = rgb.astype('f') / 255
        return np.where(srgb < .04045, srgb / 12.92, ((srgb + .055) / 1.055) ** 2.4)

    for i, name in enumerate(MASK_NAMES, 1):
        packed = np.zeros((4096, 4096, 4), dtype='uint8')
        packed[:, :, 0] = packed[:, :, 3] = 128
        if i < 3:
            b, g, r, a = read(SCARS / f'Scar{i:02}.png').transpose(2, 0, 1).astype('f')
            height = (b - 128) / 100
            rough = -.07 * a / 255
            target = packed[crop]
        elif i == 3:
            old = STUDY / 'revision2'
            new = STUDY / 'revision3'
            delta = linear(read(new / 'revised-0C.png')[:, :, ::-1]) - linear(read(old / '0-0C.png')[:, :, ::-1])
            # Fit the approved colour difference to two relative tissue pigments.
            positive = np.array([1., .84, .72], dtype='f')
            negative = -np.array([.55, 1., .8], dtype='f')
            pigments = np.stack((positive, negative), axis=1)
            fit = delta @ np.linalg.pinv(pigments).T
            for channel, basis in enumerate((positive, negative)):
                candidate = np.maximum(0, delta @ basis / (basis @ basis))
                fit[:, :, channel] = np.where(fit[:, :, 1-channel]<0, candidate, fit[:, :, channel])
            r, g = (fit.clip(0, .13) * (255 / .13)).transpose(2, 0, 1)
            height = (read(new / 'revised-0H.png').astype('f')-32768) / 16384
            rough = (read(new / 'revised-0R.png')[:, :, 1].astype('f')-read(old / '0-0R.png')[:, :, 1]) / 255
            target = packed[crop]
        else:
            full = read(STUDY / 'series/art' / f'Scar{i:02}.png')
            assert np.all(full[:, 4096:] == [128, 0, 0, 0]), name
            b, g, r, a = full[:, :4096].transpose(2, 0, 1).astype('f')
            height = (b - 128) / 127
            rough = (-21*a + 5*g) / (255*255)
            target = packed
        for c, value in enumerate((128+127*height, g, r, 128+508*rough)):
            target[:, :, c] = np.rint(value.clip(0, 255))
        assert np.any(packed[:, :, 0] != 128) and np.any(packed[:, :, 3] != 128), name
        packed = revise(i, packed)
        assert cv.imwrite(str(WORK / (name+'.png')), packed)
        print(name, flush=True)


def install(u):
    e, l = u.EditorAssetLibrary, u.MaterialEditingLibrary
    u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/FitLab'], True)

    def set_properties(obj, **attrs):
        for key, value in attrs.items():
            obj.set_editor_property(key, value)
        return obj

    material_path = '/FitLab/M_RavenScars'
    source = e.load_asset('/FitLab/M_RavenFacePaint')
    assert source
    textures = []
    for name in MASK_NAMES:
        path = '/FitLab/'+name
        if e.does_asset_exist(path):
            texture = e.load_asset(path)
        else:
            task = set_properties(u.AssetImportTask(), automated=True, save=False,
                                  filename=str(WORK / (name+'.png')), destination_path='/FitLab',
                                  destination_name=name)
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            texture, = task.get_objects()
            assert texture.get_path_name() == path+'.'+name, name
        set_properties(texture, srgb=False, compression_settings=u.TextureCompressionSettings.TC_BC7,
                       address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP)
        assert e.save_loaded_asset(texture, False)
        textures.append(texture)

    if e.does_asset_exist(material_path):
        raise RuntimeError('M_RavenScars already exists. Archive your earlier private material before rebuilding.')
    material = e.duplicate_loaded_asset(source, material_path)
    assert material

    def node(kind, x, y, **attrs):
        cls = getattr(u, 'MaterialExpression'+kind)
        return set_properties(l.create_material_expression(material, cls, x, y), **attrs)

    def wire(src, dest, pin, out=''):
        assert l.connect_material_expressions(src, out, dest, pin), pin

    def custom(code, inputs, size, x, y):
        expression = node('Custom', x, y, code=code,
                          inputs=[set_properties(u.CustomInput(), input_name=key) for key in inputs],
                          output_type=getattr(u.CustomMaterialOutputType, f'CMOT_FLOAT{size}'))
        for pin, (src, out) in inputs.items():
            wire(src, expression, pin, out)
        return expression

    scar = node('TextureSampleParameter2D', 1390, 450, texture=textures[0],
                parameter_name='RavenScarMap', sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    active = node('ScalarParameter', 1390, 750, parameter_name='RavenScarActive', default_value=0)
    uv = node('TextureCoordinate', 900, 450)
    cropped = custom('return saturate(UV * float2(2.0,1.0));', {'UV':(uv,'')}, 2, 1130, 450)
    wire(cropped, scar, 'UVs')
    paint_active = node('ScalarParameter', 1400, -180, parameter_name='RavenPaintActive', default_value=0)
    coverage_code = 'return Mask * step(0., min(UV.x, UV.y))'
    coverage, = [expression for expression in u.ObjectIterator(u.MaterialExpressionCustom)
                 if expression.get_outer() == material and coverage_code in expression.get_editor_property('code')]
    coverage.set_editor_property('inputs', [*coverage.get_editor_property('inputs'),
                                            set_properties(u.CustomInput(), input_name='PaintOn')])
    coverage.set_editor_property('code', coverage.get_editor_property('code').replace(
        coverage_code, coverage_code.replace('return Mask', 'return PaintOn * Mask')))
    wire(paint_active, coverage, 'PaintOn')
    amount = """
    float m = max(0, Mask.r - 0.00392);
    float r = max(0, Mask.g - 0.00392);
    float3 pigment = 0.13 * (m * float3(1,.84,.72) - r * float3(.55,1,.8));
    """
    for y, slot, kind, code in [
        (200, 'BASE_COLOR', 3, amount+'return max(0, Base + On*pigment);'),
        (540, 'SUBSURFACE_COLOR', 3, amount+'return max(0, Base + On*pigment*.22);'),
        (880, 'ROUGHNESS', 1, 'return saturate(Base + On * (Detail - 128.0/255.0) * (255.0/508.0));'),
        (1240, 'NORMAL', 3, """
            float h = (Mask.b - 128.0/255.0) * (255.0/127.0) * 0.075 * On;
            float3 vx = ddx(Parameters.WorldPosition_CamRelative), vy = ddy(Parameters.WorldPosition_CamRelative);
            float3 normal = normalize(Parameters.TangentToWorld[2]);
            float3 rx = cross(vy, normal), ry = cross(normal, vx);
            float det = dot(vx, rx);
            float3 gradient = (ddx(h)*rx + ddy(h)*ry) * sign(det) / max(abs(det), 1e-8);
            float3 tangentGradient = mul(Parameters.TangentToWorld, gradient);
            float tissue = On * smoothstep(.055,.60,max(max(Mask.r,Mask.g),abs(Mask.b-128./255.)*2.));
            float3 skin = normalize(float3(Base.xy*(1.-.33*tissue),Base.z));
            return normalize(skin-tangentGradient);
        """),
    ]:
        prop = getattr(u.MaterialProperty, 'MP_'+slot)
        base = l.get_material_property_input_node(material, prop)
        assert base, slot
        inputs = {'Base':(base,l.get_material_property_input_node_output_name(material, prop)), 'On':(active,'')}
        if slot=='ROUGHNESS':
            inputs['Detail']=(scar,'A')
        else:
            inputs['Mask']=(scar,'RGB')
        out = custom(code, inputs, kind, 1910, y)
        assert l.connect_material_property(out, '', prop)
    scalar_names = set(map(str, l.get_scalar_parameter_names(material)))
    texture_names = set(map(str, l.get_texture_parameter_names(material)))
    assert {'RavenScarActive', 'RavenPaintActive', 'HideScar', 'HideHeart',
            'HideArm', 'HideMakeup', 'RavenFaceActive', 'ShadowValue'} <= scalar_names, scalar_names
    assert {'RavenScarMap', 'PaintMask'} <= texture_names, texture_names
    assert e.save_loaded_asset(material, False)
    u.log('RAVEN_SCARS_READY '+material.get_path_name()+' '+str(len(textures)))


if __name__ == '__main__':
    try:
        import unreal
    except ImportError:
        prepare()
    else:
        install(unreal)

