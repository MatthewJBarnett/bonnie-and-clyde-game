"""Compiles every snippet of bc/environment_shaders.py with Slang, wrapped as Unreal wraps a Custom node. Needs: pip install slangpy"""
import os, sys, importlib.util, tempfile, slangpy as spy
f = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc', 'environment_shaders.py')
m = importlib.util.module_from_spec(s := importlib.util.spec_from_file_location('sh', f)); s.loader.exec_module(m)
HEAD = '''#define LOOP [loop]
#define Texture2DSampleLevel(T, S, U, L) T.SampleLevel(S, U, L)
#define Texture3DSampleLevel(T, S, U, L) T.SampleLevel(S, U, L)
#define Texture3DSample(T, S, U) T.Sample(S, U)
struct FView { uint StateFrameIndexMod8; float4 BufferBilinearUVMinMax; }; ConstantBuffer<FView> View;
struct FPar { float4 SvPosition; };
float InterleavedGradientNoise(float2 P, float F) { P += F * 5.588238; return frac(52.9829189 * frac(dot(P, float2(0.06711056, 0.00583715)))); }
'''
F = lambda k: f'float{k}' if k in (2, 3, 4) else 'float'; bad = 0; tmp = tempfile.mkdtemp()
dev = spy.create_device(type=spy.DeviceType.cpu, include_paths=[tmp]) if hasattr(spy, 'create_device') else spy.Device(type=spy.DeviceType.cpu)
for name in [n for n in dir(m) if isinstance(getattr(m, n), tuple)]:
    ins, out, code = getattr(m, name); extra = m.SURFACE_OUTPUTS if name == 'SURFACE' else []; args = ['FPar Parameters']; glob = ''; calls = ['P']
    for n, k in ins:
        if str(k).startswith('t'): t = 'Texture3D' if k == 't3' else 'Texture2D'; args += [f'{t} {n}', f'SamplerState {n}Sampler']; glob += f'{t} g{n}; SamplerState g{n}S;\n'; calls += [f'g{n}', f'g{n}S']
        else: args.append(f'{F(k)} {n}'); glob += f'uniform {F(k)} g{n};\n'; calls.append('g' + n)
    decl = ''
    for n, k in extra: args.append(f'inout {F(k)} {n}'); decl += f'{F(k)} {n} = 0; '; calls.append(n)
    src = HEAD + glob + f'{F(out)} Fn({", ".join(args)}) {{ {code} }}\n[shader("fragment")] float4 main(float4 Sv : SV_Position) : SV_Target {{ FPar P; P.SvPosition = Sv; {decl} {F(out)} R = Fn({", ".join(calls)}); return R.x' + (''.join(f' + {n}{".x" if k > 1 else ""}' for n, k in extra)) + '; }\n'
    p = os.path.join(tmp, name + '.slang'); open(p, 'w').write(src)
    try: dev.load_program(p, ['main']); print('ok  ', name)
    except Exception as e: bad += 1; print('FAIL', name, str(e)[:1800])
sys.exit(bad)
