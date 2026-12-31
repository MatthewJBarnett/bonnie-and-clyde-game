"""Flames for everything that burns: cars, wrecks, pools of petrol, people. One material for each of the two effect systems, both with the same shader and the same sheet of pictures.
SourceArt/effects/T_FX_flame.png and T_FX_smoke.png come from assets-src/environment/fire_sheet.py. Without them bc/vehicles.py and bc/combat.py draw their old puffs."""
import os
import unreal
from bc import compiled, emptying, materials

FOLDER = '/Game/Generated/Effects'
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty

# A picture out of 8 x 8, blended with the next. The card's U points up. Right and left change places for every second one.
SHEET = '''
struct FBCSheet
{
	Texture2D T; SamplerState S;
	float3 Cell(float2 p, float2 dx, float2 dy, float i)
	{
		float2 at = float2(fmod(i, 8), floor(i / 8));
		return T.SampleGrad(S, (at + clamp(p, 0.004, 0.996)) / 8, dx / 8, dy / 8).rgb;
	}
	float3 Read(float2 uv, float2 dx, float2 dy, float frame, float turn, bool round_)
	{
		float2 p = float2(turn > 0.5 ? 1 - uv.y : uv.y, 1 - uv.x);
		float i = floor(frame);
		float next = round_ ? fmod(i + 1, 64) : min(i + 1, 63);
		return lerp(Cell(p, dx.yx, dy.yx, i), Cell(p, dx.yx, dy.yx, next), frame - i);
	}
	// Dark red where it is nearly burnt, orange, yellow at the root. Never white. Before a bright sky dark red would be violet: there it is pale orange all through.
	float3 Fire(float heat, float day)
	{
		float3 pale = lerp(float3(0.62, 0.20, 0.05), float3(0.95, 0.43, 0.09), heat);
		float3 c = lerp(float3(0.30, 0.012, 0.001), float3(1.0, 0.165, 0.012), saturate(heat * 2));
		return lerp(lerp(c, float3(1.0, 0.56, 0.11), saturate(heat * 2 - 1)), pale, day);
	}
};
FBCSheet Q; Q.T = Sheet; Q.S = SheetSampler;
// Fire has some 40,000 candela a square metre, which at night, to an eye that has got used to the dark, would be a white hole. A photographer exposes for the fire.
float level = min(42000.0, 2.4 / max(Eye, 0.0000001));
float day = smoothstep(1500.0, 24000.0, level);
'''
FLAME = SHEET + '''
float3 s = Q.Read(UV, ddx(UV), ddy(UV), fmod(Seed * 64 + Seconds * 36, 64), frac(Seed * 7.31), true);
// Comes up from the root and burns away from the tip, instead of fading like a picture.
float open_ = saturate(Life * 5) * saturate((1 - Life) * 3) * saturate(Opacity);
float left = saturate((s.r + 0.6 * s.g - 1.5 * (1 - open_)) * 3);
float light = s.r * left;
return float4(Q.Fire(s.g, day) * light * level * Soft, saturate((0.8 - 0.35 * day) * s.b + 0.25 * light) * left * Soft);
'''
# Smoke: Out rgb light of its own, a cover. The colour that the sun lights comes from SMOKE_SHADE.
SMOKE = SHEET + '''
float3 s = Q.Read(UV, ddx(UV), ddy(UV), saturate(Life) * 62.9, frac(Seed * 7.31), false);
// Lit from below by the flames it comes out of; above 1 the whole ball burns.
float hot = saturate(Glow * (0.55 * s.b * s.r * s.r + 0.45 * saturate(Glow - 1) * (0.4 + s.r)));
return float4(Q.Fire(hot, day) * hot * min(level, 6000.0) * 0.4 * s.r, saturate(s.r * 1.5) * Opacity);
'''
SMOKE_SHADE = SHEET + '''
float3 s = Q.Read(UV, ddx(UV), ddy(UV), saturate(Life) * 62.9, frac(Seed * 7.31), false);
return Tint * lerp(0.5, 1.45, s.g);
'''


def sheet(name):
    """The picture as an asset, or None when this computer does not have it."""
    path, file = '%s/T_FX_%s' % (FOLDER, name), os.path.join(materials.SOURCE, 'effects', 'T_FX_%s.png' % name)
    if not os.path.exists(file):
        found = materials.load(path)
        if not found:
            unreal.log_warning('fire: %s is missing, fire stays as it was. python3 assets-src/environment/fire_sheet.py %s' % (file, os.path.dirname(file)))
        return found
    if materials.stamp_changed('effects/' + name, file) or not materials.load(path):
        t = materials.import_texture(file, FOLDER, 'T_FX_' + name, 'masks')
        # Fire that sharpens after a second is worse than two megabytes that stay.
        t.set_editor_property('never_stream', True)
        materials.stamp_done('effects/' + name, file)
    return materials.load(path)


class Wires:
    """A few nodes by hand: the two effect systems build their graphs in different ways."""

    def __init__(self, m):
        self.m, self.n = m, 0

    def node(self, kind, **props):
        self.n += 1
        made = MEL.create_material_expression(self.m, getattr(unreal, 'MaterialExpression' + kind), -300 - 260 * (self.n % 5), 120 * self.n)
        for k, v in props.items():
            made.set_editor_property(k, v)
        return made

    def eye(self):
        """How much the lens has opened: the number by which the engine multiplies light. Without that node: noon."""
        if hasattr(unreal, 'MaterialExpressionEyeAdaptation'):
            return self.node('EyeAdaptation')
        unreal.log_warning('fire: this engine has no EyeAdaptation node; flames may be white at night')
        return self.node('Constant', r=.0001)

    def soft(self, distance):
        """1, and 0 where the card cuts into something."""
        return self.node('DepthFade', opacity_default=1.0, fade_distance_default=float(distance))

    def shader(self, code, out, **inputs):
        made, pins = self.node('Custom'), []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property('input_name', name)
            pins.append(pin)
        made.set_editor_property('inputs', pins)
        made.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % out))
        made.set_editor_property('code', code.strip())
        for name, source in inputs.items():
            if not MEL.connect_material_expressions(source, '', made, name):
                raise RuntimeError('fire: could not connect ' + name)
        return made

    def part(self, source, rgb):
        made = self.node('ComponentMask', r=rgb, g=rgb, b=rgb, a=not rgb)
        MEL.connect_material_expressions(source, '', made, '')
        return made

    def number(self, index):
        return self.node('PerInstanceCustomData', data_index=index, const_default_value=0.0)

    def picture(self, texture):
        return self.node('TextureObject', texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)


def flame(path, seed, life, opacity, seconds):
    """Makes the material at this path; the numbers say where each instance keeps what. None without the picture."""
    texture = sheet('flame')
    if not texture:
        return None
    m = materials.create(path, unreal.Material, unreal.MaterialFactoryNew())
    emptying.material(m)
    # Premultiplied: a tongue adds light and still hides a part of what is behind it. Only added, it is white before a bright street.
    for k, v in dict(blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, used_with_instanced_static_meshes=True).items():
        m.set_editor_property(k, v)
    w = Wires(m)
    k = w.shader(FLAME, 4, Sheet=w.picture(texture), UV=w.node('TextureCoordinate'), Seed=w.number(seed), Life=w.number(life), Opacity=w.number(opacity), Seconds=w.number(seconds), Eye=w.eye(), Soft=w.soft(18))
    MEL.connect_material_property(w.part(k, True), '', MP.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(w.part(k, False), '', MP.MP_OPACITY)
    compiled.material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def smoke(path):
    """Smoke of the vehicles: numbers 0 to 2 colour, 3 opacity, 4 seed, 5 life, 7 glow from below."""
    texture = sheet('smoke')
    if not texture:
        return None
    m = materials.create(path, unreal.Material, unreal.MaterialFactoryNew())
    emptying.material(m)
    for k, v in dict(blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, used_with_instanced_static_meshes=True,
                     translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_PER_VERTEX_NON_DIRECTIONAL).items():
        m.set_editor_property(k, v)
    w = Wires(m)
    same = dict(Sheet=w.picture(texture), UV=w.node('TextureCoordinate'), Seed=w.number(4), Life=w.number(5), Eye=w.eye())
    tint = w.number(0)
    for i in (1, 2):
        both = w.node('AppendVector')
        MEL.connect_material_expressions(tint, '', both, 'A')
        MEL.connect_material_expressions(w.number(i), '', both, 'B')
        tint = both
    k = w.shader(SMOKE, 4, Opacity=w.number(3), Glow=w.number(7), **same)
    shade = w.shader(SMOKE_SHADE, 3, Tint=tint, **same)
    fade = w.node('DepthFade', fade_distance_default=60.0)
    MEL.connect_material_expressions(w.part(k, False), '', fade, '')
    # Close to the eye a card must thin out, or it is a wall.
    near = w.shader('return saturate((Depth - 25) / 120);', 1, Depth=w.node('PixelDepth'))
    out = w.node('Multiply')
    MEL.connect_material_expressions(fade, '', out, 'A')
    MEL.connect_material_expressions(near, '', out, 'B')
    MEL.connect_material_property(shade, '', MP.MP_BASE_COLOR)
    MEL.connect_material_property(w.part(k, True), '', MP.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(out, '', MP.MP_OPACITY)
    MEL.connect_material_property(w.node('Constant', r=1.0), '', MP.MP_ROUGHNESS)
    compiled.material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m, False)
    return m
