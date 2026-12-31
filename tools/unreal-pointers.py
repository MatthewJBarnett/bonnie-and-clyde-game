#!/usr/bin/env python3
"""Pointers and references that outlive what they point to: the family of the first real crash of the game (docs/unreal/crash-save-fix.patch on main).

  python3 tools/unreal-pointers.py            all modules, about 20 seconds; exit code 1 when something new was found
  python3 tools/unreal-pointers.py --events   also through events (Raise, Broadcast) into whoever listens: many wrong alarms, for a reader with time
  python3 tools/unreal-pointers.py --known    also what is known and right, with the reason

  moved   a pointer or reference into a list of ours is used after a call that may lengthen, shorten or clear this list, however deep. Shown with the way there
  handed  the same, but the element was handed to a function as a parameter
  loop    a list is changed while it is gone through
  copy    for (... : a ? List : TArray<...>()): goes through a copy that is gone after the loop, and costs one each time
  bare    a list keeps bare addresses of actors or other objects: when one is destroyed and thrown away, the next look reads freed memory

It reads our C++ as text. What it cannot follow (calls whose class is unclear, lambdas, the engine) it leaves out, so silence is no proof.
Right all the same? Then a line in KNOWN, with the reason."""
import collections, os, re, sys

sys.setrecursionlimit(10000)
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(HERE, 'unreal', 'BonnieClyde', 'Source')
EVENTS, SHOW = '--events' in sys.argv, '--known' in sys.argv

KNOWN = {   # (file, variable, list): why it is right
    ('BCGangSubsystem.cpp', 'Member', 'UBCGangSubsystem.Members'): 'orders do not change who belongs to the gang',
    ('BCLegend.cpp', 'All', 'FBCLegend.People'): 'only flags "enc_..." are told to BCLife, and these are called "legend_..."',
    ('BCLegend.cpp', 'Who', 'FBCLegend.People'): 'SendLetter makes both entries before it holds one',
    ('BCLifeTalk.cpp', 'Mine', 'UBCLifeSubsystem.Dealings'): 'LearnSecret asks for the entry of the same player, which is there',
    ('BCStoryTest.cpp', 'Record', 'UBCMissionsComponent.Done'): 'a record that is there is written over, and no other is added',
    ('BCPeopleSubsystem.h', 'FBCAIPlayer', 'UBCPeopleSubsystem.Players'): 'made anew in every frame before it is read',
    ('BCLifeSubsystem.h', 'FBCLifePlayer', 'UBCLifeSubsystem.Players'): 'ForgetGone, before unused objects are thrown away',
    ('BCMindSubsystem.h', 'FBCMindPlayer', 'UBCMindSubsystem.Players'): 'ForgetGone, before unused objects are thrown away',
    ('BCFoliageManager.h', 'FBatch', 'FSquare.Pending'): 'meshes of the foliage set, which the manager holds',
    ('BCAnimGraph.h', 'FPlaying', 'FBCLocomotionNode.Playing'): 'clips of the set that the appearance holds; the list is cleared when the graph begins',
}


def blank(text):
    """Comments and strings become spaces; every character keeps its place."""
    out, i, n = list(text), 0, len(text)
    def wipe(a, b):
        for k in range(a, min(b, n)):
            if out[k] != '\n':
                out[k] = ' '
    while i < n:
        two = text[i:i + 2]
        if two == '//':
            j = text.find('\n', i); j = n if j < 0 else j
            wipe(i, j); i = j
        elif two == '/*':
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            wipe(i, j); i = j
        elif text[i] == '"':
            j = i + 1
            while j < n and text[j] != '"' and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            wipe(i + 1, j); i = j + 1
        elif text[i] == "'" and (i == 0 or not text[i - 1].isalnum()):
            j = i + 1
            while j < n and text[j] != "'" and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            wipe(i + 1, j); i = j + 1
        else:
            i += 1
    return ''.join(out)


def line_of(text, at):
    return text.count('\n', 0, at) + 1


def match(text, at, a='{', b='}'):
    """Index after the bracket that closes the one at `at`."""
    depth = 0
    for i in range(at, len(text)):
        if text[i] == a:
            depth += 1
        elif text[i] == b:
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def split(args):
    parts, depth, now = [], 0, ''
    for c in args:
        if c in '(<[{':
            depth += 1
        elif c in ')>]}':
            depth -= 1
        if c == ',' and depth == 0:
            parts.append(now); now = ''
        else:
            now += c
    if now.strip():
        parts.append(now)
    return [p.strip() for p in parts]


class F: pass
files=[]
for d,_,n in os.walk(SOURCE):
    for x in sorted(n):
        if x.endswith(('.h','.cpp','.inl')):
            f=F(); f.path=os.path.join(d,x); f.rel=os.path.relpath(f.path,SOURCE); f.raw=open(f.path,encoding='utf-8').read(); f.code=blank(f.raw); files.append(f)
def line(f,at): return f.code.count('\n',0,at)+1
TYPE=re.compile(r'\b(class|struct)\s+(?:alignas\(\d+\)\s*)?(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::(?!:)\s*([^{;]*?))?\s*\{')
classes={}      # name -> dict
class C:
    def __init__(s,n): s.name=n; s.bases=[]; s.members={}; s.derived=set()
CONT=re.compile(r'\b(TArray|TMap|TSet|TMultiMap|TSparseArray|TDeque)<')
blocks=[]
for f in files:
    for m in TYPE.finditer(f.code):
        n=m.group(2); o=m.end()-1; e=match(f.code,o)
        c=classes.setdefault(n,C(n)); c.file,c.at=f,m.start(); c.reflected='USTRUCT' in f.code[max(0,m.start()-120):m.start()] or 'UCLASS' in f.code[max(0,m.start()-120):m.start()]; c.bases+=[b for b in re.findall(r'(?:public|protected|private)?\s*([\w:]+)',m.group(3) or '') if b not in('public','protected','private','virtual')]
        blocks.append((f,o,e,n))
        body=f.code[o+1:e-1]
        # flatten inner blocks
        out=[];i=0
        while i<len(body):
            if body[i]=='{': j=match(body,i); out.append(';' if re.search(r'\)\s*(const|override|final|\s)*$',body[max(0,i-60):i]) else ' '); i=j
            else: out.append(body[i]); i+=1
        flat=re.sub(r'\b(UPROPERTY|UFUNCTION|GENERATED_BODY)\s*\([^;{}]*?\)(?=\s*[\w])|\bGENERATED_BODY\(\)',' ',''.join(out))
        for st in re.split(r';',flat):
            st=re.sub(r'\b(public|private|protected)\s*:','',st).strip()
            if '(' in re.sub(r'=.*','',st,flags=re.S) : continue
            mm=re.match(r'(?:mutable\s+|static\s+|const\s+)*([\w:]+(?:\s*<.*>)?\s*(?:const\s*)?[\*&]*)\s*(\w+)\s*(?:\[[^\]]*\])?\s*(?:=.*)?$',st,re.S)
            if mm: c.members[mm.group(2)]=re.sub(r'\s+',' ',mm.group(1)).strip()
for c in classes.values():
    for b in c.bases:
        if b in classes: classes[b].derived.add(c.name)
def chain(n,done=None):
    done=done if done is not None else []
    if n in classes and n not in done:
        done.append(n)
        for b in classes[n].bases: chain(b,done)
    return done
def below(n,done=None):
    done=done if done is not None else set()
    if n in classes and n not in done:
        done.add(n)
        for d in classes[n].derived: below(d,done)
    return done
def member_type(n,m):
    for c in chain(n):
        if m in classes[c].members: return c,classes[c].members[m]
    return None,None
# functions
class Fn: pass
fns=[]; byname=collections.defaultdict(list)
HEAD=re.compile(r'(?:^|\n|;|\}|:|\{)\s*((?:[\w:<>,\*&\[\] \t]|\n)*?[\w>\*&]?[\s\*&]*)\b(?:(\w+)::)?(~?\w+)\s*\(')
def innerclass(f,at):
    best=None
    for g,o,e,n in byfile[f.rel]:
        if o<at<e and (best is None or o>best[0]): best=(o,n)
    return best[1] if best else None
byfile=collections.defaultdict(list)
for f,o,e,n in blocks: byfile[f.rel].append((f,o,e,n))
KEY={'if','for','while','switch','return','sizeof','catch','else','do','case','new','delete','static_cast','TEXT','UPROPERTY','UFUNCTION','UCLASS','USTRUCT','GENERATED_BODY','defined','alignas','decltype'}
for f in files:
    code=f.code
    for m in re.finditer(r'\{',code):
        a=m.start(); prev=code[max(0,a-60):a]
        t=re.search(r'\)(?:\s|const\b|noexcept\b|override\b|final\b)*$',prev)
        if not t: continue
        # walk back to the matching paren of ')'
        p=a-len(prev)+t.start(); d=0;i=p
        while i>=0:
            if code[i]==')': d+=1
            elif code[i]=='(':
                d-=1
                if d==0: break
            i-=1
        h=code[max(0,i-300):i]
        mm=re.search(r'(?:(\w+)::)?(~?\w+)\s*$',h)
        if not mm or mm.group(2) in KEY: continue
        before=h[:mm.start()]
        ret=re.split(r'[;{}]|\n\s*\n|\b(?:public|private|protected)\s*:(?!:)',before)[-1]
        ret=re.sub(r'#[^\n]*|/\*.*?\*/|\b(static|virtual|inline|FORCEINLINE|constexpr|const|UFUNCTION\([^)]*\))\b','',ret).strip()
        if not mm.group(1) and not ret: 
            continue
        if re.search(r'[=(,?!.]|->|\breturn\b',re.sub(r'<[^;]*>','',ret)): continue
        g=Fn(); g.f=f; g.a=a; g.b=match(code,a); g.name=mm.group(2); g.cls=mm.group(1) or innerclass(f,a); g.ret=ret; g.params=code[i+1:p]; g.free=not g.cls
        # nested in another function? (lambdas have no name)
        fns.append(g); byname[g.name].append(g)
# drop those nested inside another function's body (local struct methods are fine)
def splitparams(s):
    out={}
    for q in split(s):
        q=re.sub(r'=.*','',q,flags=re.S).strip(); mm=re.match(r'(.*[\s&\*>])(\w+)$',q,re.S)
        if mm: out[mm.group(2)]=re.sub(r'\bconst\b|\bclass\b|\bstruct\b','',mm.group(1)).strip()
    return out
LOCAL=re.compile(r'(?:^|[;{}(])\s*(?:const\s+|static\s+)*([A-Za-z_][\w:]*(?:<[^;(){}]*>)?)\s*(?:const\s*)?([\*&]*)\s*(?:const\s+)?\b(\w+)\s*(?:=(?!=)|;|:(?!:)|\{|\()')
def base(t):
    """class name behind a type"""
    t=re.sub(r'\bconst\b|\s','',t)
    m=re.match(r'(?:TObjectPtr|TWeakObjectPtr|TSharedPtr|TSharedRef|TUniquePtr|TOptional|TStrongObjectPtr|TNonNullPtr)<(.+)>[\*&]*$',t)
    return base(m.group(1)) if m else re.sub(r'[\*&]+$','',t).split('::')[-1]
for g in fns:
    g.vars=splitparams(g.params); body=g.f.code[g.a:g.b]; g.body=body
    for m in LOCAL.finditer(body):
        t=m.group(1)
        if t in ('return','else','case','delete','goto','using','new','typename','break','continue'): continue
        if t=='auto':
            r=re.match(r'\s*(?:Cast<(?:const )?(\w+)>|(\w+)::Get\b)',body[m.end():m.end()+80]); t=(r.group(1) or r.group(2)) if r else 'auto'
        g.vars.setdefault(m.group(3),t+m.group(2))
def vtype(g,name):
    if name=='this': return g.cls
    if name in g.vars: return g.vars[name]
    if g.cls:
        c,t=member_type(g.cls,name)
        if t: return t
    return None
def rettype(cls,name):
    for h in byname.get(name,()):
        if (cls is None and h.free) or (cls and h.cls in chain(cls)): return h.ret
    return declret.get((cls,name)) if cls is None else next((declret[(c,name)] for c in chain(cls) if (c,name) in declret),None)
declret={}
for f,o,e,n in blocks:
    for m in re.finditer(r'(?:^|[;{}:])\s*(?:virtual\s+|static\s+|inline\s+|const\s+|UFUNCTION\([^)]*\)\s*)*([\w:]+(?:<[^;(){}]*>)?\s*(?:const\s*)?[\*&]*)\s*(\w+)\s*\(',f.code[o+1:e]): declret.setdefault((n,m.group(2)),m.group(1))
def exprtype(g,e):
    """type of a receiver expression ending before . or ->"""
    e=e.strip()
    m=re.match(r'(\w+)$',e)
    if m: return vtype(g,e)
    m=re.match(r'(\w+)::Get$',e)
    # call or index at the end
    if e.endswith(')'):
        d=0
        for i in range(len(e)-1,-1,-1):
            if e[i]==')': d+=1
            elif e[i]=='(':
                d-=1
                if d==0: break
        h=e[:i]
        m=re.search(r'(?:GetSubsystem|Cast|FindComponentByClass|GetGameState|GetPlayerState|GetAuthGameMode|GetPawn)<\s*(?:const )?(\w+)\s*>$',h)
        if m: return m.group(1)
        m=re.search(r'(\w+)::(\w+)$',h)
        if m: return m.group(1) if m.group(2)=='Get' else rettype(m.group(1),m.group(2))
        m=re.search(r'(.*?)(?:(\.|->)\s*)?(\w+)$',h,re.S)
        if m:
            if m.group(2):
                if m.group(3) in('Get','ToSharedRef'): return exprtype(g,m.group(1))
                t=exprtype(g,m.group(1)); return rettype(base(t),m.group(3)) if t else None
            return rettype(g.cls,m.group(3)) or rettype(None,m.group(3))
        return None
    if e.endswith(']'):
        d=0
        for i in range(len(e)-1,-1,-1):
            if e[i]==']': d+=1
            elif e[i]=='[':
                d-=1
                if d==0: break
        t=exprtype(g,e[:i]); 
        if t:
            t=t.strip(); m=re.match(r'T(?:Array)<(.*)>',t) 
            if m: return re.sub(r',\s*T\w*Allocator.*','',m.group(1))
            m=re.match(r'TMap<[^,]*,(.*)>',t)
            if m: return m.group(1)
            return t
        return None
    m=re.match(r'(.*)(\.|->)\s*(\w+)$',e,re.S)
    if m:
        t=exprtype(g,m.group(1))
        if t:
            c,tt=member_type(base(t),m.group(3)); return tt
    return None
def back(body,i):
    """start of the receiver expression that ends at i"""
    j=i
    while j>0:
        k=j
        while k>0 and body[k-1] in ' \t\n': k-=1
        if k<=0: break
        ch=body[k-1]
        if ch in ')]':
            o={')':'(',']':'['}[ch]; d=0
            for x in range(k-1,-1,-1):
                if body[x]==ch: d+=1
                elif body[x]==o:
                    d-=1
                    if d==0: break
            j=x
            mm=re.search(r'[\w>]\s*$',body[:j])
            if ch==')' and mm and body[mm.start()]=='>':
                mm2=re.search(r'\w+\s*<[^;(){}<>]*(?:<[^<>]*>)?[^;(){}<>]*>\s*$',body[:j])
                if mm2: j=mm2.start(); 
                continue_=True
            elif ch==')' and not mm: break
            continue
        if re.match(r'\w',ch):
            mm=re.search(r'\w+$',body[:k]); j=mm.start()
            q=body[:j].rstrip()
            if q.endswith('->') : j=len(q)-2; continue
            if q.endswith('.'): j=len(q)-1; continue
            if q.endswith('::'): j=len(q)-2; continue
            break
        break
    return j
MUT='Add|Emplace|AddDefaulted|AddDefaulted_GetRef|Emplace_GetRef|Add_GetRef|AddUnique|AddZeroed|AddUninitialized|Push|Insert|EmplaceAt|InsertDefaulted|Append|Remove|RemoveAt|RemoveAtSwap|RemoveSwap|RemoveAll|RemoveAllSwap|RemoveSingle|RemoveSingleSwap|Reset|Empty|SetNum|SetNumZeroed|SetNumUninitialized|FindOrAdd|Pop|Reserve|Shrink|Compact|Init|RemoveAndCopyValue|Sort|StableSort|KeySort|ValueSort|HeapPush|HeapPop|SwapMemory|Swap'
MUTRE=re.compile(r'\.\s*('+MUT+r')\s*\(')
def loose(t): return bool(CONT.match(t)) and not re.search(r'<[^;]*\b(?:TUniquePtr|TSharedPtr|TSharedRef|TObjectPtr|TWeakObjectPtr)<[^;]*>\s*>',t) and not re.search(r'[UA][A-Z]\w+\s*\*\s*>',t)
def container(g,e):
    """(class,member) of an expression that is a list of ours, ('local',name) for a local value"""
    e=e.strip()
    m=re.match(r'(\w+)$',e)
    if m:
        if e in g.vars:
            t=g.vars[e]
            if '&' in t or '*' in t:
                return aliases(g).get(e)
            return ('local',e) if loose(t) else None
        if g.cls:
            c,t=member_type(g.cls,e)
            if t and loose(t): return (c,e)
        return None
    m=re.match(r'(.*)(\.|->)\s*(\w+)$',e,re.S)
    if m:
        t=exprtype(g,m.group(1))
        if t:
            c,tt=member_type(base(t),m.group(3))
            if tt and loose(tt): return (c,m.group(3))
        return None
    if e.endswith(')'):
        # accessor that returns a list by reference
        m=re.search(r'(\w+)\s*\([^()]*\)$',e)
        if m:
            for h in byname.get(m.group(1),()):
                r=re.match(r'\{\s*return\s+(\w+);\s*\}',h.body)
                if r and '&' in h.ret and h.cls:
                    c,t=member_type(h.cls,r.group(1))
                    if t and loose(t): return (c,r.group(1))
    return None
def aliases(g):
    if hasattr(g,'al'): return g.al
    g.al={}
    for m in re.finditer(r'\b(?:TArray|TMap|TSet)<[^;(){}]*>\s*&\s*(\w+)\s*=\s*([^;?]+);',g.body):
        c=container(g,m.group(2))
        if c: g.al[m.group(1)]=c
    return g.al
# direct mutations and calls
CALL=re.compile(r'(?<![\w:])((?:\w+::)*)(\w+)\s*\(')
LISTEN=collections.defaultdict(set)
for f in files:
    for m in re.finditer(r'(\w+)(?:\(\))?\s*\.\s*Add(?:UObject|Dynamic|UniqueDynamic|SP|Raw|WeakLambda)?\s*\([^;]*?&\s*(\w+)::(\w+)',f.code): LISTEN[m.group(1)].add((m.group(2),m.group(3)))
    for m in re.finditer(r'\bListen\s*\([^;]*?&\s*(\w+)::(\w+)',f.code): LISTEN['*event'].add((m.group(1),m.group(2)))
def resolve(g,at,quals,name):
    body=g.body; pre=body[:at].rstrip()
    if name in KEY: return []
    if pre.endswith('->') or (pre.endswith('.') ):
        e_end=len(pre)-(2 if pre.endswith('->') else 1)
        s=back(body,e_end); e=body[s:e_end]
        if name=='Broadcast':
            k=re.search(r'(\w+)(?:\(\))?\s*$',e)
            if base(exprtype(g,e) or '')=='UBCEventSubsystem': return []
            return [h for c,n in LISTEN.get(k.group(1) if k else '',()) for h in byname.get(n,()) if h.cls==c]
        t=exprtype(g,e)
        if t:
            b=base(t)
            if b in classes:
                ok=set(chain(b))|below(b)
                return [h for h in byname.get(name,()) if h.cls in ok]
            return []
        hs=[h for h in byname.get(name,()) if h.cls]
        return hs if len({h.cls for h in hs})<=2 else []
    if quals:
        q=quals.rstrip(':').split('::')[-1]
        if q=='Super': return [h for h in byname.get(name,()) if g.cls and h.cls in chain(g.cls) and h.cls!=g.cls]
        return [h for h in byname.get(name,()) if h.cls==q or h.free]
    hs=byname.get(name,())
    if name in g.vars: return []
    own=[h for h in hs if g.cls and h.cls in set(chain(g.cls))|below(g.cls)]
    return own or [h for h in hs if h.free and (h.f is g.f or h.f.rel.split('/')[0]==g.f.rel.split('/')[0] or 'Public' in h.f.rel)]
TAGNAME={}
for f in files:
    for m in re.finditer(r'(\w+)\s*(?:,|=)\s*(?:TEXT\()?"(BC\.Event\.[\w.]+)"',f.raw): TAGNAME[m.group(1)]=m.group(2)
HEAR=[]
for f in files:
    for m in re.finditer(r'\bListen\s*\(\s*(?:TEXT\("([^"]+)"\)|(?:\w+::)*(\w+))[^;]*?&\s*(\w+)::(\w+)',f.raw):
        t=m.group(1) or TAGNAME.get(m.group(2))
        if t: HEAR.append((t,m.group(3),m.group(4)))
TAGARG=re.compile(r'\b(Raise|Broadcast|Send|Tell|Event)\s*\(\s*(?:FGameplayTag::RequestGameplayTag\()?\s*(?:TEXT\("(BC\.Event\.[\w.]+)"\)|(?:\w+::)*(\w+))')
def analyse(g):
    g.mut=[]; g.calls=[]; g.text={}
    for m in MUTRE.finditer(g.body):
        s=back(g.body,m.start()); c=container(g,g.body[s:m.start()])
        if c: g.mut.append((m.start(),c,m.group(1))); g.text[m.start()]=re.sub(r'\s','',g.body[s:m.start()])
    for m in re.finditer(r'(?:^|[;{})])\s*((?:\w+(?:\.|->))*\w+)\s*=(?!=)',g.body):
        c=container(g,m.group(1))
        if c and c[0]!='local': g.mut.append((m.start(1),c,'='))
    for m in TAGARG.finditer(g.f.raw[g.a:g.b]) if EVENTS else ():
        t=m.group(2) or TAGNAME.get(m.group(3))
        if t:
            r=[h for tt,c,n in HEAR if t==tt or t.startswith(tt+'.') for h in byname.get(n,()) if h.cls==c and h is not g]
            if r: g.calls.append((m.start(1),t,r))
    for m in CALL.finditer(g.body):
        r=resolve(g,m.start(),m.group(1),m.group(2))
        r=[h for h in r if h is not g]
        if r: g.calls.append((m.start(2),m.group(2),r))
for g in fns: analyse(g)
# fixpoint
ONCE=re.compile(r'^(?:Load|Build|Parse)\w*$|^GetPopulation$|^Read(?:Mission|Stage|News|Book|Moods|Places)$')
for g in fns:
    if ONCE.match(g.name): g.mut=[]; g.calls=[]
for g in fns:
    g.all={c:(op,None) for _,c,op in g.mut if c[0]!='local'}
change=True
while change:
    change=False
    for g in fns:
        for _,n,r in g.calls:
            for h in r:
                for c in h.all:
                    if c not in g.all: g.all[c]=(n,h); change=True
# producers: functions that return a pointer or reference into a list
FIND=r'(Find|FindByPredicate|FindByKey|FindOrAdd|Last|Top|AddDefaulted_GetRef|Emplace_GetRef|Add_GetRef|GetData)\s*\('
def source_of(g,e):
    """The list an initializer points into."""
    e=e.strip(); res=set()
    for m in re.finditer(r'\.\s*'+FIND,e):
        s=back(e,m.start()); 
        if e[max(0,s-2):s].strip().endswith(('.','->')): pass
        c=container(g,e[s:m.start()])
        if c: res.add(c)
    flat=e; before=None
    while before!=flat: before=flat; flat=re.sub(r'(?<=\w)\(([^()]*[^()\s][^()]*)\)',lambda q:'('+' '*len(q.group(1))+')',flat)
    for m in re.finditer(r'\[',flat):
        s=back(e,m.start())
        if s<m.start():
            c=container(g,e[s:m.start()])
            # only when the element itself is meant: nothing behind but members
            if c: res.add(c)
    for m in CALL.finditer(e):
        class G: pass
        for h in resolve2(g,e,m):
            if h in produces: res|=produces[h]
    return res
def resolve2(g,e,m):
    x=Fn(); x.__dict__.update(g.__dict__); x.body=e
    return resolve(x,m.start(),m.group(1),m.group(2))
produces={}
def isptr(ret):
    r=ret.strip()
    return ('*' in r or '&' in r) and not re.match(r'(?:[UAI][A-Z]\w*|TCHAR|S[A-Z]\w+)\s*\*$',r) and not re.match(r'T(Array|Map|Set)<',r)
for _ in range(3):
    for g in fns:
        if not isptr(g.ret): continue
        res=set()
        for m in re.finditer(r'\breturn\b([^;]*);',g.body):
            e=m.group(1); res|=source_of(g,e)
            k=re.match(r'\s*\*?&?(\w+)$',e)
            if k and k.group(1) in g.vars:
                for d in re.finditer(r'\b'+k.group(1)+r'\s*=\s*([^;]*);',g.body): 
                    if d.group(1).strip().startswith('&') or re.search(FIND,d.group(1)): res|=source_of(g,d.group(1))
                for d in re.finditer(r'for \(\s*[^;()]*[&]\s*(\w+)\s*:\s*([^{;]*)\)',g.body):
                    if re.search(r'=\s*&'+d.group(1)+r'\b',g.body) or re.search(r'return\s*&'+d.group(1)+r'\b',g.body):
                        c=container(g,d.group(2)); 
                        if c: res.add(c)
        for d in re.finditer(r'for \(\s*[^;()]*&\s*(\w+)\s*:\s*([^{;]*)\)',g.body):
            if re.search(r'return\s*&'+d.group(1)+r'\b(?!\.|->)',g.body):
                c=container(g,d.group(2)); 
                if c: res.add(c)
        res={c for c in res if c[0]!='local'}
        if res: produces[g]=produces.get(g,set())|res
def scope_end(code,at):
    depth=rnd=0
    for i in range(at,len(code)):
        c=code[i]
        if c=='(':rnd+=1
        elif c==')':
            rnd-=1
            if rnd<0:
                e=i+1
                while True:
                    m=re.compile(r'[^;{]*').match(code,e); e=m.end()
                    e=match(code,e) if e<len(code) and code[e]=='{' else e+1
                    m=re.compile(r'\s*else\b').match(code,e)
                    if not m: return e
                    e=m.end()
        elif c=='{':depth+=1
        elif c=='}':
            depth-=1
            if depth<0:return i
    return len(code)
def region(body,at,end,loop=False):
    """What can run after the statement at `at` and before `end`: (text, whether a loop goes on)"""
    out=[]; i=at; d=0
    while i<end and not (body[i]==';' and d<=0):
        d+=body[i] in '([{'; d-=body[i] in ')]}'; i+=1
        if d<0: d=0
    i+=1
    while i<end:
        # the rest of this block
        j=i; d=0; start=i
        while j<end:
            c=body[j]
            if c=='{': d+=1
            elif c=='}':
                if d==0: break
                d-=1
            elif d==0 and body[j-1] in ' \t\n;}{' and (k:=re.compile(r'(return|break|continue)\b[^;]*;').match(body,j)):
                # not when it hangs on a condition without braces
                line_=body[body.rfind('\n',0,j)+1:j]; prev=body[start:j].rstrip()
                if not line_.strip() and not prev.endswith(')'):
                    out.append(body[start:k.end()]); return ''.join(out), k.group(1)=='continue'
            j+=1
        out.append(body[start:j]); i=j+1
        while (k:=re.compile(r'\s*else\b').match(body,i)):
            q=re.compile(r'[^;{]*').match(body,k.end()).end(); i=match(body,q) if q<len(body) and body[q]=='{' else q+1
    return ''.join(out), True
def uses(text,n): return re.search(r'(?<![!\w.>])'+n+r'\b(?!\s*=(?!=))',text)
def path(h,c,n=0):
    op,via=h.all[c]
    return (h.cls+'::' if h.cls else '')+h.name+(' -> '+path(via,c,n+1) if via and n<7 else ' .'+op if not via else ' ...')
DECL=re.compile(r'(?:^|[;{}(])\s*(?:const\s+)?([A-Za-z_][\w:]*(?:<[^;(){}]*>)?)\s*(?:const\s*)?([\*&])\s*(?:const\s+)?(\w+)\s*(=(?!=)|:(?!:))')
found=[]
def events(g,a,b):
    """what may change which lists between a and b"""
    for at,c,op in g.mut:
        if a<=at<b: yield at,c,'.'+op
    for at,n,r in g.calls:
        if a<=at<b:
            for h in r:
                for c in h.all: yield at,c,path(h,c)
risky=collections.defaultdict(dict)   # function -> {parameter index: {list: (line, how)}}
def used_after(body,n,at,end): return bool(uses(region(body,at,end)[0],n))
for g in fns:
    for k,q in enumerate(split(g.params)):
        q=re.sub(r'=.*','',q,flags=re.S).strip(); mm=re.match(r'(.*[\s&\*>])(\w+)$',q,re.S)
        if not mm or not re.search(r'[&\*]\s*$',mm.group(1)): continue
        t=mm.group(1)
        if re.match(r'\s*(?:const )?(?:[UAIS][A-Z]\w+|TCHAR|FString|FName|T(?:Array|Map|Set|Function|FunctionRef|SharedPtr|SharedRef|ObjectPtr)<.*|FJsonObject|FVector|FTransform)\s*[&\*]',t): 
            if not re.match(r'\s*const FString|\s*const FVector',t): continue
        for at,c,how in events(g,0,len(g.body)):
            if c in risky[g].get(k,{}): continue
            if used_after(g.body,mm.group(2),at,len(g.body)): risky[g].setdefault(k,{})[c]=(line(g.f,g.a+at),how)
def var_sources(g):
    out=collections.defaultdict(list)
    for m in DECL.finditer(g.body):
        t,k,n,sep=m.groups(); i=m.end(); d=0
        while i<len(g.body) and not (g.body[i]==';' and d==0) and not (g.body[i]==')' and d==0):
            if g.body[i] in '([{': d+=1
            elif g.body[i] in ')]}': d-=1
            i+=1
        e=g.body[m.end():i]
        if k=='*' and re.match(r'[UAIS][A-Z]\w*$',t): continue
        cs={container(g,e)} if sep==':' else source_of(g,e)
        cs.discard(None)
        if cs: out[n].append((m.start(),scope_end(g.body,m.end()),cs))
    return out
handed=[]
for g in fns:
    vs=None
    for at,n,r in g.calls:
        hs=[h for h in r if risky.get(h)]
        if not hs: continue
        o=g.body.index('(',at); args=split(g.body[o+1:match(g.body,o,'(',')')-1])
        for h in hs:
            for k,cs in risky[h].items():
                if k>=len(args): continue
                arg=args[k]
                if vs is None: vs=var_sources(g)
                src=set()
                m=re.match(r'[&\*]?\s*(\w+)((?:\.|->)[\w.>-]+)?$',arg)
                if m:
                    for a_,b_,c_ in vs.get(m.group(1),()):
                        if a_<at<b_: src|=c_
                if '[' in arg or '(' in arg: src|=source_of(g,arg)
                for c in src&set(cs):
                    handed.append((g.f.rel,line(g.f,g.a+at),'hands',arg,'.'.join(c),cs[c][0],(h.cls or '')+'::'+h.name+' uses it after '+cs[c][1]))
for g in fns:
    body=g.body
    for m in DECL.finditer(body):
        t,k,n,sep=m.groups()
        if t in ('return','else','case','delete','auto') and t!='auto': continue
        end=scope_end(body,m.end())
        if sep==':':
            close=body.find(')',m.end()); 
            # range expression
            d=0
            for i in range(m.end(),len(body)):
                if body[i]=='(':d+=1
                elif body[i]==')':
                    if d==0: break
                    d-=1
            c=container(g,body[m.end():i]); 
            if not c: continue
            cs={c}; begin=i; loop=True; elem=t; where=body[m.end():i].strip()
        else:
            i=m.end(); d=0
            while i<len(body) and not (body[i] in ';' and d==0) and not (body[i]==')' and d==0):
                if body[i] in '([{': d+=1
                elif body[i] in ')]}': d-=1
                i+=1
            e=body[m.end():i]
            if re.match(r'\s*(?:const_)?[Cc]ast<',e): continue
            if k=='*' and re.match(r'[UAIS][A-Z]\w*$',t): continue   # the pointer itself was copied out
            if k=='*' and not ('&' in e or re.search(FIND,e) or CALL.search(e)): continue
            cs=source_of(g,e); begin=i; loop=False; w_=re.match(r'\s*&?\s*([\w.>-]+?)(?:\.(?:Find\w*|Last|Top)\b|\[)',e); where=w_.group(1) if w_ else ''
            if not cs: continue
        for at,c,how in events(g,begin,end):
            if c not in cs: continue
            if at in g.text and where and re.sub(r'\s','',where)!=g.text[at] and re.match(r'[\w.>-]+$',where) : continue
            head=body[max(body.rfind(ch_,0,at) for ch_ in ';{}')+1:at]
            if re.search(r'(?<![\w.])'+n+r'\s*=(?!=)',head): continue
            text,goes=region(body,at,end)
            if loop:
                if not goes and not uses(text,n): continue
                if re.search(r'\.Remove(?:At|Current)',head) : continue
                kind='loop'
            else:
                u=uses(text,n); again=re.search(r'(?<![\w.])'+n+r'\s*=(?!=)',text)
                if not u or (k=='*' and again and again.start()<u.start()): continue
                kind='use'
            found.append((g.f.rel,line(g.f,g.a+m.start(3)),kind,n,'.'.join(c),line(g.f,g.a+at),how))

# copies that are gone after the loop
for f in files:
    for m in re.finditer(r'\bfor \([^;{}]*?\b(\w+)\s*:\s*[^;{}]*\?[^;{}]*\b(T(?:Array|Map|Set)<[^;{}]*>\(\))\s*\)',f.code): found.append((f.rel,line(f,m.start()),'copy',m.group(1),m.group(2),line(f,m.start()),'the list is copied whole; ask first whether it is there'))
# bare addresses in lists that last
BARE=re.compile(r'^(?:const )?(?:[UA][A-Z]\w+)\s*(?:const\s*)?\*$')
for c in classes.values():
    for name,t in c.members.items():
        if not CONT.match(t): continue
        for n in set(re.findall(r'\bF\w+\b',t)):
            hold=[k for k,v in classes[n].members.items() if BARE.match(v)] if n in classes else []
            if hold and not classes[n].reflected: found.append((classes[n].file.rel,line(classes[n].file,classes[n].at),'bare',n,c.name+'.'+name,line(c.file,c.at),'keeps '+', '.join(hold)))
seen=set(); new=0
KIND={'use':'moved','hands':'handed'}
for x in sorted(found+handed):
    rel,at,kind,var,list_,where,how=x; key=(rel,at,list_)
    if key in seen: continue
    seen.add(key); why=KNOWN.get((os.path.basename(rel),var,list_))
    if why and not SHOW: continue
    new+=not why
    print('  %-7s %s:%d  %s in %s; line %d: %s%s'%(KIND.get(kind,kind),rel,at,var,list_,where,how[:300],'   KNOWN: '+why if why else ''))
print('%d found, %d of them known.'%(len(seen),len(seen)-new) if new or SHOW else 'No pointer into a list that moves; %d known places.'%len(seen))
sys.exit(1 if new else 0)
