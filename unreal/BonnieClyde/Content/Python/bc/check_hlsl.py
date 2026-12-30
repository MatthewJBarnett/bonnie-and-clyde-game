"""Compiles every snippet of material_hlsl.py without Unreal: python Content/Python/bc/check_hlsl.py  (needs: pip install slangpy)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import material_hlsl as M  # noqa: E402

try:
    import slangpy as spy
except ImportError:
    sys.exit('pip install slangpy')


def program(name, k):
    """The same function that Unreal writes around the code of a Custom node."""
    a, use, globals_ = [], [], []
    for i, t in k['inputs'].items():
        if t == 'Texture2D':
            globals_ += [f'Texture2D g_{i};', f'SamplerState g_{i}S;']
            a += [f'Texture2D {i}', f'SamplerState {i}Sampler']
            use += [f'g_{i}', f'g_{i}S']
        else:
            globals_.append(f'uniform {t} g_{i};')
            a.append(f'{t} {i}')
            use.append(f'g_{i}')
    declare, total = [], ['float4(r, 0)' if k['result'] == 'float3' else 'r.xxxx']
    for i, t in k['outputs'].items():
        a.append(f'inout {t} {i}')
        declare.append(f'{t} o_{i} = 0;')
        use.append(f'o_{i}')
        total.append(f'float4(o_{i}, 0)' if t == 'float3' else f'(float4)o_{i}')
    text = '\n'.join(globals_) + f"\n{k['result']} CustomExpression0({', '.join(a)})\n{{\n{k['code']}\n}}\n"
    text += f"RWStructuredBuffer<float4> result;\n[shader(\"compute\")] [numthreads(1,1,1)] void main(uint3 id : SV_DispatchThreadID)\n{{\n{' '.join(declare)}\n{k['result']} r = CustomExpression0({', '.join(use)});\nresult[0] = {' + '.join(total)};\n}}\n"
    return text


def main():
    device = spy.create_device(type=spy.DeviceType.cpu) if os.environ.get('BC_SLANG_CPU') else spy.create_device()
    bad = 0
    for name, k in M.KIND.items():
        try:
            module = device.load_module_from_source('m_' + name, program(name, k))
            device.link_program([module], [module.entry_point('main')])
            print('ok  ', name, len(k['inputs']), 'inputs')
        except Exception as e:
            bad += 1
            print('FAIL', name, str(e)[:3000])
    sys.exit(bad)


if __name__ == '__main__':
    main()
