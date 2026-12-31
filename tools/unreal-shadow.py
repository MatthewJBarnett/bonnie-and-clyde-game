#!/usr/bin/env python3
"""A local name that hides a member of its class is an error for our compiler (31 December 2026: `First` in BCUISubsystem.cpp stopped a whole state).

  python3 tools/unreal-shadow.py [BCUI]     from the root; without a name: all modules, about ten seconds

Known and harmless, eight of them on 31 December: Role (private in AActor) twice, IsLampOn (static), GrowCell, OnOrderPartner, Create twice, Film."""
import re,glob,sys
R='unreal/BonnieClyde/Source/'
eng={'ABCVehicle':'Controller Owner Instigator Tags Children RootComponent Role InputComponent PlayerState LastHitBy CustomTimeDilation Layers'.split(),
 'UBCVehicleMovementComponent':'Velocity UpdatedComponent UpdatedPrimitive Mass Wheels WheelSetups EngineSetup SteeringSetup Tags PVehicleOutput IdleBrakeInput bReverseAsBrake RawThrottleInput ThrottleInput BrakeInput SteeringInput'.split(),
 'ABCPlayerCameraManager':'PCOwner ViewTarget Owner Tags DefaultFOV CameraStyle PendingViewTarget Children'.split(),'ABCNPCCharacter':'Controller Mesh Owner Tags Children Instigator'.split()}
mem={}
for h in glob.glob(R+'**/*.h',recursive=True):
    s=re.sub(r'//.*|/\*.*?\*/','',open(h).read(),flags=re.S if 0 else 0); s=re.sub(r'/\*.*?\*/','',s,flags=re.S)
    for m in re.finditer(r'\bclass\s+(?:\w+_API\s+)?(\w+)[^;{]*\{',s):
        d=0;i=m.end()-1
        for j in range(i,len(s)):
            d+=(s[j]=='{')-(s[j]=='}')
            if d==0: break
        body=s[i+1:j]; f=set()
        while '{' in body:
            b2=re.sub(r'\{[^{}]*\}',';',body)
            if b2==body: break
            body=b2
        body=re.sub(r'^\s*#.*$','',body,flags=re.M); body=re.sub(r'\b(public|private|protected)\s*:','',body)
        for st in body.split(';'):
            st=re.sub(r'UPROPERTY\([^)]*(\([^)]*\)[^)]*)*\)','',st).split('=')[0].strip()
            if '(' in st: continue
            q=re.search(r'[\w>\*&]\s+\*?&?(\w+)\s*(\[[^\]]*\]\s*)*(:\s*\d+)?$',st)
            if q: f.add(q[1])
        mem.setdefault(m[1],set()).update(f)
bad=0
D=re.compile(r'(?:^|[;{}(\n])\s*((?:static\s+|constexpr\s+|const\s+)*(?!return\b|else\b|case\b|delete\b|new\b|goto\b|using\b|typename\b)[A-Za-z_][\w:]*(?:<[^;=(){}]*>)?(?:\s+const)?\s*[\*&]?\s*[\s\*&](\w+))\s*(?==(?!=)|;|\(|\{|\[|:(?!:)|,)')
for c in sorted(set(glob.glob(R+(sys.argv[1]+'/' if len(sys.argv)>1 else '')+'**/*.cpp',recursive=True))):
    s=re.sub(r'//.*','',open(c).read()); s=re.sub(r'"(\\.|[^"\\\n])*"','""',s)
    for m in re.finditer(r'^(?=\S)[^\n;#]*?\b(\w+)::(~?\w+)\(([^\n]*)\)[^\n;]*\n(?:\s+[:,][^\n]*\n)*\{\n(.*?)^\}',s,flags=re.S|re.M):
        F=mem.get(m[1],set())|set(eng.get(m[1],[]))
        for q in list(D.finditer(m[4]))+[None]:
            if q and q[2] in F: bad+=1; print(c.split('/')[-1],m[1]+'::'+m[2],'|',q[1].strip()[:90])
        for q in re.findall(r'[\s\*&](\w+)\s*(?:,|$|=)',m[3]):
            if q in F: bad+=1; print(c.split('/')[-1],m[1]+'::'+m[2],'| parameter',q)
print(bad,'found')
