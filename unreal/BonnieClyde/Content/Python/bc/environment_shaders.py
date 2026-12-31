"""Shader code of the sky and weather materials, used by environment.py inside Custom nodes. Metres unless a name says cm; light in lux and cd/m2.
assets-src/environment/check_shaders.py compiles every snippet without Unreal."""

# Helper functions inside a struct: a Custom node may not declare plain functions. SH = (centre x, y, height of the camera, size), 0 size = no map.
SHELTER = '''
struct FShelter { float Top(Texture2D T, SamplerState S, float4 SH, float2 P) {
  if (SH.w <= 0) return -100000;
  float2 D = (P - SH.xy) / SH.w;
  if (max(abs(D.x), abs(D.y)) > 0.49) return -100000;
  return SH.z - Texture2DSampleLevel(T, S, float2(0.5 + D.y, 0.5 - D.x), 0).r * 0.01; } } Roof;
'''

# (inputs, output size, code). Input kinds: 1 2 3 4 floats, 't2' and 't3' textures.
MOON_AND_STARLIGHT = ([('CamVec', 3), ('Moon', 4), ('Sun', 4), ('Sky', 4), ('MoonTex', 't2'), ('MilkyTex', 't2')], 3, '''
float3 R = -normalize(CamVec);
float SL = sin(Sky.y), CL = cos(Sky.y);
float3 Pole = float3(CL, 0, SL);
float Air = 1 / (max(R.z, 0) + 0.05);
float3 Through = exp(-float3(0.055, 0.12, 0.27) * Air) * smoothstep(-0.02, 0.01, R.z);
float3 Out = 0;
// ---- moon: 0.52 degrees across, lit by the real sun. Lommel-Seeliger, because dust does not darken towards the limb.
float3 M = normalize(Moon.xyz);
const float Size = 0.00452;
if (dot(R, M) > 0.99997)
{
  float3 Right = normalize(cross(Pole, M)), Up = cross(M, Right);
  float2 P = float2(dot(R, Right), dot(R, Up)) / Size;
  float R2 = dot(P, P), Mu = sqrt(saturate(1 - R2));
  float3 N = Right * P.x + Up * P.y - M * Mu;
  float Mu0 = saturate(dot(N, normalize(Sun.xyz)));
  float Albedo = Texture2DSampleLevel(MoonTex, MoonTexSampler, float2(0.5 + P.x * 0.5, 0.5 - P.y * 0.5), 0).r;
  float Edge = 1 - smoothstep(0.94, 1.02, sqrt(R2));
  Out += Albedo * Edge * (2 * Mu0 / max(Mu0 + Mu, 0.02) * 4200 * float3(1.04, 1.0, 0.93) + 2.2 * float3(0.8, 0.95, 1.2)) * Through;
}
// ---- the Milky Way, and the glow of the upper air that is there on the darkest night
if (Sky.w > 0.001)
{
  float Dec = asin(clamp(dot(R, Pole), -1, 1));
  float Hour = atan2(-R.y, R.z * CL - R.x * SL);
  float RA = (Sky.x - Hour) / 6.2831853;
  float3 Milky = Texture2DSampleLevel(MilkyTex, MilkyTexSampler, float2(RA - floor(RA), 0.5 - Dec / 3.14159265), 0).rgb;
  Out += (Milky * 0.0011 + float3(0.00042, 0.00050, 0.00052) * (1 + 1.2 * saturate(1 - R.z))) * Through * Sky.w;
}
return Out;
''')

# UV0 corner, UV1 (log10 lux / 10 + 1, red), UV2 (green, blue). Returns light, and coverage in w.
STAR = ([('CamVec', 3), ('Corner', 2), ('A', 2), ('B', 2), ('PixelAngle', 1), ('Haze', 1), ('Seconds', 1)], 4, '''
float3 R = -normalize(CamVec);
float D = length(Corner * 2 - 1) * 0.0022 / max(PixelAngle, 0.00005);
float Lux = pow(10, (A.x - 1) * 10);
float Air = 1 / (max(R.z, 0) + 0.05);
float3 Through = exp(-(float3(0.055, 0.12, 0.27) + Haze * 0.1) * Air) * smoothstep(0, 0.02, R.z);
float Shake = 1 + 0.35 * saturate(Air * 0.18) * sin(Seconds * (17 + 9 * frac(A.x * 971)) + A.x * 5113);
float Core = exp(-D * D / 0.605) / (3.80 * PixelAngle * PixelAngle);
return float4(float3(A.y, B.x, B.y) * Through * (Lux * Core * Shake), D < 1.35 ? 1 : 0);
''')

# P: world position in cm. Returns extinction per metre, conservative density, glow of lightning, ambient occlusion.
# Ice clouds at nine kilometres, painted on the dome behind the heaps: thin streaks along the high wind, in patches, most days and never many. Air = the light of the sky there.
CIRRUS = ([('CamVec', 3), ('Air', 3), ('Cover', 1), ('Storm', 1), ('Noise', 't3')], 3, '''
float3 R = -normalize(CamVec);
if (R.z < 0.04) return Air;
float2 P = R.xy / (R.z + 0.05) * 9000;
float2 Q = float2(dot(P, float2(0.42, 0.91)), dot(P, float2(-0.91, 0.42)));
float3 Wide = Texture3DSampleLevel(Noise, NoiseSampler, float3(Q / float2(76800, 38400), 0.63), 0).rgb;
float3 Hair = Texture3DSampleLevel(Noise, NoiseSampler, float3((Q + (Wide.yz - 0.5) * float2(9000, 5000)) / float2(38400, 4800), 0.17), 0).rgb;
float Thin = smoothstep(0.45, 0.8, Wide.x) * smoothstep(0.25, 1.0, Hair.x * 0.6 + Hair.y * 0.4);
Thin *= 0.42 * smoothstep(0.04, 0.3, R.z) * (1 - saturate(Storm)) * (1 - smoothstep(0.7, 0.95, Cover));
return lerp(Air, dot(Air, float3(0.2126, 0.7152, 0.0722)) * float3(2.15, 2.1, 2.05), Thin);
''')

CLOUD = ([('Pcm', 3), ('Cover', 1), ('Storm', 1), ('Base', 1), ('Drift', 4), ('FA', 4), ('FAS', 4), ('FB', 4), ('FBS', 4), ('Flash', 4), ('Noise', 't3')], 4, '''
float3 P = Pcm * 0.01;
float H = P.z - Base;
// How far under each of two fronts. Written out twice: this file's code goes into many small shaders of the cloud pass, so it stays plain, without structs and loops.
float2 BehindAB = float2(dot(FA.xy - P.xy, FA.zw), dot(FB.xy - P.xy, FB.zw));
float2 AsideAB = float2(abs(dot(P.xy - FA.xy, float2(-FA.w, FA.z))), abs(dot(P.xy - FB.xy, float2(-FB.w, FB.z))));
float2 DeepAB = float2(FAS.y, FBS.y), BroadAB = float2(FAS.x, FBS.x);
float2 LeadAB = float2(FAS.z, FBS.z) * smoothstep(-3400.0, -500.0, BehindAB) * (1 - smoothstep(DeepAB - 200, DeepAB + 1200, BehindAB)) * (1 - smoothstep(BroadAB - 200, BroadAB + 1300, AsideAB));
float A = LeadAB.x, B = LeadAB.y;
float Wet = max(A, B), Tower = max(A * FAS.w, B * FBS.w);
float Cov = max(saturate(Cover), Wet);
// Fair weather heaps are a few hundred metres high, decks are flat, thunderheads reach the top of the layer.
if (H < 0 || H > 1700 + 4800 * Tower) return float4(0, 0, 0, 1);
float2 Q = P.xy + Drift.xy;
float2 Region = Texture3DSampleLevel(Noise, NoiseSampler, float3(Q / 9600, 0.37), 0).rg;
float Field = Region.x;
// A fair sky is no even flock: here a clear lane, there a crowd, and in the crowd a few heaps that stand twice as high as the rest. Decks and fronts stay closed.
float Fair = (1 - smoothstep(0.62, 0.85, Cov)) * (1 - saturate(Wet * 3));
Cov = saturate(Cov * lerp(1, lerp(0.35, 1.35, smoothstep(0.3, 0.72, Region.y)), Fair));
float Top = lerp(lerp(420, 1100, saturate(Cov * 2)), 1700, smoothstep(0.7, 1, Cov)) * lerp(1, lerp(0.7, 1.5, smoothstep(0.55, 0.85, Field)), Fair);
Top = min(Top, 1700) + 4800 * Tower;
if (H > Top) return float4(0, 0, 0, 1);
float K = H / Top;
// Bent before it is read, or heaps are rounded boxes with straight sides. Periods divide 9600, where the drift starts again.
float2 Bend = (Texture3DSampleLevel(Noise, NoiseSampler, float3(Q / 2400, P.z / 2400 + 0.21), 0).gb - 0.5) * 500 * lerp(0.55, 1, smoothstep(0, 0.25, K));
float Heap = Texture3DSampleLevel(Noise, NoiseSampler, float3((Q + Bend) / 3200, P.z / 3200), 0).r;
float Lump = saturate(Field * 0.55 + Heap * 0.62);
// Anvil: the top of a storm spreads.
Cov = saturate(Cov + Tower * 0.15 * smoothstep(0.75, 0.95, K));
// The heart of a heap is tall and its rim low: a dome on a flat base.
float Heart = saturate((Lump - (1 - Cov) * 0.94) / max(0.18, Cov * 0.8));
float Dome = lerp(lerp(0.35, 1.0, sqrt(Heart)), 1.0, Tower);
float D = saturate(Heart * 1.35 * smoothstep(0, 0.035, K) * (1 - smoothstep(lerp(0.55, 0.8, Tower), 1.0, K / Dome)));
if (D <= 0) return float4(0, 0, 0, 1);
float Coarse = Texture3DSampleLevel(Noise, NoiseSampler, float3(Q / 960, P.z / 960 + Drift.z), 0).g;
float2 Fine = Texture3DSampleLevel(Noise, NoiseSampler, float3(Q / 384, P.z / 384 + Drift.z * 2 + 0.4), 0).ba;
float Bite = Coarse * 0.5 + dot(Fine, float2(0.32, 0.18));
// Thin outside, so that an edge is some eighty metres deep and not one step of the ray.
// The base is where rising air reaches its dew point: level, and less frayed than the sides.
float E = saturate((D - (1 - Bite) * 0.42 * lerp(0.45, 1, smoothstep(0, 0.2, K)) * (1 - D * 0.9)) / 0.75);
float Ext = E * lerp(0.02, 0.06, saturate(Tower + K * 0.4)) * lerp(1, 1.35, Storm);
float3 To = (P - Flash.xyz) / 900;
float Glow = Flash.w * Ext * 26000 * exp(-dot(To, To));
return float4(Ext, D, Glow, lerp(0.8, 1, K));
''')

# The wall of soil, the curtain of rain and the funnel: marched inside a box, against the depth of the scene. Returns premultiplied light and coverage.
FRONT = ([('Pcm', 3), ('Ccm', 3), ('SceneZ', 1), ('PixelZ', 1), ('Side', 1), ('Edge', 4), ('Size', 4), ('Look', 4), ('SunColour', 4), ('SkyColour', 4), ('Sun', 4), ('Flash', 4), ('Seconds', 1), ('Noise', 't3')], 4, '''
if (Side > 0) return 0;  // only the far faces draw, so that it works from inside as well
struct FFront {
  float4 Edge, Size, Look; float Seconds; Texture3D N; SamplerState S;
  float3 Tex(float3 P) { return Texture3DSampleLevel(N, S, P, 0).rgb; }
  // Metres inside the front, negative outside. Q = (behind the edge, aside, above ground).
  float Wall(float3 Q) {
    float T = Seconds / 3600;
    // Billows climb the face and roll forward over its foot.
    float3 W = float3(Q.x, Q.y, Q.z);
    float Big = Tex(W / 960 + float3(-4 * T, 2 * T, -8 * T)).r;
    float Mid = Tex(W / 320 + float3(-14 * T, 0, -30 * T)).g;
    float Small = Tex(W / 96 + float3(-50 * T, 0, -110 * T)).g;
    float K = saturate(Q.z / Size.z);
    float Face = Q.x + 70 * sin(K * 3.0) - 190 * K * K * K + (Big - 0.5) * 270 + (Mid - 0.45) * 130 + (Small - 0.45) * 34;
    float Roof = Size.z * (0.74 + 0.46 * Big) + (Mid - 0.45) * 160 + (Small - 0.45) * 40 - Q.z;
    float Ends = Size.x - abs(Q.y) + (Big - 0.5) * 500;
    return min(min(Face, Roof), min(Ends, Size.y - Q.x)); }
  // T: metres from the eye, Up: how steeply it looks. Along the side of a front all of its soft edge lies in three degrees of the picture: so the edge grows with the way, and rain never hangs
  // from the zenith.
  float Curtain(float3 Q, float Away, float Up) {
    float T = Seconds / 3600;
    float Broad = Tex(float3(Q.xy / 1920, 0.2)).r;
    float Fine = Tex(float3(Q.x / 480 + 6 * T, Q.y / 480, Q.z / 4800 + 40 * T)).g;
    float Soft = smoothstep(-200, 260, Q.x) * smoothstep(0, 500, Size.y - Q.x) * smoothstep(0, max(350, 0.42 * Away), Size.x - abs(Q.y)) * smoothstep(0.80, 0.12, Up) * smoothstep(0, 120, Size.z - Q.z + 60);
    return Soft * saturate(Broad * 1.5 - 0.35) * (0.35 + 1.1 * Fine); }
  float Funnel(float3 Q) {
    float K = saturate(Q.z / Size.z);
    float2 C = float2(420, 0) + float2(sin(K * 5 + Seconds * 0.23), cos(K * 4 + Seconds * 0.17)) * 34 * K + float2(-150, 60) * K * K;
    float2 D = Q.xy - C; float L = length(D);
    float Turn = atan2(D.y, D.x) / 6.2831853;
    float3 W = float3(Turn * 2 + Seconds * 0.35 - K * 1.5, L / 180, Q.z / 420 - Seconds * 0.05);
    float Rough = Tex(W).g - 0.45;
    float Pipe = 9 + 26 * K + 250 * pow(K, 3.2) + Rough * (16 + 70 * K) - L;
    float Debris = (1 - saturate(Q.z / 85)) * (48 + Rough * 90) - L * 0.75 - Q.z * 0.15;
    return max(Pipe, Debris); } } F;
F.Edge = Edge; F.Size = Size; F.Look = Look; F.Seconds = Seconds; F.N = Noise; F.S = NoiseSampler;
float3 Ro = Ccm * 0.01, V = (Pcm - Ccm) * 0.01;
float Far = length(V); float3 Rd = V / max(Far, 0.001);
float End = min(Far, SceneZ * 0.01 * Far / max(PixelZ * 0.01, 0.001));
// Into the frame of the front.
float2 Dir = Edge.zw; float2 Rel = Edge.xy - Ro.xy;
float3 O = float3(dot(Rel, Dir), dot(Ro.xy - Edge.xy, float2(-Dir.y, Dir.x)), Ro.z - Size.w);
float3 Q = float3(-dot(Rd.xy, Dir), dot(Rd.xy, float2(-Dir.y, Dir.x)), Rd.z);
float3 Lo = float3(Look.x == 2 ? 0 : -260, -Size.x, -80), Hi = float3(Size.y, Size.x, Size.z * 1.35);
float3 Inv = 1 / (Q + step(abs(Q), 0.00001) * 0.00003);
float3 T0 = (Lo - O) * Inv, T1 = (Hi - O) * Inv; float3 Near3 = min(T0, T1), Far3 = max(T0, T1);
float T = max(0, max(Near3.x, max(Near3.y, Near3.z))); End = min(End, min(Far3.x, min(Far3.y, Far3.z)));
if (End <= T) return 0;
float3 S3 = float3(-dot(Sun.xy, Dir), dot(Sun.xy, float2(-Dir.y, Dir.x)), Sun.z);
int Steps = (int)Look.z; float Dither = InterleavedGradientNoise(Parameters.SvPosition.xy, View.StateFrameIndexMod8);
float Cos = dot(Rd, Sun.xyz); float G = Look.x == 1 ? 0.7 : 0.45;
float Phase = (1 - G * G) / (12.566 * pow(max(1 + G * G - 2 * G * Cos, 0.02), 1.5)) * 0.6 + 0.4 / 12.566;
float Left = 1; float3 Light = 0;
if (Look.x == 1)
{
  float Ds = (End - T) / Steps; T += Ds * Dither;
  LOOP for (int I = 0; I < Steps; ++I, T += Ds)
  {
    float3 P = O + Q * T; float Den = 0.0024 * Look.y * F.Curtain(P, T, Rd.z);
    float Gone = 1 - exp(-Den * Ds); float K = saturate(P.z / Size.z);
    Light += Left * Gone * (SunColour.rgb * Phase * 0.5 * (0.3 + 0.7 * K) + SkyColour.rgb * (0.30 + 0.35 * (1 - K)));
    Left *= 1 - Gone;
  }
}
else
{
  // Stride towards the surface while outside, then short steps inside.
  float Start = T; T += Dither * 14;
  LOOP for (int I = 0; I < Steps; ++I)
  {
    if (T >= End || Left < 0.012) break;
    float3 P = O + Q * T; float D = Look.x == 2 ? F.Funnel(P) : F.Wall(P);
    if (D < 0) { T += max(-D * 0.62, 3 + (T - Start) * 0.004); continue; }
    float Ds = lerp(5, 34, 1 - Left) * (1 + T * 0.0006); float Den = 0.055 * saturate(D / 22 + 0.06) * smoothstep(0, 0.5, Look.y);
    float Gone = 1 - exp(-Den * Ds);
    float3 PS = P + S3 * 38; float D1 = Look.x == 2 ? F.Funnel(PS) : F.Wall(PS); float3 PT = P + S3 * 130; float D2 = Look.x == 2 ? F.Funnel(PT) : F.Wall(PT);
    float Lit = exp(-0.030 * max(D1, 0) - 0.010 * max(D2, 0)); float K = saturate(P.z / Size.z);
    // Fine pale silt rides high, black topsoil fills the foot.
    float3 Soil = Look.x == 2 ? float3(0.30, 0.25, 0.20) : lerp(float3(0.24, 0.145, 0.080), float3(0.66, 0.44, 0.26), saturate(K * 1.25 + 0.12));
    float Open = (0.22 + 0.78 * K) * exp(-0.012 * max(D, 0));
    // Light that has bounced inside the soil comes out brown, so the shaded side is not blue.
    Light += Left * Gone * Soil * (SunColour.rgb * (Lit * Phase * 2.2 + 0.010 * K) + SkyColour.rgb * float3(1.35, 0.95, 0.58) * Open);
    Left *= 1 - Gone; T += Ds;
  }
}
float3 FlashTo = float3(Flash.xy - Ro.xy, 0); Light += (1 - Left) * Flash.w * 60 / (1 + dot(FlashTo, FlashTo) / 1000000);
// Clear air in front of a far wall. Inside the front (Look.w falls to 0) the fog takes over.
float Air = 1 - exp(-T / 30000); Light = lerp(Light, SkyColour.rgb * 1.1 * (1 - Left), Air);
return float4(Light, 1 - Left) * Look.w;
''')

# Vertex shader. Local: position of the vertex in the mesh, cm; the mesh stands unrotated at the camera. Returns how far to move it, cm.
DROPS = ([('Local', 3), ('Corner', 2), ('A', 2), ('B', 2), ('Camera', 4), ('Travel', 4), ('Velocity', 4), ('Drop', 4), ('SH', 4), ('Roofs', 't2')], 3, SHELTER + '''
const float Cube = 20;
float3 P = float3(A, B.x) * Cube + Travel.xyz - Camera.xyz;
P = (frac(P / Cube) - 0.5) * Cube;
float3 W = Camera.xyz + P;
if (B.y > Drop.y || W.z < Roof.Top(Roofs, RoofsSampler, SH, W.xy) - 0.1) return -Local;
float Away = max(length(P), 0.3);
float3 Axis = normalize(Velocity.xyz), To = P / Away;
float Long = 0.16, Wide = 0.0011;
if (Drop.x == 1)
{
  // Flakes tumble on their way down.
  float Turn = B.y * 40 + Travel.z * 1.7; P.xy += float2(sin(Turn), cos(Turn * 0.8)) * 0.12;
  Axis = normalize(cross(To, float3(0.3, 0.7, 0.1))); Long = Wide = 0.006 + 0.005 * frac(B.y * 91);
}
else if (Drop.x == 2) { Long = 0.05 + 0.12 * frac(B.y * 57); Wide = 0.0014; P.z = P.z * 0.35 - 0.6; }
// Never thinner than a pixel: the opacity makes up for it.
float Seen = max(Wide, Away * 0.0008); if (Drop.x == 1) Long = Seen;
float3 Side = normalize(cross(Axis, To) + float3(0.00001, 0, 0));
return (P + Side * ((Corner.x - 0.5) * Seen) + Axis * ((Corner.y - 0.5) * Long)) * 100 - Local;
''')
DROP_OPACITY = ([('Corner', 2), ('B', 2), ('PixelZ', 1), ('Drop', 4)], 1, '''
float Away = max(PixelZ * 0.01, 0.3);
float2 D = abs(Corner * 2 - 1);
float Wide = Drop.x == 0 ? 0.0011 : Drop.x == 1 ? 0.008 : 0.0014;
float Thin = saturate(Wide / max(Wide, Away * 0.0008));
float Round = Drop.x == 1 ? saturate(1.6 - 1.6 * length(D)) : (1 - D.x * D.x) * saturate((1 - D.y) * 3);
float Strength = Drop.x == 0 ? 0.42 : Drop.x == 1 ? 0.95 : 0.55;
return Round * Thin * Strength * smoothstep(0.3, 0.9, Away) * (1 - smoothstep(7, 9.8, Away));
''')
SPLASHES = ([('Local', 3), ('Corner', 2), ('A', 2), ('B', 2), ('Camera', 4), ('Drop', 4), ('SH', 4), ('Seconds', 1), ('Roofs', 't2')], 3, SHELTER + '''
const float Cube = 20;
float Clock = Seconds * 3.2 + B.y * 97; float Turn = floor(Clock), Age = frac(Clock);
float2 Spot = frac(A + frac(float2(0.7548, 0.5698) * Turn + B.xy)) * Cube - Camera.xy;
Spot = (frac(Spot / Cube) - 0.5) * Cube;
float Top = Roof.Top(Roofs, RoofsSampler, SH, Camera.xy + Spot);
float3 P = float3(Spot, Top - Camera.z);
if (SH.w <= 0 || frac(B.y * 31) > Drop.y || Age > 0.55 || abs(P.z) > 14) return -Local;
float Grow = sqrt(Age / 0.55); float Away = max(length(P), 0.3);
float Half = max(0.007 + 0.030 * Grow, Away * 0.0009); float3 To = P / Away;
float3 Side = normalize(cross(float3(0, 0, 1), To) + float3(0.00001, 0, 0));
return (P + Side * ((Corner.x - 0.5) * 2 * Half) + float3(0, 0, 1) * (Corner.y * Half * 1.1 + 0.004)) * 100 - Local;
''')
SPLASH_OPACITY = ([('Corner', 2), ('B', 2), ('PixelZ', 1), ('Seconds', 1)], 1, '''
float Age = saturate(frac(Seconds * 3.2 + B.y * 97) / 0.55);
float2 D = float2(Corner.x * 2 - 1, Corner.y);
// A crown: a thin bowl that opens and falls apart into beads.
float Bowl = abs(D.x) - lerp(0.25, 0.85, saturate(D.y * 1.4));
float Ring = saturate(1 - abs(Bowl) * 5) * saturate(1.2 - D.y * lerp(1, 2.2, Age));
float Beads = 0.55 + 0.45 * sin(D.x * 23 + B.y * 50);
return saturate(Ring * Beads + saturate(1 - length(D) * 2.6) * 0.5) * (1 - Age) * 0.55 * (1 - smoothstep(7, 9.8, PixelZ * 0.01));
''')

# Screen position with the shimmer of hot ground added. Only near the horizon, far away, low down.
HEAT = ([('UV', 2), ('SceneZ', 1), ('CamVec', 3), ('Seconds', 1)], 2, '''
float Far = SceneZ * 0.01; float3 R = -normalize(CamVec);
float Low = exp(-R.z * R.z * 700) * smoothstep(60, 500, Far);
float2 A = UV * float2(90, 260); float T = Seconds;
float2 W = float2(sin(A.y + T * 5.1 + sin(A.x * 0.7 + T * 1.3) * 2), sin(A.y * 1.7 - T * 6.3 + sin(A.x * 1.1 - T) * 2));
float2 Moved = UV + W * float2(0.00055, 0.0011) * Low;
return clamp(Moved, View.BufferBilinearUVMinMax.xy, View.BufferBilinearUVMinMax.zw);
''')

# What weather does to a surface. Returns through extra outputs. Up: z of the vertex normal in the world; N: normal in tangent space.
SURFACE = ([('Colour', 3), ('Rough', 1), ('N', 3), ('Porosity', 1), ('Height', 1), ('Pcm', 3), ('Nw', 3), ('SH', 4), ('Wetness', 1), ('Puddles', 1), ('Rain', 1), ('SnowCover', 1), ('SettledDust', 1), ('Wind', 4), ('Seconds', 1), ('Noise', 't3'), ('Roofs', 't2')], 3, SHELTER + '''
struct FRipple { float2 Hash(float2 P) { P = frac(P * float2(0.1031, 0.1030)); P += dot(P, P.yx + 33.33); return frac((P.x + P.y) * P); }
  // Rings from drops, one in each cell of a grid.
  float2 Rings(float2 P, float Seconds, float Rain) { float2 Cell = floor(P), F = P - Cell, Out = 0;
    for (int Y = -1; Y <= 1; ++Y) for (int X = -1; X <= 1; ++X) { float2 C = Cell + float2(X, Y); float2 H = Hash(C); float Clock = Seconds * 1.35 + H.x * 7; float2 H2 = Hash(C + floor(Clock) * 7.13);
      if (H2.x > Rain) continue; float2 D = F - float2(X, Y) - H2; float L = length(D), Age = frac(Clock), Front = L - Age * 1.1;
      Out += D / max(L, 0.02) * sin(clamp(Front * 34, -9.42, 9.42)) * (1 - Age) * (1 - Age) * step(abs(Front), 0.277); } return Out; } } Ripple;
float3 P = Pcm * 0.01; float Up = Nw.z;
float Open = 0;
Open += smoothstep(-0.45, -0.15, P.z - Roof.Top(Roofs, RoofsSampler, SH, P.xy + float2(0.35, 0.2)));
Open += smoothstep(-0.45, -0.15, P.z - Roof.Top(Roofs, RoofsSampler, SH, P.xy + float2(-0.2, 0.35)));
Open += smoothstep(-0.45, -0.15, P.z - Roof.Top(Roofs, RoofsSampler, SH, P.xy + float2(-0.35, -0.2)));
Open += smoothstep(-0.45, -0.15, P.z - Roof.Top(Roofs, RoofsSampler, SH, P.xy + float2(0.2, -0.35)));
Open *= 0.25;
float Wide = Texture3DSample(Noise, NoiseSampler, float3(P.xy / 17, 0.13)).r, Close = Texture3DSample(Noise, NoiseSampler, float3(P.xy / 2.3, P.z / 2.3)).g;
float3 C = Colour, Nt = N; float Ro = Rough;
// ---- soil from the storms: on top of things and on the side the wind came from
float Facing = saturate(-dot(Nw.xy, Wind.xy));
float Dust = SettledDust * Open * saturate(smoothstep(0.35, 0.9, Up + (Wide - 0.5) * 0.5) + Facing * 0.35) * saturate(0.55 + Close * 0.7 + (0.5 - Height) * 0.8);
C = lerp(C, float3(0.33, 0.215, 0.125) * (0.85 + 0.3 * Close), Dust * 0.92); Ro = lerp(Ro, 0.95, Dust); Nt = normalize(lerp(Nt, float3(0, 0, 1), Dust * 0.6));
// ---- water (Lagarde): soaked pores darken, a film on top smooths. Walls get less than the ground.
float Wet = saturate(Wetness * Open * lerp(0.35, 1, saturate(Up * 1.2)) * lerp(0.75, 1.15, Wide));
float Pool = Puddles * Open * smoothstep(0.96, 0.992, Up) * smoothstep(0.50, 0.66, Wide * 0.62 + (1 - Height) * 0.42) * step(0.3, Porosity + 0.25);
C *= lerp(1, lerp(0.88, 0.42, Porosity), max(Wet, Pool)); Ro = lerp(Ro, lerp(Ro * 0.55, 0.16, Wet), Wet * lerp(1, 0.6, Porosity));
Ro = lerp(Ro, 0.035, Pool); Nt = normalize(lerp(Nt, float3(0, 0, 1), Pool * 0.96));
if (Rain * Pool > 0.01) { float2 R = Ripple.Rings(P.xy * 3.1, Seconds, Rain) + Ripple.Rings(P.xy * 4.7 + 11.3, Seconds * 1.13, Rain) * 0.7; Nt = normalize(Nt + float3(R * 0.16 * Pool, 0)); }
// ---- snow: first in the hollows and on flat ground, then everywhere that is not steep
float Lies = smoothstep(0.50, 0.80, Up + (Wide - 0.5) * 0.35); float Snow = Open * Lies * smoothstep(0, 0.35, SnowCover * 1.35 - (Height * 0.4 + Close * 0.45) * (1 - SnowCover * 0.6));
C = lerp(C, float3(0.80, 0.84, 0.90), Snow); Ro = lerp(Ro, 0.72, Snow); Nt = normalize(lerp(Nt, float3((Close - 0.5) * 0.25, (Wide - 0.5) * 0.25, 1), Snow));
OutRough = Ro; OutNormal = Nt; OutWet = max(Wet, Pool) * (1 - Snow); OutSnow = Snow;
return C;
''')
SURFACE_OUTPUTS = [('OutRough', 1), ('OutNormal', 3), ('OutWet', 1), ('OutSnow', 1)]
