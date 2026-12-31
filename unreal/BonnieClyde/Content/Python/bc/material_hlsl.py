"""Shader code of the master materials, as text for Custom nodes. No Unreal here, so the code can be checked on any computer.

Every snippet is the body of a function. `KIND` lists its inputs and extra outputs; materials.py wires them, check_hlsl.py compiles them.
Units: P is a position in centimetres, DX and DY are its screen derivatives, normals are DirectX (green points down the picture).
UV derivatives are always passed in: Nanite shades in compute, where the shader cannot work them out inside a Custom node."""

# Custom nodes cannot hold functions, but a struct with functions is allowed.
FUNCTIONS = """
struct FBCFunctions
{
	float2 Hash2(float2 p)
	{
		float3 q = frac(float3(p.xyx) * float3(0.1031, 0.1030, 0.0973));
		q += dot(q, q.yzx + 33.33);
		return frac((q.xx + q.yz) * q.zy);
	}
	float3 Unpack(float4 t)
	{
		float2 n = t.xy * 2 - 1;
		return float3(n, sqrt(saturate(1 - dot(n, n))));
	}
	float4 Read(Texture2D Tex, SamplerState Smp, float2 uv, float2 dx, float2 dy)
	{
		return Tex.SampleGrad(Smp, uv, dx, dy);
	}
	// Triangle grid of Heitz and Neyret as simplified by Mikkelsen: three random shifts and their weights hide the repeat of a tile.
	void Hex(float2 uv, float Amount, out float3 w, out float2 a, out float2 b, out float2 c)
	{
		float2 st = float2(uv.x - 0.57735027 * uv.y, 1.15470054 * uv.y) * 1.6;
		float2 v = floor(st);
		float3 t = float3(frac(st), 0);
		t.z = 1 - t.x - t.y;
		float s = step(0, -t.z);
		float k = 2 * s - 1;
		w = float3(-t.z * k, s - t.y * k, s - t.x * k);
		w = pow(max(w, 0.0001), 7);
		w /= dot(w, 1);
		w = Amount > 0.5 ? w : float3(1, 0, 0);
		w = saturate(w - 0.03);
		w /= dot(w, 1);
		a = Hash2(v + float2(s, s)) * Amount;
		b = Hash2(v + float2(s, 1 - s)) * Amount;
		c = Hash2(v + float2(1 - s, s)) * Amount;
	}
	float4 ReadHex(Texture2D Tex, SamplerState Smp, float2 uv, float2 dx, float2 dy, float3 w, float2 a, float2 b, float2 c)
	{
		float4 r = 0;
		[branch] if (w.x > 0) r += w.x * Tex.SampleGrad(Smp, uv + a, dx, dy);
		[branch] if (w.y > 0) r += w.y * Tex.SampleGrad(Smp, uv + b, dx, dy);
		[branch] if (w.z > 0) r += w.z * Tex.SampleGrad(Smp, uv + c, dx, dy);
		return r;
	}
	// Picks the plane a surface faces most. v runs down a wall.
	void Plane(float3 p, float3 dx, float3 dy, float3 n, out float2 uv, out float2 ux, out float2 uy)
	{
		float3 a = abs(n);
		if (a.z > max(a.x, a.y)) { uv = p.xy; ux = dx.xy; uy = dy.xy; }
		else if (a.x > a.y) { uv = float2(p.y, -p.z); ux = float2(dx.y, -dx.z); uy = float2(dy.y, -dy.z); }
		else { uv = float2(p.x, -p.z); ux = float2(dx.x, -dx.z); uy = float2(dy.x, -dy.z); }
	}
	float3 Ripples(float2 p, float Time, float Rain)
	{
		float2 r = 0;
		[loop] for (int i = 0; i < 2; ++i)
		{
			float2 g = p / (i == 0 ? 19.0 : 13.0) + i * 5.37;
			float2 h = Hash2(floor(g));
			float t = frac(Time * 1.25 + h.x * 7.0 + h.y);
			float2 d = frac(g) - 0.5 - (h - 0.5) * 0.45;
			float l = max(length(d), 0.001);
			float x = l - t * 0.42;
			r += d / l * sin(x * 60.0) * smoothstep(0.09, 0.0, abs(x)) * (1 - t) * step(h.y, Rain);
		}
		return float3(r * 0.45, 1);
	}
};
FBCFunctions F;
"""

KIND = {}


def kind(name, inputs, outputs, code, result='float3'):
    """inputs: name -> HLSL type (Texture2D for a texture). outputs: name -> type, written by the code. The code returns `result`."""
    KIND[name] = dict(inputs=inputs, outputs=outputs, code=FUNCTIONS + code.strip() + '\n', result=result)


# ---------------------------------------------------------------- weather and age, shared by nearly every surface
kind('Weather', dict(
    Base='float3', Rough='float', Metal='float', AO='float', N='float3', Spec='float',
    P='float3', DX='float3', DY='float3', ProjN='float3', UpN='float3', PixelN='float3', LocalZ='float',
    Masks1='Texture2D', Masks2='Texture2D', ShelterMap='Texture2D', Shelter='float4', WP='float3',
    Macro='float', Grime='float', GrimeColor='float3', Streaks='float', Dust='float', DustColor='float3', Splash='float', Porous='float', Puddle='float',
    Sheltered='float', Dirt='float', Soaked='float', Wetness='float', Puddles='float', Rain='float', WorldDust='float', Time='float', SnowCover='float', Trodden='float',
    Near='float', Reach='float', Contact='float', WallAge='float', Place='float4', PlaceGrime='float3', Rise='float2', RoomWear='float',
), dict(OutF0='float3', OutRough='float', OutN='float3', OutAO='float'), """
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
float3 big = F.Read(Masks1, Masks1Sampler, uv / 730.0, ux / 730.0, uy / 730.0).rgb;
float3 mid = F.Read(Masks1, Masks1Sampler, uv / 137.0 + 0.37, ux / 137.0, uy / 137.0).rgb;
float3 runs = F.Read(Masks2, Masks2Sampler, uv / 260.0, ux / 260.0, uy / 260.0).rgb;
float up = saturate(PixelN.z);
float wall = saturate(1.2 - 1.6 * abs(UpN.z));
float open = 1 - saturate(Sheltered);
// Things that move are polished, washed and swept by the wind: on them dust is an even, grainy film, never patches.
float moves = step(1.0, dot(abs(P - WP), 1));
float strewn = lerp(mid.g, 0.5 + 0.30 * (mid.b - 0.5) + 0.12 * (mid.g - 0.5), moves);
// The map of roofs around the camera, seen from above with north at the top. Shelter: centre and height of the view in metres, size (0 = no map).
[branch] if (Shelter.w > 1)
{
	float2 at_ = float2(WP.y * 0.01 - Shelter.y, Shelter.x - WP.x * 0.01) / Shelter.w;
	float inside = smoothstep(0.49, 0.42, max(abs(at_.x), abs(at_.y)));
	[branch] if (inside > 0)
	{
		float roof = Shelter.z * 100 - ShelterMap.SampleLevel(ShelterMapSampler, at_ + 0.5, 0).r;
		open *= 1 - inside * smoothstep(35, 110, roof - WP.z);
	}
}

// No two square metres have aged alike. The small patterns repeat every few metres, which shows from afar: there they give way to patches of
// 17 and 59 metres, turned so that no two grids agree. Only on things that stand still: a car must not change colour as it drives.
float3 c = Base;
float step_ = max(length(DX), length(DY));
float close_ = 1 - 0.75 * smoothstep(1.5, 8.0, step_);
float shade = ((big.r - 0.5) + 0.35 * (mid.r - 0.5)) * close_;
[branch] if (moves < 0.5)
{
	// Height counts as well, or a wall would be striped from top to bottom.
	float2 plan = WP.xy + WP.z * float2(0.62, 0.78);
	float2 wide1 = float2(dot(plan, float2(0.829, 0.559)), dot(plan, float2(-0.559, 0.829)));
	float2 wide2 = float2(dot(plan, float2(0.423, -0.906)), dot(plan, float2(0.906, 0.423)));
	float3 wide = F.Read(Masks1, Masks1Sampler, wide1 / 1700.0, (step_ / 1700.0).xx * float2(1, 0), (step_ / 1700.0).xx * float2(0, 1)).rgb;
	float3 vast = F.Read(Masks1, Masks1Sampler, wide2 / 5900.0, (step_ / 5900.0).xx * float2(1, 0), (step_ / 5900.0).xx * float2(0, 1)).rgb;
	// Rain and sun make these patches, and neither comes into a room: there they looked like a flood behind the paint.
	float outside = lerp(0.25, 1, open);
	shade += (0.55 * (wide.r - 0.5) + 0.8 * (vast.r - 0.5)) * outside;
	// Drier here, damper there: a little of the hue moves as well.
	c *= lerp(float3(1, 1, 1), lerp(float3(0.95, 1.0, 1.05), float3(1.06, 1.0, 0.9), saturate(0.5 + 1.4 * (vast.g - 0.5) + 0.5 * (wide.b - 0.5))), saturate(Macro) * outside);
}
// A whole wall: broad, faint runs of forty summers of rain, and paint and brick bleached on the side of the sun. North is +X.
[branch] if (moves < 0.5 && wall * WallAge * Macro > 0.01)
{
	float2 fall = uv * float2(1.0 / 340.0, 1.0 / 1900.0) + 0.13;
	float run_ = F.Read(Masks1, Masks1Sampler, fall, ux * float2(1.0 / 340.0, 1.0 / 1900.0), uy * float2(1.0 / 340.0, 1.0 / 1900.0)).g - 0.5;
	shade += wall * WallAge * 0.55 * run_;
	// On the high plains there is no shade: wind and sun take the paint from every side.
	float bleached = saturate(wall * WallAge * (saturate(-UpN.x) + 0.6 * Place.y) * (0.6 + 0.8 * big.r) * (0.22 + 0.45 * Place.y) * open);
	c = lerp(c, dot(c, float3(0.2126, 0.7152, 0.0722)) * float3(1.12, 1.08, 1.0) * 1.12, bleached);
}
c *= max(0.35, 1 + Macro * 0.55 * shade);
c = lerp(c, dot(c, float3(0.2126, 0.7152, 0.0722)) * float3(1.05, 1.0, 0.92), saturate(shade) * Macro * 0.4);
float r = Rough;
float m = Metal;

// Grime collects where rain and hands do not reach, and below edges that drip.
float hollow = saturate((1 - AO) * 1.7);
// The place, blended by the rig from Config/DefaultBCEnvironment.ini, Places. x soot of coal, y bleaching, z moss, w drifts. Only on what stands still.
float4 local = Place * (1 - moves);
float grimy = Grime + Dirt + 0.35 * local.x * open;
float g = saturate((hollow + (strewn - 0.62) * 0.9 * grimy) * grimy);
// Soot settles in an even veil, thicker where rain runs and never where it washes.
float veil = local.x * open * (0.27 + 0.30 * wall * runs.g * big.g + 0.18 * big.r);
c *= 1 - 0.75 * saturate(veil) * float3(0.92, 0.96, 1.0);
g = max(g, saturate(Streaks * wall * runs.g * (0.4 + 0.8 * big.g)) * 0.7);
c = lerp(c, GrimeColor * PlaceGrime * (0.45 + c), g * 0.8);
r = lerp(r, max(r, 0.82), g);
m *= 1 - 0.7 * g;

// Mud thrown up from the road.
float height = saturate(1 - LocalZ / max(Splash, 1.0) + lerp((mid.g - 0.5) * 0.7, (strewn - 0.5) * 1.2, moves));
float mud = Splash > 0 ? saturate(height * height * (0.35 + Dirt) * 1.6 + runs.b * smoothstep(0.2, 0.5, height) * (0.3 + Dirt)) : 0;
c = lerp(c, DustColor * 0.55, mud * 0.92);
r = lerp(r, 0.93, mud);
m *= 1 - mud;

// Where two things meet: soil thrown up by rain, dirt no broom reaches, and less light. Near: centimetres to the next surface from a point Reach in front of this one, so
// it is Reach on a free wall and nothing in a corner. The field behind it is coarse: only a clear difference counts, and noise frays the line.
// Rain splashed higher here than there: the line climbs and falls along a wall.
float touch = Reach > 0 ? smoothstep(lerp(0.02, 0.62, 0.55 * big.g + 0.45 * mid.r) * (1 - 0.8 * Place.w), 0.97, 1 - Near / Reach) * saturate(Contact) : 0;
[branch] if (touch > 0.004)
{
	float ragged = saturate(touch * 2.0 - 0.6 * (1 - touch) * mid.g - 0.05);
	float soiled = saturate(ragged * (0.35 + 0.65 * open) * (0.55 + 0.45 * runs.g) * (1 + 0.8 * local.w));
	// A drift is dry and pale, splashed mud is dark.
	// Rooms are swept. The field of distances is too coarse for floors and ceilings of three centimetres: their whole faces counted as corners and were full of dark spots.
	float swept = lerp(0.12, 1, open);
	soiled *= swept;
	c = lerp(c, DustColor * lerp(lerp(0.42, 0.62, mid.b), 0.95, local.w), soiled * lerp(lerp(0.35, 0.9, local.w), 0.72, wall));
	c *= 1 - 0.28 * touch * (1 - 0.5 * local.w) * lerp(0.35, 1, open);
	r = lerp(r, 0.93, soiled);
	m *= 1 - soiled;
}

// Rooms people have lived and worked in. Rise: height in this piece and its whole height, cm; 0 where it is not known. Only pieces as tall as a room are walls.
float lived = Reach > 0 ? RoomWear * (1 - open) * (1 - moves) : 0;
[branch] if (lived > 0.01)
{
	if (UpN.z > 0.9)
	{
		// Shoes take the finish off where one walks and leave dirt along the walls and under things.
		float walked = lived * (1 - touch) * smoothstep(0.25, 0.75, 0.6 * big.g + 0.4 * mid.r);
		c = lerp(c, c * float3(1.16, 1.11, 1.04) + 0.012, 0.6 * walked);
		r = lerp(r, r * 0.80 + 0.10 * mid.b, walked);
		c *= 1 - 0.30 * lived * touch * (0.5 + mid.g);
	}
	else if (UpN.z < -0.9)
	{
		// Forty years of stoves, lamps and cigars.
		c *= lerp(float3(1, 1, 1), float3(0.86, 0.76, 0.58), lived * (0.60 + 0.30 * smoothstep(0.1, 0.9, big.r)));
	}
	else if (Rise.y > 210 && Rise.y < 700)
	{
		float smoked = smoothstep(0.45, 1.05, Rise.x / Rise.y + 0.25 * (big.r - 0.5));
		c *= lerp(float3(1, 1, 1), float3(0.88, 0.79, 0.62), lived * smoked);
		// Shoulders and hands darken and polish the wall here and there, where people lean; shoes, brooms and mops the foot.
		float hands = exp(-pow((Rise.x - 118 - 22 * (big.g - 0.5)) / 26, 2)) * smoothstep(0.35, 0.95, 0.75 * mid.r + 0.25 * mid.b) * smoothstep(0.50, 0.80, big.r);
		float kicked = smoothstep(34, 6, Rise.x + 22 * (mid.g - 0.5)) * (0.45 + 0.55 * runs.b);
		c = lerp(c, GrimeColor * (0.6 + c), saturate(lived * (0.34 * hands + 0.42 * kicked)));
		r = lerp(r, 0.42, 0.6 * lived * hands);
	}
}

// Moss and algae: where it stays damp, on the side away from the sun, in joints and at the foot. Weathered wood and brick turn green long before anything grows there.
[branch] if (local.z > 0.01)
{
	float damp = saturate(0.25 + 0.55 * saturate(UpN.x) + 0.9 * touch + 0.7 * hollow - 0.35 * saturate(-UpN.x));
	float moss = local.z * open * smoothstep(0.55, 0.95, damp * 0.7 + 0.45 * mid.g + 0.25 * big.r - 0.15) * (1 - m);
	c = lerp(c, float3(0.055, 0.075, 0.026) * (0.7 + 0.7 * mid.b) + 0.25 * c, 0.75 * moss);
	r = lerp(r, 0.95, moss);
}

// Dust lies on whatever faces the sky, thinner where the wind reaches.
float cover = saturate(Dust + WorldDust * open + Dirt * 0.35);
float d = saturate(cover * smoothstep(0.25, 0.95, up) * (0.45 + 0.9 * strewn) + cover * hollow * 0.5 + (cover - 0.55) * 0.6);
c = lerp(c, DustColor * (0.85 + 0.3 * mid.b), d * 0.88);
r = lerp(r, 0.97, d);
m *= 1 - d;

// Above a third it is the soil of a black blizzard. It fills joints, sills and corners first and then lies on everything flat, until rain takes it (the rig lowers
// WorldDust) or somebody sweeps: Dirt -1 of an object is freshly swept.
float fallen = saturate((WorldDust - 0.33) * 1.5) * open * saturate(1 + Dirt);
[branch] if (fallen > 0.004)
{
	float flat_ = saturate(smoothstep(0.35, 0.9, up + (big.g - 0.5) * 0.35 * (1 - moves)) + hollow * 0.45);
	float soil = flat_ * smoothstep(0, 0.4, fallen * 1.4 - ((1 - hollow) * 0.30 + strewn * 0.40) * (1 - fallen * 0.6)) * (1 - 0.55 * Trodden * mid.b);
	c = lerp(c, DustColor * (0.95 + 0.25 * (big.b - 0.5)), soil * 0.94);
	r = lerp(r, 0.98, soil);
	m *= 1 - soil;
	d = max(d, soil);
}

// Water darkens what it soaks into and shines on what it cannot.
float wet = saturate(max(Wetness * open * smoothstep(-0.55, 0.35, UpN.z + 0.25 * (mid.g - 0.5)), Soaked));
float soak = wet * saturate(Porous + 0.5 * d) * saturate(r * 1.6 - 0.25) * (1 - m);
c = pow(max(c, 0.0005), 1 + 0.45 * soak) * (1 - 0.32 * soak);
// The masks hold every value equally often, so level is the share of the ground under water. Half of a street is a flood already.
float level = saturate(0.5 * Puddles * open * Puddle);
// Ruts fill first and dry last.
float pool = level > 0 ? smoothstep(level + 0.04, level - 0.04, big.r * 0.8 + 0.2 * mid.r + (1 - AO) * -0.15 - 0.38 * saturate(Trodden) * saturate(level * 5)) * smoothstep(0.93, 0.99, UpN.z) : 0;
r = lerp(r, lerp(0.42, 0.14, wet) * lerp(1.0, 1.25, soak), wet * 0.85);
r = lerp(r, 0.03, pool);
c = lerp(c, c * float3(0.55, 0.5, 0.42), pool);
m *= 1 - pool;
float3 n = normalize(float3(N.xy * (1 - 0.45 * d) * (1 - 0.35 * wet) * (1 - pool), max(N.z, 0.05)));
[branch] if (Rain * open > 0.01 && UpN.z > 0.8 && max(pool, wet) > 0.05)
{
	n = normalize(float3(n.xy + F.Ripples(P.xy, Time, saturate(Rain)).xy * saturate(pool + 0.25 * wet), n.z));
}

// Snow: at first only in joints and ruts, then a sheet. Wheels and feet press it to grey slush.
float white = 0;
float snow = saturate(SnowCover) * open;
[branch] if (snow > 0.004)
{
	float lies = smoothstep(0.5, 0.8, up + (big.g - 0.5) * 0.2);
	white = lies * smoothstep(0, 0.35, snow * 1.35 - ((1 - hollow) * 0.35 + mid.g * 0.45) * (1 - snow * 0.6));
	float trod = saturate(Trodden * (0.6 + 0.8 * mid.b)) * white;
	white *= 1 - 0.8 * trod;
	c = lerp(c, c * 0.45 + float3(0.10, 0.10, 0.10), trod * 0.8);
	r = lerp(r, 0.38, trod * 0.8);
	c = lerp(c, float3(0.80, 0.84, 0.90) * (0.94 + 0.08 * mid.r), white);
	r = lerp(r, 0.72, white);
	m *= 1 - white;
	n = normalize(float3(n.xy * (1 - 0.8 * white) + (mid.gb - 0.5) * 0.10 * white, n.z));
}

OutF0 = lerp((0.08 * Spec).xxx, c, m);
OutRough = clamp(r, 0.025, 1.0);
OutN = n;
OutAO = lerp(AO * (1 - 0.4 * touch), 1.0, max(pool, 0.7 * white));
return c * (1 - m);
""")

# ---------------------------------------------------------------- building and railway kits: age painted into the vertices
kind('Kit', dict(
    Tex='float4', VC='float4', AO='float', RoughIn='float', MetalIn='float', P='float3', DX='float3', DY='float3', ProjN='float3', Masks1='Texture2D', Masks2='Texture2D',
    Tint='float3', TintAll='float3', Chip='float3', Vary='float', Wear='float', KitGrime='float', DustTint='float3', RoughScale='float', PaletteCount='float', Rand='float', RoadDust='float',
    C0='float3', C1='float3', C2='float3', C3='float3', C4='float3', C5='float3', C6='float3', C7='float3', C8='float3', C9='float3', C10='float3', C11='float3', Bleach='float',
), dict(OutRough='float', OutMetal='float', OutAO='float'), """
// VC: R random per brick or board, G cavity (1 open), B grime, A edge wear. The same arithmetic as the renders: assets-src/buildings/bscene.py for RoadDust 0,
// "_formula" in SourceArt/props and rail/materials.json for RoadDust 1.
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
// Our masks hold every value equally often, the noise of the renders lies round the middle.
float3 big = 0.5 + 0.55 * (F.Read(Masks1, Masks1Sampler, uv / 410.0, ux / 410.0, uy / 410.0).rgb - 0.5);
float3 fine = 0.5 + 0.55 * (F.Read(Masks1, Masks1Sampler, uv / 23.0, ux / 23.0, uy / 23.0).rgb - 0.5);
// Streaks: narrow across, long downwards on walls.
float2 run = uv * float2(1.0 / 95.0, 1.0 / 620.0);
float streak = 0.5 + 0.55 * (F.Read(Masks1, Masks1Sampler, run, ux * float2(1.0 / 95.0, 1.0 / 620.0), uy * float2(1.0 / 95.0, 1.0 / 620.0)).b - 0.5);
// Each piece shuffles its bricks, or the same dark ones would come back in every bay.
float id = frac(VC.r + Rand * 7.13);
float3 c = Tex.rgb * TintAll;
if (PaletteCount > 0.5)
{
	float3 colors[12] = { C0, C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11 };
	c *= colors[clamp((int)floor(id * PaletteCount), 0, 11)] * (0.92 + 0.22 * frac(id * 37.7));
}
else
{
	c *= 1 + (id - 0.5) * 2 * Vary;
}
// The alpha of the texture says where the paint is; bare wood and rust keep their own colour.
c = lerp(c, c * Tint, Tex.a);
c *= lerp(0.84, lerp(1.06, 1.10, RoadDust), smoothstep(0.3, 0.7, big.r));
// Grime of towns: brown water stains that run down. Out on the road: fewer stains, and dust that covers.
float stain = saturate(VC.b * (0.35 + 1.5 * smoothstep(0.35, 0.7, streak))) * KitGrime;
c = lerp(c, c * float3(0.102, 0.078, 0.054), 0.8 * stain * (1 - RoadDust));
c = lerp(c, c * float3(0.40, 0.30, 0.21), 0.55 * KitGrime * RoadDust * smoothstep(0.52, 0.74, streak));
c *= lerp(lerp(0.42, 0.58, RoadDust), 1.0, VC.g);
float bare = saturate(lerp(0.94, 0.75, RoadDust) * Wear * VC.a * lerp(smoothstep(0.42, 0.62, fine.g), smoothstep(0.40, 0.58, fine.g), RoadDust));
c = lerp(c, Chip * (0.85 + 0.3 * fine.b), bare);
// Where nobody has money for paint and the sun never stops, it comes off in plates and the boards turn silver. Bricks and roofs, which bring a palette, have none to lose.
float flaked = PaletteCount > 0.5 ? 0 : Tex.a * step(MetalIn, 0.5) * Bleach * smoothstep(0.74 - 0.30 * Bleach, 0.80 - 0.30 * Bleach, 0.5 * big.g + 0.35 * fine.g + 0.15 * id);
c = lerp(c, lerp(Chip, float3(0.27, 0.255, 0.23), 0.7) * (0.8 + 0.4 * fine.b), 0.9 * flaked);
float dust = 0.85 * KitGrime * VC.b * RoadDust * lerp(0.25, 1.0, smoothstep(0.34, 0.62, (big.g + fine.g) * 0.5));
c = lerp(c, DustTint, dust);
OutRough = lerp(lerp(saturate(RoughIn * RoughScale), 0.75, bare * 0.5), 0.95, max(dust, 0.4 * stain * (1 - RoadDust)));
OutMetal = MetalIn * (1 - dust);
OutAO = AO * lerp(0.6, 1.0, VC.g);
return c;
""")

# ---------------------------------------------------------------- a lit room behind the windows of a closed house, without a lamp of its own
kind('RoomLight', dict(Albedo='float3', L='float3', Lamp='float3', Color='float3', Lux='float', On='float'), dict(), """
float3 way = (L - Lamp) * 0.01;
float direct = 1.4 / (1 + 0.8 * dot(way, way));
return Albedo * Color * (0.30 + direct) * Lux * 0.3183 * saturate(On);
""")

# ---------------------------------------------------------------- car paint: single-stage enamel of the thirties, under two years of road
kind('Paint', dict(
    Tex='float3', Color='float3', UseColor='float', TexMean='float3', RoughIn='float', AO='float', N='float3', Mask='float3',
    P='float3', DX='float3', DY='float3', ProjN='float3', Masks1='Texture2D', Masks2='Texture2D', PeelN='Texture2D',
    Fade='float', Scratches='float', Damage='float', Peel='float', RustColor='float3', PrimerColor='float3', Gloss='float', Sound='float',
), dict(OutRough='float', OutMetal='float', OutN='float3', OutCoat='float', OutCoatRough='float'), """
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
float3 big = F.Read(Masks1, Masks1Sampler, uv / 190.0, ux / 190.0, uy / 190.0).rgb;
float3 fine = F.Read(Masks1, Masks1Sampler, uv / 31.0, ux / 31.0, uy / 31.0).rgb;
float hair = F.Read(Masks2, Masks2Sampler, uv / 47.0, ux / 47.0, uy / 47.0).r;
float deep = F.Read(Masks2, Masks2Sampler, uv / 143.0 + 0.61, ux / 143.0, uy / 143.0).r;
// A new colour keeps the dirt and the shading that were painted for the old one.
float3 relative = Tex / max(TexMean, 0.02);
float3 c = lerp(Tex, Color * clamp(dot(relative, 0.3333), 0.15, 1.6), saturate(UseColor));
// Sun bleaches the panels that face it and turns the binder to chalk.
float sun = saturate(ProjN.z) * Fade * (0.5 + 0.8 * big.r);
float grey = dot(c, float3(0.2126, 0.7152, 0.0722));
c = lerp(c, lerp(grey.xxx, c, 0.65) * 1.12 + 0.012, sun * 0.6);
float wear = saturate(Scratches + Damage);
float line_ = saturate(hair * wear * 0.55);
float gouge = saturate(deep * smoothstep(0.25, 1.0, wear) * 1.4 + saturate(Damage - 0.4) * smoothstep(0.72, 0.8, big.g));
float rust = gouge * smoothstep(0.35, 0.75, fine.g) * saturate(0.4 + Damage);
c = lerp(c, c * 1.25 + 0.03, line_);
c = lerp(c, PrimerColor, gouge * 0.85);
c = lerp(c, RustColor * (0.6 + 0.8 * fine.b), rust);
float3 peel = F.Unpack(F.Read(PeelN, PeelNSampler, uv / 9.0, ux / 9.0, uy / 9.0));
OutN = normalize(float3(N.xy + peel.xy * Peel * (1 - gouge), N.z));
OutRough = saturate(lerp(max(RoughIn, 0.32), 0.85, max(rust, gouge * 0.6)) + 0.12 * sun);
// Sheet metal that has been folded loses its paint: first down to the primer, in the middle of the fold down to bare steel. Sound is 1 where nothing happened.
float torn = saturate((1 - Sound) * 1.25 - 0.55 * fine.r - 0.16);
float primed = smoothstep(0.0, 0.08, torn), steel = smoothstep(0.10, 0.24, torn);
c = lerp(lerp(c, PrimerColor, primed), float3(0.46, 0.45, 0.43) * (0.8 + 0.4 * fine.b), steel);
OutRough = lerp(lerp(OutRough, 0.8, primed), 0.42, steel);
OutMetal = steel;
OutCoat = Gloss * (1 - gouge) * (1 - primed) * (1 - 0.55 * sun) * lerp(0.5, 1.0, AO);
OutCoatRough = saturate(0.05 + 0.16 * line_ + 0.3 * sun + 0.06 * fine.b);
return c;
""")

# The same for the painted metal of a car that has a texture of its own: bumpers, wings, lamps.
kind('Torn', dict(
    Base='float3', RoughIn='float', MetalIn='float', Sound='float', P='float3', DX='float3', DY='float3', ProjN='float3', Masks1='Texture2D', PrimerColor='float3',
), dict(OutRough='float', OutMetal='float'), """
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
float3 fine = F.Read(Masks1, Masks1Sampler, uv / 31.0, ux / 31.0, uy / 31.0).rgb;
float torn = saturate((1 - Sound) * 1.25 - 0.55 * fine.r - 0.16);
float primed = smoothstep(0.0, 0.08, torn), steel = smoothstep(0.10, 0.24, torn);
OutRough = lerp(lerp(RoughIn, 0.8, primed), 0.42, steel);
OutMetal = lerp(MetalIn * (1 - primed), 1.0, steel);
return lerp(lerp(Base, PrimerColor, primed), float3(0.46, 0.45, 0.43) * (0.8 + 0.4 * fine.b), steel);
""")

# ---------------------------------------------------------------- tileable surfaces laid on by world position
LAYER = """
[branch] if (Weight{i} > 0.01)
{{
	[loop] for (int axis{i} = 0; axis{i} < 3; ++axis{i})
	{{
		float side = axis{i} == 0 ? blend.x : axis{i} == 1 ? blend.y : blend.z;
		[branch] if (side > 0.02)
		{{
			float2 uv = axis{i} == 0 ? float2(P.y, -P.z) : axis{i} == 1 ? float2(P.x, -P.z) : P.xy;
			float2 ux = axis{i} == 0 ? float2(DX.y, -DX.z) : axis{i} == 1 ? float2(DX.x, -DX.z) : DX.xy;
			float2 uy = axis{i} == 0 ? float2(DY.y, -DY.z) : axis{i} == 1 ? float2(DY.x, -DY.z) : DY.xy;
			uv /= Tile{i}.x; ux /= Tile{i}.x; uy /= Tile{i}.x;
			float3 w; float2 a, b, c;
			F.Hex(uv, Tile{i}.y, w, a, b, c);
			float3 n = F.Unpack(F.ReadHex(N{i}, N{i}Sampler, uv, ux, uy, w, a, b, c)) * float3(Tile{i}.zz, 1);
			float share = side * Weight{i};
			color += share * F.ReadHex(C{i}, C{i}Sampler, uv, ux, uy, w, a, b, c).rgb * Tint{i};
			orm += share * F.ReadHex(O{i}, O{i}Sampler, uv, ux, uy, w, a, b, c).rgb;
			float3 t = axis{i} == 0 ? float3(0, 1, 0) : float3(1, 0, 0);
			float3 s = axis{i} == 2 ? float3(0, 1, 0) : float3(0, 0, -1);
			bend += share * (t * n.x + s * n.y) / max(n.z, 0.2);
		}}
	}}
}}
"""


def layered(count):
    """Any number of layers. Weight<i> comes from vertex colours or from the landscape. Tile<i> = size in cm, 1 for random shifts (0 for bricks), relief."""
    inputs = dict(P='float3', DX='float3', DY='float3', VN='float3', Masks1='Texture2D', Contrast='float')
    for i in range(count):
        inputs.update({f'C{i}': 'Texture2D', f'N{i}': 'Texture2D', f'O{i}': 'Texture2D', f'Weight{i}In': 'float', f'Tile{i}': 'float3', f'Tint{i}': 'float3'})
    code = """
float3 blend = pow(abs(VN), 6);
blend = saturate(blend / dot(blend, 1) - 0.03);
blend /= dot(blend, 1);
// Edges between layers are broken up by noise instead of fading like fog.
float2 q = P.xy + P.z * float2(0.7, -0.6);
float2 qx = DX.xy + DX.z * float2(0.7, -0.6);
float2 qy = DY.xy + DY.z * float2(0.7, -0.6);
float rough1 = F.Read(Masks1, Masks1Sampler, q / 97.0, qx / 97.0, qy / 97.0).g;
float rough2 = F.Read(Masks1, Masks1Sampler, q / 411.0 + 0.5, qx / 411.0, qy / 411.0).g;
"""
    for i in range(count):
        code += f'float Weight{i} = pow(saturate(Weight{i}In * (0.55 + 0.9 * {"rough1" if i % 2 else "(1 - rough1)"} * 0.7 + 0.35 * {"rough2" if i % 3 else "(1 - rough2)"})), Contrast);\n'
    total = ' + '.join(f'Weight{i}' for i in range(count))
    code += f'float total = max({total}, 0.0001);\n' + ''.join(f'Weight{i} /= total;\n' for i in range(count))
    if count > 3:
        # Of twelve kinds of ground four or five lie on one spot with a few hundredths each, and each costs up to 27 reads of a picture. What is under 6 percent goes, the rest is full again.
        code += ''.join(f'Weight{i} = max(Weight{i} - 0.06, 0);\n' for i in range(count)) + f'total = max({total}, 0.0001);\n' + ''.join(f'Weight{i} /= total;\n' for i in range(count))
    code += 'float3 color = 0; float3 orm = 0; float3 bend = 0;\n' + ''.join(LAYER.format(i=i) for i in range(count))
    code += """
OutORM = orm;
OutN = normalize(VN + bend);
return color;
"""
    kind(f'Layered{count}', inputs, dict(OutORM='float3', OutN='float3'), code)
    return f'Layered{count}'


kind('Rise', dict(L='float3', AZ='float3', Boxed='float'), dict(), """
float tall = length(AZ) * 100;
return Boxed > 0.5 ? float2((L.z + 50) * 0.01 * tall, tall) : float2(0, 0);
""", result='float2')

# ---------------------------------------------------------------- a blind with a lamp somewhere behind it
kind('Behind', dict(P='float3', DX='float3', DY='float3', ProjN='float3', Rand='float', Uneven='float'), dict(), """
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
// Smooth and wider than a window: noise would look like clouds on the cloth.
float pool = 0.5 + 0.25 * cos(uv.x / 62.0 + Rand * 41.0) + 0.25 * cos(uv.y / 75.0 + Rand * 77.0);
// Bright where the lamp stands, dim towards the corners; oil lamp here, bulb there, one room far darker than the next.
float glow = (0.40 + 1.05 * smoothstep(0.05, 0.95, pool)) * (0.45 + 0.85 * frac(Rand * 5.3));
return lerp(float3(1, 1, 1), glow * lerp(float3(1.10, 0.90, 0.62), float3(0.96, 1.02, 1.12), frac(Rand * 9.1)), saturate(Uneven));
""")

# ---------------------------------------------------------------- a dirt road, drawn from where one stands on it
kind('Road', dict(
    UV='float2', UVX='float2', UVY='float2', P='float3', DX='float3', DY='float3', B='float', C='float', Place='float', Relief='float', Masks1='Texture2D',
), dict(OutC='float', OutRut='float', OutN='float3'), """
// UV: metres from the middle, half the width in metres; 1000 where no road is near (bc/slice.py, beside).
float u = UV.x, wide = UV.y;
float on = saturate((60 - wide) / 30);
OutC = C; OutRut = 0; OutN = 0;
[branch] if (on <= 0) return float3(B, B, B);
float2 q = P.xy, qx = DX.xy, qy = DY.xy;
float3 slow = F.Read(Masks1, Masks1Sampler, q / 3100.0, qx / 3100.0, qy / 3100.0).rgb - 0.5;
float3 patch = F.Read(Masks1, Masks1Sampler, q / 640.0 + 0.23, qx / 640.0, qy / 640.0).rgb;
float3 fine = F.Read(Masks1, Masks1Sampler, q / 83.0, qx / 83.0, qy / 83.0).rgb;
float away = abs(u) - wide;
float b = B, c = C;
if (Place < 0.5)
{
	// Wide streets are driven on both sides, narrow roads in one pair of ruts. A car of the time is 1.42 m from wheel to wheel.
	float two = step(3.3, wide);
	float lane = two * min(wide * 0.42, 2.7);
	float way = two > 0.5 && u < 0 ? -1.0 : 1.0;
	// Drivers weave in long, smooth bends; noise would make the ruts kink.
	float weave = 0.26 * sin(q.x / 1130.0 + q.y / 870.0) + 0.12 * sin(q.x / 410.0 - q.y / 530.0 + 1.7);
	float x = u * way - lane + weave + (fine.r - 0.5) * 0.04;
	float deep = 0, tilt = 0;
	[unroll] for (int i = 0; i < 4; ++i)
	{
		// Several cars, each a little beside the last; every track fades out and comes back.
		float2 car = i == 0 ? float2(0, 1) : i == 1 ? float2(0.24, 0.7) : i == 2 ? float2(-0.33, 0.6) : float2(0.62, 0.4);
		float at_ = x + car.x + 0.12 * i * sin(q.x / (700.0 + 160.0 * i) - q.y / (930.0 - 120.0 * i) + i * 2.1);
		float width = i == 0 ? 0.17 : 0.09;
		float d = (abs(at_) - 0.71) / width;
		float there = car.y * smoothstep(0.15, 0.6, (i & 1) != 0 ? patch.g : 1 - patch.r * 0.8);
		float g = exp(-d * d) * there;
		deep += g;
		tilt += g * -2 * d / width * (at_ < 0 ? -1.0 : 1.0) * way;
	}
	// A pixel wider than a rut sees none of it.
	float seen = saturate(1.4 - max(length(DX), length(DY)) / 14.0);
	float rut = saturate(deep) * on;
	// Wheels throw the stones out: they lie between the tracks and in a ridge along the edge.
	float ridgeAt = (away + 0.55 + slow.g * 0.6) / 0.34; float ridge = exp(-ridgeAt * ridgeAt);
	float sweptAt = (abs(x) - 0.71) / 0.5; float swept = exp(-sweptAt * sweptAt);
	float loose = saturate((0.10 + 0.45 * smoothstep(0.45, 0.95, patch.b) + 0.85 * ridge) * (1 - 0.9 * rut) * (1 - 0.6 * swept));
	b = lerp(b, 1.25 * loose, on);
	// Between the wheels a strip of oil and dung, dark and trodden; in the ruts fine pale dust.
	float middle = exp(-x * x / 0.10) * (0.35 + 0.65 * patch.g);
	c = lerp(c, 0.25 * rut * smoothstep(0.35, 0.8, patch.r) + 0.75 * middle + 0.6 * smoothstep(-0.35, 0.1, away + slow.r * 0.5), on);
	OutRut = rut;
	// From metres across the road to the axes of the world.
	float2 du = float2(UVX.x, UVY.x);
	float det = DX.x * DY.y - DX.y * DY.x;
	float2 across = abs(det) > 1e-9 ? float2(du.x * DY.y - du.y * DX.y, du.y * DX.x - du.x * DY.x) / det * 100 : float2(0, 0);
	across /= max(1, length(across));
	OutN = float3(across * tilt * Relief * seen * on, 0);
}
else if (Place < 1.5)
{
	// Soil trodden and blown onto the pavement, most of it along the road.
	// Layer C has no picture on a pavement: its amount falls from 0.9 at the kerb to 0.1 at the edge towards the houses (bc/slice.py, walks); 0 and 1 mean that nobody said. Earth creeps over that edge, in tongues.
	float inner = smoothstep(0.62, 1.0, (0.9 - C) / 0.8 + (patch.b - 0.5) * 0.5 + (fine.g - 0.5) * 0.16) * step(0.05, C);
	b = lerp(b, saturate(1.5 * smoothstep(0.75, 0.0, away + (patch.g - 0.5) * 0.8) + 1.4 * inner + 0.5 * smoothstep(0.7, 1.0, patch.r)), on);
	c = 0;
}
else
{
	// Beside the road nothing grows for a step or two, and further on in patches.
	b = lerp(b, max(b, 1.4 * smoothstep(2.1, 0.5, away + slow.r * 1.6 + (patch.g - 0.5) * 0.9)), on);
}
OutC = c;
return float3(b, b, b);
""")

# ---------------------------------------------------------------- cloth
kind('Cloth', dict(
    Tex='float3', Tint='float3', RoughIn='float', AO='float', N='float3', UV='float2', UVX='float2', UVY='float2', Weave='Texture2D', WeaveN='Texture2D', Masks1='Texture2D',
    Threads='float', WeaveDepth='float', Faded='float', Fuzz='float', Blood='float', Distance='float',
), dict(OutRough='float', OutN='float3', OutAO='float', OutFuzz='float'), """
float2 t = UV * Threads / 64.0;
float2 tx = UVX * Threads / 64.0;
float2 ty = UVY * Threads / 64.0;
float near = saturate(1.4 - Distance / 350.0);
// Threads finer than a pixel make ripples like watered silk: they fade out before.
near *= saturate(1.6 - 2.4 * max(length(tx), length(ty)) * 64.0);
float3 weave = lerp(float3(0.75, 0.5, 0.25), F.Read(Weave, WeaveSampler, t, tx, ty).rgb, near);
float3 weaveN = F.Unpack(F.Read(WeaveN, WeaveNSampler, t, tx, ty));
float3 stains = F.Read(Masks1, Masks1Sampler, UV * 1.7, UVX * 1.7, UVY * 1.7).rgb;
float3 c = Tex * Tint * (0.72 + 0.37 * weave.r) * (0.9 + 0.2 * weave.g);
float grey = dot(c, float3(0.2126, 0.7152, 0.0722));
c = lerp(c, lerp(grey.xxx, c, 0.7) * 1.15, Faded * (0.4 + 0.6 * stains.r));
float blood = smoothstep(1 - saturate(Blood) * 0.75, 1 - saturate(Blood) * 0.75 + 0.05, stains.r * 0.75 + stains.g * 0.25) * step(0.01, Blood);
c = lerp(c, float3(0.11, 0.006, 0.004), blood * 0.95);
OutRough = lerp(lerp(max(RoughIn, 0.7), 0.95, 0.3 * weave.b), 0.35, blood);
OutN = normalize(float3(N.xy + weaveN.xy * WeaveDepth * near, N.z));
OutAO = AO * lerp(1.0, 0.72 + 0.28 * weave.r, near);
OutFuzz = saturate(Fuzz * (1 - blood));
return c;
""")

# ---------------------------------------------------------------- skin
# Zones and lines of a face are laid out in units of half the distance between the pupils (about 3.2 cm), measured from the point between the eyes on the resting
# head: x to the side, z up. Checked against assets-src/characters: tip of the nose z -1.5, mouth -2.3, chin -3.5, ears x 2.8, corners of the eyes x 1.6.
FACE = """
struct FBCFace
{
	float Spot(float2 p, float2 at_, float2 size) { float2 d = (p - at_) / size; return exp(-dot(d, d)); }
	float Line(float d, float width) { d /= width; return exp(-d * d); }
	// Depth of the lines that age draws, 0 to 1. f: x is without sign, z is up. n: noise, so that no line is ruled.
	float Lines(float2 f, float n)
	{
		float h = 0;
		// Across the forehead.
		float w = smoothstep(0.95, 1.3, f.y) * smoothstep(2.7, 2.0, f.y) * smoothstep(1.9, 0.8, f.x);
		h += w * 0.55 * Line(abs(frac((f.y + 0.07 * f.x * f.x + 0.10 * n) / 0.37) - 0.5) * 2, 0.24);
		// Between the brows.
		h += 0.7 * Line(f.x - 0.26 - 0.05 * n, 0.045) * smoothstep(0.2, 0.45, f.y) * smoothstep(1.1, 0.8, f.y);
		// From the outer corner of the eye.
		float2 c = f - float2(1.66, -0.04);
		float r = length(c);
		float a = atan2(c.y, c.x);
		h += 0.6 * smoothstep(0.06, 0.2, r) * smoothstep(0.8, 0.3, r) * smoothstep(0.95, 0.55, abs(a)) * Line(abs(frac((a + 0.12 * n) / 0.33) - 0.5) * 2, 0.26);
		// Under the eye, and the fold of the upper lid.
		float2 e = (f - float2(0.98, 0.02)) / float2(1.0, 0.72);
		h += 0.55 * Line(length(e) - 0.80 - 0.06 * n, 0.05) * smoothstep(-0.12, -0.4, e.y);
		h += 0.65 * Line(length(e) - 0.66, 0.04) * smoothstep(0.15, 0.4, e.y);
		// From the wing of the nose past the mouth.
		float2 from = float2(0.60, -1.30);
		float2 along = float2(1.12, -2.35) - from;
		float t = saturate(dot(f - from, along) / dot(along, along));
		h += 0.8 * Line(length(f - from - along * t - float2(0.10 * sin(t * 3.1), 0)), 0.07) * smoothstep(1.0, 0.7, t);
		return h;
	}
};
FBCFace Face;
"""

kind('Skin', dict(
    Tex='float3', Tint='float3', RoughIn='float', AO='float', N='float3', UV='float2', UVX='float2', UVY='float2', PoresN='Texture2D', Masks1='Texture2D',
    PoreTile='float', PoreDepth='float', Sweat='float', Dirt='float', Blood='float', Wetness='float', DirtColor='float3', Distance='float', Relief='float',
    Pallor='float', Rest='float3', RestX='float3', RestY='float3', Wound0='float4', Wound1='float4', Wound2='float4',
    Eyes='float4', Zones='float', Age='float', Beard='float', LipCalm='float', Fuzz='float',
), dict(OutF0='float3', OutRough='float', OutRough2='float', OutN='float3', OutAO='float', OutThin='float', OutFuzz='float'), FACE + """
float near = saturate(1.5 - Distance / 260.0);
// Two sizes of pores, turned against each other, so that no pattern shows.
float2 fine2 = float2(UV.x * 0.82 - UV.y * 0.57, UV.x * 0.57 + UV.y * 0.82) * 2.3;
float2 fine2x = float2(UVX.x * 0.82 - UVX.y * 0.57, UVX.x * 0.57 + UVX.y * 0.82) * 2.3;
float2 fine2y = float2(UVY.x * 0.82 - UVY.y * 0.57, UVY.x * 0.57 + UVY.y * 0.82) * 2.3;
float3 pores = F.Unpack(F.Read(PoresN, PoresNSampler, UV * PoreTile, UVX * PoreTile, UVY * PoreTile));
float3 pores2 = F.Unpack(F.Read(PoresN, PoresNSampler, fine2 * PoreTile, fine2x * PoreTile, fine2y * PoreTile));
// A pore is 0.04 mm in the picture and a pixel of a portrait 0.5 mm: eight points and more fall into one, and nothing of the relief is left (its variance drops from 0.027 to
// 0.002). So the same skin once more, 2.4 times as large and faint: groups of pores that one just sees from a step away. Most of it goes into the gloss, not into the shape.
float2 grain = float2(UV.x * 0.36 + UV.y * 0.93, UV.y * 0.36 - UV.x * 0.93) * PoreTile * 0.42;
float2 grainX = float2(UVX.x * 0.36 + UVX.y * 0.93, UVX.y * 0.36 - UVX.x * 0.93) * PoreTile * 0.42;
float2 grainY = float2(UVY.x * 0.36 + UVY.y * 0.93, UVY.y * 0.36 - UVY.x * 0.93) * PoreTile * 0.42;
float3 folds = F.Unpack(F.Read(PoresN, PoresNSampler, grain, grainX, grainY));
folds.xy = float2(folds.x * 0.36 - folds.y * 0.93, folds.x * 0.93 + folds.y * 0.36);
float midway = saturate(1.5 - Distance / 700.0) * saturate(Relief);
float3 patches = F.Read(Masks1, Masks1Sampler, UV * 2.3, UVX * 2.3, UVY * 2.3).rgb;
float3 small = F.Read(Masks1, Masks1Sampler, UV * 9.7, UVX * 9.7, UVY * 9.7).rgb;
float3 c = Tex * Tint;

// Where on the face. Eyes: the point between them on the resting head and half their distance, in centimetres; 0 for hands and for people without it.
float face = step(0.5, Eyes.w);
float unit = max(Eyes.w, 0.5);
float3 f3 = (Rest - Eyes.xyz) / unit;
// Never quite symmetrical.
float2 f = float2(abs(f3.x + 0.05 * (patches.g - 0.5)), f3.z);
float front = face * smoothstep(-4.4, -3.9, f.y);
float nose = Face.Spot(f, float2(0, -1.42), float2(0.52, 0.42)) * front;
float cheek = Face.Spot(f, float2(1.35, -1.25), float2(0.72, 0.62)) * front;
float ear = smoothstep(2.35, 2.6, f.x) * smoothstep(-1.6, -1.1, f.y) * smoothstep(1.3, 0.9, f.y) * face;
float lid = Face.Spot(f, float2(0.98, 0.05), float2(0.80, 0.42)) * front;
float under = Face.Spot(f, float2(0.90, -0.52), float2(0.62, 0.24)) * front;
float brow = smoothstep(0.9, 1.5, f.y) * front;
float jaw = max(smoothstep(-1.75, -2.5, f.y) * smoothstep(-4.6, -3.9, f.y), Face.Spot(f, float2(0.35, -1.88), float2(0.6, 0.2))) * front;
float mouth = Face.Spot(f, float2(0, -2.34), float2(0.78, 0.30)) * front;

// Skin is not one colour: blood shows at nose, cheeks and ears, bone and fat on the forehead, veins under the eye, a shaved beard round the mouth.
float z_ = Zones * (0.65 + 0.7 * patches.r);
c *= lerp(float3(1, 1, 1), float3(1.10, 0.85, 0.80), z_ * saturate(nose * 0.9 + cheek * 0.75 * (0.5 + small.r)));
c *= lerp(float3(1, 1, 1), float3(1.12, 0.80, 0.75), z_ * ear);
c *= lerp(float3(1, 1, 1), float3(1.01, 1.0, 0.90), z_ * brow);
c *= lerp(float3(1, 1, 1), float3(0.86, 0.76, 0.78), z_ * lid);
c *= lerp(float3(1, 1, 1), float3(0.87, 0.80, 0.88), z_ * under);
// No skin is paler than about 0.4 in the sun. Painted faces are, and then they burn out.
float pale_ = dot(c, float3(0.2126, 0.7152, 0.0722));
c /= lerp(1.0, max(pale_ / 0.34, 1.0), 0.75);
float shaved = Beard * jaw * (1 - mouth) * (0.7 + 0.6 * small.g);
c *= lerp(float3(1, 1, 1), float3(0.74, 0.77, 0.83), saturate(shaved));
// Lips without paint are little redder than the cheek, and their edge is not a line.
float3 calm = lerp(c, dot(c, float3(0.2126, 0.7152, 0.0722)) * float3(1.36, 0.92, 0.80), 0.6);
c = lerp(c, calm, LipCalm * mouth);
// Freckles, capillaries, places that healed.
c *= 1 + (small.b - 0.5) * float3(0.10, 0.16, 0.18) * Zones;
c *= lerp(float3(1, 1, 1), float3(1.06, 0.95, 0.93), patches.r - 0.5);
// Pores are widest on the nose and the cheeks beside it, hardly there on lids and lips. Forehead and the skin round the eyes have fine lines instead.
float creased = saturate(brow * smoothstep(2.6, 1.8, f.y) + under + Face.Spot(f, float2(1.95, 0.0), float2(0.38, 0.5)) * front);
float coarse = lerp(0.5, saturate(0.40 + 0.60 * nose + 0.45 * cheek), front) * (1 - 0.9 * saturate(lid + mouth)) * (1 - 0.75 * creased);
float hole = saturate((1 - folds.z) * 9) * coarse * midway;
// Light that falls into a pore comes out redder.
c *= lerp(float3(1, 1, 1), float3(0.90, 0.81, 0.78), hole);

// Lines, as a height field on the resting head. Its slope is turned into the space of the picture by the derivatives of both.
float n1 = patches.b - 0.5;
float h0 = Face.Lines(f, n1);
float e_ = 0.012;
float2 grad = float2(Face.Lines(f + float2(e_, 0), n1) - h0, Face.Lines(f + float2(0, e_), n1) - h0) / e_ * (f3.x < 0 ? float2(-1, 1) : float2(1, 1));
float lined = front * Age * saturate(1.6 - Distance / 400.0);
float det = UVX.x * UVY.y - UVX.y * UVY.x;
float3 perU = abs(det) > 1e-14 ? (RestX * UVY.y - RestY * UVX.y) / det : 0;
float3 perV = abs(det) > 1e-14 ? (RestY * UVX.x - RestX * UVY.x) / det : 0;
float2 slope = float2(dot(grad, perU.xz) / max(length(perU), 0.001), dot(grad, perV.xz) / max(length(perV), 0.001)) * 0.02;
float crease = saturate(h0) * lined;
// Lines a millimetre and a half apart, drawn out sideways: the same relief, stretched. Only the slope across them counts.
float2 silk = float2(f3.x / 26.0, f3.z / 4.2);
float across = F.Unpack(F.Read(PoresN, PoresNSampler, silk, float2(RestX.x / 26.0, RestX.z / 4.2) / unit, float2(RestY.x / 26.0, RestY.z / 4.2) / unit)).y * creased * midway * (0.5 + 0.8 * Age);
float2 slopeFine = float2(perU.z / max(length(perU), 0.001), perV.z / max(length(perV), 0.001)) * across * 0.16;
c *= lerp(float3(1, 1, 1), float3(0.86, 0.74, 0.70), crease * 0.6);

c = lerp(c, c * float3(0.78, 0.86, 0.88), saturate(Pallor));
float dirt = saturate(Dirt * (0.15 + 0.75 * patches.g * small.g) + Dirt * (1 - AO) + Dirt * crease);
c = lerp(c, DirtColor * 0.6 + c * 0.4, dirt * 0.7);
float blood = smoothstep(1 - saturate(Blood) * 0.7, 1 - saturate(Blood) * 0.7 + 0.04, patches.r * 0.7 + patches.g * 0.3) * step(0.01, Blood);
// Wounds: place on the resting body in centimetres, and size. The edge is frayed by the same patches.
float fray = 0.5 + 0.9 * patches.g;
float hurt = max(max(saturate((Wound0.w * fray - distance(Rest, Wound0.xyz)) * 0.7), saturate((Wound1.w * fray - distance(Rest, Wound1.xyz)) * 0.7)), saturate((Wound2.w * fray - distance(Rest, Wound2.xyz)) * 0.7));
blood = max(blood, hurt * step(0.01, Wound0.w + Wound1.w + Wound2.w));
c = lerp(c, float3(0.16, 0.008, 0.005), blood * 0.9);

// Oil sits on nose, forehead and chin. Pores break the gloss up; without that skin is wax.
float oily = front * saturate(nose + 0.7 * brow * smoothstep(1.6, 0.4, f.x) + 0.5 * Face.Spot(f, float2(0, -3.3), float2(0.6, 0.4)) + 0.6 * lid);
float shine = saturate(max(Sweat * lerp(0.7, 1.3, oily), Wetness));
float pit = saturate((1 - pores.z) * 6) * near;
float r = lerp(RoughIn, RoughIn * 0.62, shine * (0.5 + 0.5 * patches.b)) * lerp(1.06, 0.86, oily) + 0.10 * (small.r - 0.5) + 0.12 * pit;
r = lerp(r, 0.30, 0.35 * mouth * (1 - LipCalm * 0.5));
r = lerp(lerp(r, 0.85, dirt), 0.28, blood);
// Relief too small for a pixel is roughness. Left out, skin turns to wax as one steps back.
float lost = smoothstep(0.5, 4.0, log2(max(max(length(UVX), length(UVY)) * PoreTile * 1024.0, 1.0)));
r += 0.16 * (hole - 0.12 * coarse * midway) + 0.05 * abs(across);
r = pow(pow(max(r, 0.05), 4) + 0.11 * PoreDepth * PoreDepth * lost * saturate(Relief), 0.25);
OutRough = clamp(r, 0.3, 1.0);
// Not below 0.24: a sharper second highlight turns cheeks into wax, most of all on dark skin, where nothing else is bright.
OutRough2 = clamp(r * 0.68 + 0.10 * (small.g - 0.5), 0.24, 1.0);
OutF0 = lerp(0.028, 0.035, saturate(AO)).xxx * lerp(0.4, 1.0, AO) * (1 - 0.45 * pit) * (1 - 0.5 * crease);
OutN = normalize(float3(N.xy + (pores.xy * (1 - 0.5 * mouth) + 0.45 * pores2.xy) * PoreDepth * near + folds.xy * coarse * PoreDepth * 0.42 * midway + slope * lined + slopeFine, N.z));
OutAO = AO * (1 - 0.35 * crease);
// Light goes furthest where flesh is thin.
OutThin = lerp(1.0, 1.4, saturate(ear + 0.5 * nose));
OutFuzz = Fuzz * (1 - mouth) * (1 - 0.7 * saturate(Wetness)) * lerp(1.0, 1.5, saturate(cheek + ear + 0.5 * jaw));
return c;
""")

# On an open street a face in the shade of an awning gets 5 to 10 percent of what one in the sun gets, measured in shots/hands_1/app1_mug.jpg: right for a street and too little for a story. Film
# people hold a white board beside the camera. This is that board: a third of ordinary shade, only within five to eight metres, from the front, on skin and eyes alone, and hardly any at night.
kind('FaceFill', dict(Albedo='float3', N='float3', V='float3', Depth='float', Eye='float', Night='float', On='float'), {}, """
float front = 0.30 + 0.70 * saturate(dot(normalize(N), normalize(V)));
float near = smoothstep(800.0, 500.0, Depth);
// As a share of what the lens is set to, so that it is as weak in a cellar as at noon.
return Albedo * front * near * lerp(0.34, 0.05, saturate(Night)) * On / max(Eye, 0.0000001);
""")

# ---------------------------------------------------------------- clothes of people
kind('Garment', dict(
    Tex='float3', Tint='float3', RoughIn='float', AO='float', N='float3', UV='float2', UVX='float2', UVY='float2', Weave='Texture2D', WeaveN='Texture2D', Masks1='Texture2D',
    Threads='float', WeaveDepth='float', Fuzz='float', Distance='float', Rest='float3', RestX='float3', RestY='float3', RestUp='float',
    Dirt='float', Blood='float', Wetness='float', DirtColor='float3', Wound0='float4', Wound1='float4', Wound2='float4',
), dict(OutF0='float3', OutRough='float', OutN='float3', OutAO='float', OutFuzz='float'), """
float2 t = UV * Threads / 64.0;
float2 tx = UVX * Threads / 64.0;
float2 ty = UVY * Threads / 64.0;
float near = saturate(1.4 - Distance / 350.0);
// Threads finer than a pixel make ripples like watered silk: they fade out before.
near *= saturate(1.6 - 2.4 * max(length(tx), length(ty)) * 64.0);
float3 weave = lerp(float3(0.75, 0.5, 0.25), F.Read(Weave, WeaveSampler, t, tx, ty).rgb, near);
float3 weaveN = F.Unpack(F.Read(WeaveN, WeaveNSampler, t, tx, ty));
// On the resting body, so that nothing swims when the person moves.
float2 q = float2(Rest.x + 0.6 * Rest.y, Rest.z + 0.3 * Rest.y);
float2 qx = float2(RestX.x + 0.6 * RestX.y, RestX.z + 0.3 * RestX.y);
float2 qy = float2(RestY.x + 0.6 * RestY.y, RestY.z + 0.3 * RestY.y);
float3 broad = F.Read(Masks1, Masks1Sampler, q / 61.0, qx / 61.0, qy / 61.0).rgb;
float3 grain = F.Read(Masks1, Masks1Sampler, q / 7.0 + 0.3, qx / 7.0, qy / 7.0).rgb;
float3 c = Tex * Tint * (0.86 + 0.19 * weave.r);

// Dust lies on shoulders, hats and laps and climbs up from the road; on an upright chest there is next to none. It is fine as flour: clouds of it read as mould.
float lies = saturate(RestUp) * saturate(RestUp);
float climbs = smoothstep(42, 3, Rest.z + 10 * (broad.g - 0.5));
float dust = saturate(Dirt * (0.05 + 0.75 * lies + 1.3 * climbs * climbs) * (0.75 + 0.5 * grain.g) * (0.8 + 0.4 * weave.b));
// Real dirt only comes with a hard life: above a third.
float grimy = saturate(Dirt - 0.3) * smoothstep(0.45, 0.85, broad.r * 0.6 + grain.r * 0.4);
c = lerp(c, DirtColor * 0.75, dust * 0.6);
c = lerp(c, c * float3(0.5, 0.42, 0.33) + DirtColor * 0.08, saturate(grimy * 1.3));
float r = max(RoughIn, 0.62);

float wet = saturate(Wetness);
c = lerp(c, c * 0.48, wet);
r = lerp(r, 0.34, wet * 0.8);
float fray = 0.5 + 0.9 * grain.g;
float hurt = max(max(saturate((Wound0.w * fray - distance(Rest, Wound0.xyz)) * 0.7), saturate((Wound1.w * fray - distance(Rest, Wound1.xyz)) * 0.7)), saturate((Wound2.w * fray - distance(Rest, Wound2.xyz)) * 0.7));
hurt *= saturate(Blood * 4);
c = lerp(c, float3(0.085, 0.006, 0.004), hurt * 0.95);
r = lerp(r, 0.32, hurt);

OutF0 = float3(0.035, 0.035, 0.035);
OutRough = saturate(r + 0.05 * (weave.b - 0.25));
OutN = normalize(float3(N.xy + weaveN.xy * WeaveDepth * near, N.z));
OutAO = AO * lerp(1.0, 0.78 + 0.22 * weave.r, near);
OutFuzz = saturate(Fuzz * (1 - wet) * (1 - hurt) + 0.5 * dust);
return c;
""")

# ---------------------------------------------------------------- hair on strips: each strip is split into single hairs
kind('Strand', dict(
    Tex='float4', Tint='float3', UV='float2', UVX='float2', UVY='float2', Strips='float', Hairs='float', RootAt='float', RootFade='float', Density='float', Painted='float', Masks1='Texture2D',
), dict(OutAlpha='float', OutRough='float', OutScatter='float'), """
float along = RootAt > 0.5 ? 1 - UV.y : UV.y;
float u = UV.x * Strips;
float strip = floor(u);
float x = frac(u);
float2 lock = F.Hash2(float2(strip + 3.7, 11.3));
// Hairs of a lock lean into each other towards the tip.
x = lerp(x, 0.5 + (x - 0.5) * 1.35, along) + 0.03 * sin(along * 7 + lock.x * 6.28);
float k = floor(x * Hairs);
float2 h = F.Hash2(float2(k + strip * 17.0, 5.1 + strip));
float d = abs(frac(x * Hairs) - 0.5 + (h.y - 0.5) * 0.35);
float half_ = lerp(0.40, 0.15, along * along) * (0.7 + 0.6 * h.x);
// Footprint of a pixel in hairs. Finer than a pixel: their mean cover instead of a pattern.
float foot = (abs(UVX.x) + abs(UVY.x)) * Strips * Hairs;
float soft = clamp(foot, 0.06, 1.0);
float line_ = lerp(smoothstep(half_ + soft * 0.5, half_ - soft * 0.5, d), half_ * 2, saturate(foot - 0.6));
float cover = Hairs > 1.5 ? line_ : 1;
// Every hair starts and ends somewhere else, so there is no edge where hair begins.
float start = RootFade > 0 ? smoothstep(0, max(RootFade, 0.001), along + (h.x - 0.6) * RootFade) : 1;
float stop = Hairs > 1.5 ? smoothstep(0, 0.12, 0.80 + 0.24 * h.y - along) : 1;
// Far away a strip is only a pixel wide and the gaps would thin the hair to nothing: there it closes again.
OutAlpha = saturate(Tex.a * lerp(cover * start * stop, 1.0, 0.8 * saturate(foot * 0.8 - 0.8)) * Density * (1 + 0.6 * saturate(foot * 0.5 - 0.5)));
// Painted: 1 the hair of assets-src/cast, 2 the hair of assets-src/characters.
// Hair whose picture already shows single hairs (1024 points across) is taken as it is. Smaller pictures average hair and gap to a third, below the threshold: there it closes.
float texels = 1024 * max(length(float2(UVX.x, UVY.x)), 0.25 * length(float2(UVX.y, UVY.y)));
if (Painted > 1.5) OutAlpha = saturate(Tex.a * Density * lerp(1.0, 2.4, smoothstep(1.0, 5.0, texels)));
// The picture has the single hairs already (assets-src/cast): cutting them a second time left half of the hair. Here only the closing when they get finer than a pixel.
else if (Painted > 0.5) OutAlpha = saturate(lerp(Tex.a, saturate(Tex.a * 2.4), saturate(foot * 0.5 - 0.5)) * Density);
OutRough = 0.85 + 0.3 * h.y;
OutScatter = 0.8 + 0.4 * h.x;
return Tex.rgb * Tint * (Painted > 0.5 ? 1.0 : (0.66 + 0.62 * h.x) * lerp(0.62, 1.08, saturate(along * 1.8)));
""")

# ---------------------------------------------------------------- eyes: the iris lies behind a clear dome
kind('Eye', dict(
    Tex='Texture2D', UV='float2', UVX='float2', UVY='float2', ViewT='float3', IrisRadius='float', IrisDepth='float', PupilScale='float', Limbus='float', IrisTint='float3', ScleraTint='float3', LidShade='float', TearLine='float', TearAt='float',
), dict(OutIris='float', OutRough='float', OutF0='float3', OutN='float3'), """
float2 d = UV - 0.5;
float l = length(d);
float iris = smoothstep(IrisRadius * 1.04, IrisRadius * 0.96, l);
// Bend the view as it enters the cornea and see where it meets the iris.
float3 v = normalize(ViewT);
float2 bent = -v.xy / max(v.z, 0.35) * 0.72;
float dome = saturate(1 - l * l / max(IrisRadius * IrisRadius, 0.0001));
float2 inside = d + bent * IrisDepth * dome;
float k = length(inside) / max(IrisRadius, 0.0001);
float2 pupil = inside * lerp(1.0 / max(PupilScale, 0.1), 1.0, saturate(k));
float2 at_ = 0.5 + lerp(d, pupil, iris);
float3 c = Tex.SampleGrad(TexSampler, at_, UVX, UVY).rgb;
float ring = smoothstep(IrisRadius * (1 - Limbus), IrisRadius, l) * smoothstep(IrisRadius * (1 + Limbus), IrisRadius, l);
c *= lerp(ScleraTint * lerp(1.0, 0.72, saturate((l - IrisRadius) * 2.2)), IrisTint, iris) * (1 - 0.75 * ring);
// The upper lid and its lashes throw a shadow that is too fine for shadow maps. Without it eyes stare.
c *= 1 - LidShade * smoothstep(IrisRadius * 0.35, IrisRadius * 1.9, -d.y);
OutIris = iris;
OutRough = lerp(0.12, 0.03, iris);
OutF0 = lerp(0.028, 0.025, iris).xxx;
OutN = normalize(float3(d / max(IrisRadius, 0.0001) * 0.32 * iris * step(l, IrisRadius), 1));
// Tears stand along the lower lid and mirror the sky as a thin bright line; the white above it is wet, not matt.
float tearAt = (d.y - IrisRadius * TearAt) / (IrisRadius * 0.09);
float tear = exp(-tearAt * tearAt) * smoothstep(IrisRadius * 2.6, IrisRadius * 1.6, abs(d.x)) * TearLine;
OutN = normalize(float3(OutN.x, OutN.y - 0.9 * tear, OutN.z));
OutRough = lerp(OutRough, 0.02, tear);
OutF0 = lerp(OutF0, 0.05, tear);
return c;
""")

# ---------------------------------------------------------------- leaves
kind('Leaf', dict(
    Tex='float3', VC='float4', Season='float', Deciduous='float', AutumnColor='float3', DryColor='float3', Dry='float', AO='float', Facing='float', Translucency='float', TransTint='float3', InstanceRandom='float', Hue='float',
), dict(OutTrans='float3', OutAO='float'), """
// VC: R bend, G phase per limb and spray, B open sky, A flutter. Season: 0 spring, 1 summer, 2 autumn, 3 winter.
float own = frac(VC.g * 3.7 + InstanceRandom);
float3 c = Tex * lerp(float3(0.86, 0.9, 0.8), float3(1.14, 1.08, 1.05), own);
// The green of the trees is the one the owner likes (PLAYTEST, what people liked): nothing is added to it here.
c = lerp(c, c * float3(1.08, 1.1, 0.72), saturate(1 - Season) * 0.6);
float grey = dot(c, float3(0.2126, 0.7152, 0.0722));
// In May last year's straw stands in new grass. Only what has the colour of straw turns, no petal and no green leaf; by July it is all straw again.
float2 hue = c.gb / max(c.r, 0.001);
float straw = smoothstep(0.62, 0.76, hue.x) * smoothstep(0.93, 0.87, hue.x) * smoothstep(0.12, 0.24, hue.y);
c = lerp(c, grey * float3(0.86, 1.14, 0.42), straw * 0.65 * saturate(1.4 - Season) * saturate(1 - Dry) * saturate(Hue));
float turn = saturate((Season - 1.45 - 0.5 * own) * 2.2) * Deciduous;
c = lerp(c, AutumnColor * grey * 4.5, turn * 0.85);
c = lerp(c, DryColor * grey * 4.0, saturate(Dry + max(Season - 2.4, 0) * 0.8 * own * Deciduous) * 0.8);
OutAO = AO * lerp(0.35, 1.0, VC.b);
OutTrans = c * TransTint * Translucency * lerp(0.5, 1.0, VC.b);
return lerp(c, c * float3(1.06, 1.08, 1.04), step(Facing, 0));
""")
kind('Wind', dict(
    VC='float4', WP='float3', Origin='float3', Time='float', Wind='float', Gust='float', Direction='float3', Bend='float', Flutter='float', InstanceRandom='float', SnowCover='float',
), dict(), """
// Gusts travel across the land, so neighbouring trees move one after another.
float3 dir = normalize(Direction + float3(0.0001, 0, 0));
float along = dot(Origin.xy, dir.xy);
float wave = sin(Time * 0.9 - along * 0.0011) * 0.5 + 0.5;
float push = Wind * (0.35 + 0.65 * wave) + Gust * smoothstep(0.55, 1.0, sin(Time * 0.37 - along * 0.0007) * 0.5 + 0.5);
float phase = VC.g * 6.2832 + InstanceRandom * 17.0;
float height = max(WP.z - Origin.z, 0);
float sway = VC.r * VC.r * Bend * (push * 0.55 + push * 0.4 * sin(Time * 1.7 + phase) + 0.06 * sin(Time * 0.8 + phase));
float3 o = dir * sway;
o.xy += float2(-dir.y, dir.x) * sway * 0.35 * sin(Time * 1.31 + phase * 1.7);
// A branch swings on an arc, it does not stretch.
o.z -= dot(o.xy, o.xy) / max(2 * height, 200.0);
// Snow presses down what is no higher than a man's chest: grass and weeds, not trees.
float load_ = saturate(SnowCover) * VC.r * VC.r * saturate(1.6 - height / 100.0);
o += float3(dir.xy * 0.35, -0.45) * height * load_;
float shake = VC.a * Flutter * (0.12 + push) * (1 - 0.7 * load_);
o += shake * float3(sin(Time * 9.1 + phase * 5 + WP.x * 0.11), sin(Time * 7.7 + phase * 3 + WP.y * 0.13), 0.7 * sin(Time * 11.3 + phase * 7 + WP.z * 0.09));
return o;
""")

# ---------------------------------------------------------------- a lit room behind a pane that nobody can enter
kind('Room', dict(
    UV='float2', ViewT='float3', Seed='float', Night='float', Depth='float', LitShare='float', Curtain='float', Warm='float3', Nits='float',
    P='float3', DX='float3', DY='float3', ProjN='float3', Masks1='Texture2D',
), dict(OutEmissive='float3', OutN='float3', OutRough='float'), """
float2 h = F.Hash2(float2(floor(Seed * 977.0), 3.1));
float2 k = F.Hash2(float2(floor(Seed * 977.0), 7.7));
float lit = step(h.x, LitShare) * Night;
float3 v = normalize(ViewT);
// The pane is the front of a box of size 1 x 1 x Depth. Walk the view to the nearest wall.
float3 ray = float3(-v.x, -v.y, -max(v.z, 0.05));
float3 start = float3(frac(UV), 0);
float3 to = float3(ray.x > 0 ? 1 - start.x : start.x, ray.y > 0 ? 1 - start.y : start.y, Depth) / max(abs(ray), 0.0001);
float t = min(to.x, min(to.y, to.z));
float3 hit = start + ray * t;
float back = step(to.z, min(to.x, to.y));
float floor_ = (1 - back) * step(to.y, to.x) * step(0, ray.y);
float ceiling = (1 - back) * step(to.y, to.x) * step(ray.y, 0);
float3 paper = lerp(float3(0.42, 0.31, 0.2), float3(0.24, 0.3, 0.26), k.x) * (0.85 + 0.15 * step(0.5, frac(hit.x * 9 + hit.z * 9)));
float3 c = lerp(paper, float3(0.16, 0.09, 0.05), floor_);
c = lerp(c, float3(0.6, 0.56, 0.48), ceiling);
// Something stands against the back wall.
c *= 1 - 0.7 * back * step(abs(hit.x - k.x), 0.16 + 0.1 * h.y) * step(0.42 + 0.3 * k.y, hit.y);
float3 lamp = float3(0.5, 0.16, -Depth * 0.5);
float3 toLamp = hit - lamp;
float fall = 0.35 / (0.12 + dot(toLamp, toLamp));
float curtain = Curtain * step(k.y, 0.75) * smoothstep(0.08 + 0.3 * h.y, 0.02 + 0.3 * h.y, min(start.x, 1 - start.x)) ;
float folds = 0.75 + 0.25 * sin(start.x * 95 + sin(start.y * 6) * 0.6);
// A roller blind, let down as far as whoever lives there likes. No two in a row are the same.
float drop = k.x < 0.7 ? 0.08 + 0.62 * frac(h.y * 7.31 + k.y) : 0;
float blind = Curtain * smoothstep(drop + 0.006, drop, start.y) * step(0.001, drop);
float3 cloth = lerp(float3(0.62, 0.52, 0.36) * folds, float3(0.5, 0.44, 0.3) * (0.94 + 0.06 * sin(start.x * 3.1)), blind);
float hung = max(curtain, blind);
float3 seen = lerp(c * fall, cloth * 0.5, hung);
OutEmissive = seen * Warm * lit * Nits;
// Drawn glass is never flat and no sash hangs true, so each pane shows another piece of the sky, bent.
float2 at_, ax, ay;
F.Plane(P, DX, DY, ProjN, at_, ax, ay);
float3 bend = F.Read(Masks1, Masks1Sampler, at_ / 170.0 + h, ax / 170.0, ay / 170.0).rgb;
float3 film = F.Read(Masks1, Masks1Sampler, at_ / 61.0 + k, ax / 61.0, ay / 61.0).rgb;
OutN = normalize(float3((h - 0.5) * 0.022 + (bend.rg - 0.5) * 0.045, 1));
OutRough = saturate(0.035 + 0.16 * smoothstep(0.55, 0.95, film.g));
float dust = 0.10 * smoothstep(0.4, 0.9, film.g) + 0.10 * smoothstep(0.8, 1.0, start.y);
return lerp(lerp(c * 0.05, cloth * 0.85, hung), float3(0.3, 0.25, 0.18), dust);
""")

# ---------------------------------------------------------------- dirty window glass
kind('Glass', dict(
    P='float3', DX='float3', DY='float3', ProjN='float3', Masks1='Texture2D', Masks2='Texture2D', Dirt='float', Smears='float', Rain='float', Wetness='float', Sheltered='float', DustColor='float3', Time='float',
    Low='float3', High='float3', Ahead='float', OnCar='float',
), dict(OutRough='float', OutDirt='float', OutN='float3'), """
float2 uv, ux, uy;
F.Plane(P, DX, DY, ProjN, uv, ux, uy);
float3 big = F.Read(Masks1, Masks1Sampler, uv / 90.0, ux / 90.0, uy / 90.0).rgb;
float3 runs = F.Read(Masks2, Masks2Sampler, uv / 120.0, ux / 120.0, uy / 120.0).rgb;
float wet = saturate(Wetness * (1 - Sheltered));
// A thin veil, nearly even. The masks hold every value equally often, so any threshold on them would draw a map of islands.
float film = 0.42 + 0.14 * (big.r - 0.5) + 0.20 * (big.b - 0.5) + 0.10 * runs.g + 0.08 * runs.b;
// Cloth never reaches the frame: dirt stays along the edges, most of all below. Known where the pane is a part of its own (Low and High are its corners, in cm).
float3 size = High - Low;
float3 side = min(P - Low, High - P);
float across = abs(ProjN.x) > abs(ProjN.y) ? side.y : side.x;
float pane = smoothstep(18.0, 30.0, size.z) * step(abs(ProjN.z), 0.8);
float ragged = 0.7 + 0.6 * big.b;
float rim = max(exp(-max(min(across, High.z - P.z), 0) / (1.6 * ragged)), 1.2 * exp(-max(P.z - Low.z, 0) / (3.5 * ragged)));
film += 0.9 * rim * pane;
// One wiper, hung from the top in front of the driver. It clears a fan and leaves a line of dirt where it turns.
float screen = OnCar * step(-45.0, Ahead) * step(0.5, abs(ProjN.x)) * step(60.0, size.y) * pane;
float2 arm = float2(P.y - lerp(Low.y, High.y, 0.27), High.z + 1.0 - P.z);
float reach = length(arm);
float turn = abs(atan2(arm.x, max(arm.y, 0.001)));
float blade = min(size.z * 0.9, 27.0);
float swept = smoothstep(4.0, 5.5, reach) * smoothstep(blade + 0.5, blade - 0.5, reach) * smoothstep(1.12, 1.07, turn);
float ridge = smoothstep(1.3, 0.2, abs(reach - blade)) * step(turn, 1.12) + smoothstep(0.06, 0.01, abs(turn - 1.12)) * step(5.0, reach) * step(reach, blade);
film = lerp(film, film * 0.18 + 0.05 * saturate(sin(reach * 9.0) * 0.5 + 0.5) * big.b, swept * screen) + 0.35 * saturate(ridge) * screen * ragged;
// Drawn glass of the period is never quite flat.
float2 wave = (F.Read(Masks1, Masks1Sampler, uv / 260.0, ux / 260.0, uy / 260.0).rg - 0.5) * 0.035;
float2 g = uv / 1.6;
float2 cell = F.Hash2(floor(g));
float2 d = frac(g) - 0.5 - (cell - 0.5) * 0.5;
float drop = smoothstep(0.32, 0.1, length(d)) * step(cell.x, wet * 0.6) * step(length(ux), 0.35);
OutN = normalize(float3(wave + d * drop * 2.2, 1));
OutRough = saturate(0.02 + 0.09 * Smears * big.r * (1 - wet) + 0.05 * runs.r);
OutDirt = saturate(Dirt * film) * (1 - 0.6 * wet);
return DustColor * (0.92 + 0.16 * big.b);
""")

# ---------------------------------------------------------------- one colour for each instance, packed into a number: 0 none, else rrggbb + 1
kind('Unpack', dict(V='float'), dict(), """
if (V < 0.5) return float3(1, 1, 1);
float c = V - 1.0;
float r = floor(c / 65536.0);
float g = floor((c - r * 65536.0) / 256.0);
float b = c - r * 65536.0 - g * 256.0;
float3 v = float3(r, g, b) / 255.0;
return lerp(v / 12.92, pow((v + 0.055) / 1.055, 2.4), step(0.04045, v));
""")

# ---------------------------------------------------------------- boxes: no board, stone or sill has a razor's edge
# L: place inside of the unit box, -50 to 50. AX AY AZ: its axes in the world, as long as its scale.
# Wood grows along a board. Our pictures of wood have the grain from left to right, and laid on in the space of the world every post, jamb and table leg had it across.
kind('Grain', dict(P='float3', DX='float3', DY='float3', VN='float3', AX='float3', AY='float3', AZ='float3', Grain='float'), dict(OutDX='float3', OutDY='float3', OutVN='float3', OutTurn='float'), """
float3 size = max(float3(length(AX), length(AY), length(AZ)), 0.0001);
float most = max(size.x, max(size.y, size.z));
float middle = size.x + size.y + size.z - most - min(size.x, min(size.y, size.z));
float3 along = abs(most == size.x ? AX / size.x : most == size.y ? AY / size.y : AZ / size.z);
float3 a = abs(VN);
// 1: x and y change places, 2: y and z, 3: x and z. The same choice of plane as in Plane().
float turn = a.z > max(a.x, a.y) ? (along.y > along.x ? 1 : 0) : a.x > a.y ? (along.z > along.y ? 2 : 0) : (along.z > along.x ? 3 : 0);
// Only what is a board or a post, in metres: not a floor, not a wall.
turn = Grain > 0.5 && middle < 0.6 && most > 1.5 * middle ? turn : 0;
OutTurn = turn;
OutDX = turn < 0.5 ? DX : turn < 1.5 ? DX.yxz : turn < 2.5 ? DX.xzy : DX.zyx;
OutDY = turn < 0.5 ? DY : turn < 1.5 ? DY.yxz : turn < 2.5 ? DY.xzy : DY.zyx;
OutVN = turn < 0.5 ? VN : turn < 1.5 ? VN.yxz : turn < 2.5 ? VN.xzy : VN.zyx;
return turn < 0.5 ? P : turn < 1.5 ? P.yxz : turn < 2.5 ? P.xzy : P.zyx;
""")

kind('GrainBack', dict(N='float3', Turn='float'), {}, """
return Turn < 0.5 ? N : Turn < 1.5 ? N.yxz : Turn < 2.5 ? N.xzy : N.zyx;
""")

kind('BoxEdge', dict(
    N='float3', VN='float3', L='float3', AX='float3', AY='float3', AZ='float3', P='float3', DX='float3', DY='float3', Radius='float', Wear='float', Masks1='Texture2D', Color='float3', Rough='float',
), dict(OutN='float3', OutRough='float'), """
float3 size = max(float3(length(AX), length(AY), length(AZ)), 0.0001);
float3 gap = max(50 - abs(L), 0) * size;
float2 uv, ux, uy;
F.Plane(P, DX, DY, VN, uv, ux, uy);
float3 chips = F.Read(Masks1, Masks1Sampler, uv / 37.0, ux / 37.0, uy / 37.0).rgb;
// Thin boards keep most of their face.
float3 r = min(Radius * (0.45 + 1.1 * chips.g), 22 * size);
float3 w = saturate(1 - gap / max(r, 0.01));
float3 turned = AX / size.x * (L.x < 0 ? -1 : 1) * w.x + AY / size.y * (L.y < 0 ? -1 : 1) * w.y + AZ / size.z * (L.z < 0 ? -1 : 1) * w.z;
// Narrower than a pixel: gone, or it would sparkle.
float seen = saturate(2 - 2 * max(length(DX), length(DY)) / max(Radius, 0.01));
OutN = normalize(N + (normalize(turned + VN * 0.001) - VN) * seen);
float edge = saturate(w.x + w.y + w.z - 1) * seen * Wear * smoothstep(0.35, 0.7, chips.r);
OutRough = lerp(Rough, max(Rough, 0.7), edge);
return Color * (1 + 0.55 * edge);
""")

# ---------------------------------------------------------------- pages of signs: one picture for sixty signs, each instance shows its own piece
kind('Page', dict(
    Color='Texture2D', Orm='Texture2D', Rect='float4', L='float3', AX='float3', AY='float3', AZ='float3', VN='float3', P='float3', DX='float3', DY='float3', Masks1='Texture2D', Wear='float', Texels='float', BackColor='float3',
), dict(OutRough='float', OutMetal='float', OutMask='float'), """
float3 size = max(float3(length(AX), length(AY), length(AZ)), 0.0001);
float3 off = L.x * AX + L.y * AY + L.z * AZ;
// Right and up as somebody sees them who stands in front of this face.
bool flat_ = abs(VN.z) > 0.9;
// The box's own up, so that the name on a door leans with its car.
float3 up = flat_ ? AX / size.x : AZ / size.z;
float3 right = normalize(cross(up, -VN));
up = cross(-VN, right);
float wide = 100 * (abs(dot(AX, right)) + abs(dot(AY, right)) + abs(dot(AZ, right)));
float tall = 100 * (abs(dot(AX, up)) + abs(dot(AY, up)) + abs(dot(AZ, up)));
float2 t = float2(dot(off, right) / max(wide, 0.01) + 0.5, 0.5 - dot(off, up) / max(tall, 0.01));
float2 span = Rect.zw - Rect.xy;
float2 inset = 0.75 / max(Texels, 1.0);
float2 uv = clamp(Rect.xy + saturate(t) * span, Rect.xy + inset, Rect.zw - inset);
float2 ux = float2(dot(DX, right) / max(wide, 0.01), -dot(DX, up) / max(tall, 0.01)) * span;
float2 uy = float2(dot(DY, right) / max(wide, 0.01), -dot(DY, up) / max(tall, 0.01)) * span;
float4 art = Color.SampleGrad(ColorSampler, uv, ux, uy);
float3 orm = Orm.SampleGrad(OrmSampler, uv, ux, uy).rgb;
// Only the broad faces are painted.
float deep = 100 * (abs(dot(AX, VN)) + abs(dot(AY, VN)) + abs(dot(AZ, VN)));
float face = step(deep, min(wide, tall) + 0.01);
float2 q, qx, qy;
F.Plane(P, DX, DY, VN, q, qx, qy);
float3 old = F.Read(Masks1, Masks1Sampler, q / 71.0, qx / 71.0, qy / 71.0).rgb;
float3 fine = F.Read(Masks1, Masks1Sampler, q / 13.0, qx / 13.0, qy / 13.0).rgb;
// Rust starts at the rim and at the nails.
float rim = min(min(t.x, 1 - t.x) * wide, min(t.y, 1 - t.y) * tall);
float bad = saturate(Wear * 1.5 * smoothstep(0.52, 0.72, old.g * 0.7 + fine.g * 0.3 + 0.22 * saturate(1 - rim / 6.0)));
OutMask = face > 0.5 ? art.a * (1 - bad) : 0;
OutRough = lerp(lerp(0.6, orm.g, face), 0.9, bad);
OutMetal = orm.b * face * (1 - bad);
return lerp(lerp(BackColor, art.rgb, face), float3(0.15, 0.06, 0.025) * (0.6 + 0.8 * fine.b), bad);
""")

LAYERED_MESH = layered(3)
LAYERED_LAND = layered(12)
