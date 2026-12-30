"""Two years of weather from BCClimate.cpp, compiled without Unreal: how often each kind comes, and that nothing jumps. python assets-src/environment/check_climate.py"""
import os, subprocess, tempfile
H = os.path.dirname(os.path.abspath(__file__)); S = os.path.join(H, '..', '..', 'unreal', 'BonnieClyde', 'Source', 'BCEnvironment'); exe = os.path.join(tempfile.mkdtemp(), 'climate')
subprocess.run(['g++', '-std=c++20', '-O1', '-Wall', '-Wextra', '-Wshadow', '-I' + H + '/shim', '-I' + S + '/Public', '-I' + S + '/Private', '-o', exe, H + '/shim/climate_main.cpp'], check=True)
raise SystemExit(subprocess.run([exe]).returncode)
