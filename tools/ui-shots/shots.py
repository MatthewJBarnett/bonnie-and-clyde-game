#!/usr/bin/env python3
"""Draws the pages and the instruments of the game without Unreal: python3 tools/ui-shots/shots.py [name ...] -> docs/unreal/shots/art/pages_*.jpg
It runs the C++ of BCUI in a small interpreter (cpp.py), so sizes, colours and words are those of the code. Only the example of a game below is made up.
It is a drawing, not a picture of the game: letters may sit a pixel off, and the world behind the pages is an old picture."""
import json
import math
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.setrecursionlimit(20000)
import keys
from cpp import Program
from slate import Colour, S, V, Arr, Map, Key, Painter, World, ROOT, SOURCE, UI, DATA

OUT = ROOT + '/docs/unreal/shots/art'
BACK = ROOT + '/docs/unreal/shots/grapevine_street_noon.jpg'
WHEEL = ROOT + '/docs/unreal/shots/grapevine_street_sunset.jpg'
SIZES = ((1512, 982), (2560, 1440))


def bucket(name):
    return json.load(open(f'{DATA}/{name}.json'))


class J:
    """An FJsonObject."""
    def __init__(self, d):
        self.d = d

    def _get(self, field, out, wrap=lambda v: v):
        if field in self.d:
            out.put(wrap(self.d[field]))
        return field in self.d

    def TryGetStringField(self, f, out): return self._get(f, out)
    def TryGetBoolField(self, f, out): return self._get(f, out)
    def TryGetNumberField(self, f, out): return self._get(f, out, float)
    def TryGetObjectField(self, f, out): return self._get(f, out, J)
    def TryGetArrayField(self, f, out): return self._get(f, out, lambda v: Arr(V_(x) for x in v))


class V_:
    """An FJsonValue."""
    def __init__(self, v): self.v = v
    def AsObject(self): return J(self.v)
    def AsString(self): return self.v


class Settings:
    def __init__(self):
        text = open(UI + '/BCUISettings.cpp').read()
        self.values = {k: float(d) for k, d in re.findall(r'\{ TEXT\("([\w.]+)"\), TEXT\("[^"]*"\), TEXT\("[^"]*"\), TEXT\("(?:[^"\\]|\\.)*"\), [-\d.]+f?, [-\d.]+f?, [-\d.]+f?, ([-\d.]+)', text)}
        self.LastCode = ''
        self.asked = False

    # The page of the settings: the table and the words are read from the C++
    def GetValue(self, key, default=0.): return self.values.get(key, default)
    def WasHintSeen(self, name): return not self.asked
    def GetMax(self, d): return 3. if d.Key == 'gfx.size' else d.Max
    def Describe(self, d): return self.program.invoke(self.program.functions['UBCUISettings::Describe'], [d], self)


def point(m, down=0.):
    """Map metres to the world."""
    return V(-m[1] * 100, m[0] * 100, down)


class Game:
    """The interface as the pages see it, in the middle of the Grapevine job."""
    story = False
    places = set()

    def __init__(self):
        ini = open(ROOT + '/unreal/BonnieClyde/Config/DefaultGame.ini').read()
        self.places = set(re.findall(r'^\+Places=(\w+)', ini, re.M))
        self.settings, self.services, self.page = Settings(), {}, ''
        crew = open(UI + '/BCCrewComponent.cpp').read()
        self.lines = Arr(re.findall(r'TEXT\("([^"]+)"\)', re.search(r'Lines\(\)\n\{(.*?)\n\}', crew, re.S)[1]))
        self.actions = dict(re.findall(r'inline const FName (\w+) = TEXT\("(\w+)"\)', open(SOURCE + '/BCCore/Public/BCInputSubsystem.h').read()))
        cast = bucket('cast')
        cast = cast if isinstance(cast, list) else cast['cast']
        by = {c['id']: c for c in cast}
        self.data = S(GetCastIds=lambda: Arr(by), FindEntry=lambda b, i: J(by[i]), GetBucket=lambda b: Arr(V_(r) for r in bucket(b)))
        self.cast = {k: v['name'] for k, v in by.items()}
        self.toasts, self.subtitles, self.choice, self.shop, self.map = Arr(), Arr(), None, None, None
        self.notes = S(IsAboutCrash=lambda: False)
        self.offers, self.mission, self.day = False, S(Id=''), 454
        me = S(Player=S(), PlayerId=1, Slot=0, Name='Ruth', CastId='bonnie', bLocal=True, bHost=True, bAway=False, AwayLeft=0., bWeakLine=False, bTalking=False, bHasPlace=True, Place=point((-716, 60)), Yaw=0., Health=1., Condition='Able', BleedOut=1., Revive=0.,
               bInCar=False, Custody='Free', Heat=0., Money=61240, Ping=0, bWaypoint=False, Waypoint=V(0, 0, 0), Said='')
        friend = S(**{**me.__dict__, 'PlayerId': 2, 'Slot': 1, 'Name': 'Walter', 'CastId': 'clyde', 'bLocal': False, 'bHost': False, 'Place': point((-740, 48)), 'Yaw': 80., 'Health': .7, 'Ping': 38})
        self.me, self.friend = me, friend
        self.player = S(CastId='bonnie')
        self.hud = S(bPlaying=True, bHidden=False, Letterbox=0., Fade=0., Time=1.2, Health=1., Stamina=1., Breath=1., Condition='Able', BleedOut=1., Revive=0., bBeingHeld=False, Arriving=0., Custody='Free', Weapon='revolver', bHolstered=True, bAiming=False, bOnPerson=False, Sight='Nothing', WeaponNamed=0.,
                     bReloading=False, Clip=6, Reserve=30, Spread=1.2, Suppression=0., VerticalFov=50., bInCar=False, bDriving=False,
                     Car=S(Speed=1650., Name='1932 Ford V8 Sedan', Gear=3, Fuel=.62, Health=.9, EngineHealth=.8, Heat=.3, bBurning=False), Station='KRLD, Dallas', Heat=0., Hunter=0, bWanted=False, Hunt=0, HuntOver=0., bCarKnown=False, Place=me.Place, ViewYaw=20.,
                     Bags=0, Money=61240, MoneyShown=0., MoneyChange=0, HealthShown=1., WeaponShown=0., PromptName='', bPromptAt=False, PromptScreen=V(0, 0), Prompts=Arr(), Below=Arr(), Dots=Arr(), Strip=Arr(), Tills=Arr(), bPromptBody=False, Houses=Arr(), StripWords='', GoalOf=-1, JobOf=-1, Shops=Arr(), Blips=Arr(), Ring=Arr(), RingTop=Arr(), Line='', LineAge=100., bHintShown=False, bNewsShown=False, bLineShown=False, bWay=False, Way3=V(0, 0, 0), WayPulse=0., SkipShown=0., Saving=0., Refusal='', RefusalLife=0., bRefusalAt=False, RefusalScreen=V(0, 0), Pieces=0, Now='', Way='', KeyLines=Arr(), bObjective=False, Objective=None, ObjectiveShown=0., Markers=Arr(), Signs=Arr(),
                     Crew=Arr([me]), Pings=Arr(), Route=Arr(), HitAge=10., bHitKill=False, bHitHead=False, Hurts=Arr(), Sounds=Arr(), TitleText='', TitleSub='', TitleAge=0., TitleLife=0., PlaceName='Grapevine', PlaceSub='Texas', PlaceAge=100., Street='Main Street',
                     ClockText='Monday, May 29, 1933, 9:05 a.m.', Hint='', HintAge=0., HintLife=0., bWheel=False, WheelPlace=0, WheelItem=Arr([0] * 8), Wheel=Arr(Arr() for _ in range(8)), bCalls=False, Calls=Arr(range(8)), CallPlace=-1)
        self.online = S(GetSavedGames=self.saves, CanRejoin=lambda: False, GetError=lambda: '', GetVersionText=lambda: 'December 31, 2026, 9:40 p.m. (dbd866e7)', GetState=lambda: 'Hosting', GetCode=lambda: '', IsCastTaken=lambda i: False, GetPlayerName=lambda: 'Ruth', GetAccess=lambda: 1,
                        GetStatusText=lambda: '')
        self.services['IBCMissionsInterface'] = S(GetFame=lambda: 12., GetSympathy=lambda: 54., GetMissionView=self.job)
        self.services['IBCMinigameService'] = S()
        self.services['IBCEconomyInterface'] = S(GetPlan=lambda: S(Place=''))

    def saves(self, out):
        a = out.get() if hasattr(out, 'get') and hasattr(out, 'put') else out
        a.append(S(Id='a', Title='Monday, May 29, 1933', Place='Grapevine', bCanLoad=True, bHasMap=True, Access='Code', HoursPlayed=1.4, Players=Arr(['Ruth', 'Walter']), bFromAnotherHost=False))

    def job(self, who, out):
        if self.hud.bObjective:
            out.put(S(Id='bk_grapevine', bEncounter=False))
        return self.hud.bObjective

    # ---- what the pages ask for
    def GetHud(self): return self.hud
    def NotePainted(self): pass
    def NotePaper(self): pass
    def NoteMapPainted(self): pass
    def NoteGoal(self, where, at): pass
    def NoteStrip(self): pass
    def GetWordSink(self): return None
    def GetOnline(self): return self.online
    def GetSetting(self, key, default=0.): return self.settings.values.get(key, default)
    def GetToasts(self): return self.toasts
    def GetSubtitles(self): return self.subtitles
    def GetMap(self): return self.map
    def GetPage(self): return self.page
    def GetStill(self): return None
    def GetMission(self): return self.mission
    def GetWorld(self): return self.GetPlayWorld()
    def GetPlayWorld(self): return S(GetNetMode=lambda: 'NM_Standalone', GetGameState=lambda: S(GetDateDay=lambda: self.day, GetDateOfDay=lambda d: d))
    def GetController(self): return S()
    def GetLocalState(self): return self.player
    def GetNotes(self): return self.notes
    def GetChoice(self): return self.choice
    def GetShop(self): return self.shop
    def HasChoice(self): return self.choice is not None
    def HasOffer(self): return self.offers
    def GetPerson(self): return None
    def HasKey(self, name): return True
    def IsStopAsked(self): return False
    def IsAlone(self): return self.hud.Crew.__len__() == 1
    def IsGamepad(self): return False
    def IsValid(self): return True
    def GetCastName(self, i): return self.cast.get(i, i)
    def GetKeyLabel(self, what, pad=False): return keys.label(what)
    def FillKeys(self, text): return re.sub(r'\{([\w.]+)\}', lambda m: '[' + keys.label(m[1]) + ']', text)
    def GetWaypoint(self, out): return False
    def PlaySound(self, *a): pass
    def RunAction(self, *a): return True

    def VisitProviders(self, visit):
        visit(S(GetUIJournal=lambda c, out: out.extend(self.journal()), GetUIGames=lambda out: None, GetUIPapers=lambda *a: None))
        return False

    def journal(self):
        jobs = bucket('missions')
        jobs = jobs if isinstance(jobs, list) else jobs['missions']
        pick = {m['id']: m for m in jobs}
        rows = []
        for id_, state, date, history in (('bk_grapevine', 'Active', 'May 29, 1933', ''), ('sm_showbiz_hour', 'Open', 'May 29, 1933', ''), ('sm_bounty_dead_only', 'Open', 'May 29, 1933', ''), ('gv_opening', 'Done', 'May 29, 1933', '')):
            m = pick.get(id_)
            if m:
                giver = m.get('giver') or {}
                rows.append(S(Id=id_, Kind='Side', State=state, Title=m['title'], Date=date, Body=m.get('blurb', ''), History=history, LocationId=giver.get('at') or 'grapevine_store', bTracked=state == 'Active', bCanReplay=False, Medals=Arr(), Card=S(Title='', bStory=False, Giver='', Where='', About='', Length='', Pay='', How='', WhyNot='')))
        return rows

    # ---- the map, from the same files as BCMapData.cpp
    def read_map(self):
        source = open(UI + '/BCMapData.cpp').read()
        flat = lambda p: V(p[1] * .01, -p[0] * .01)
        places = [S(Id=l['id'], Type=l['type'], Name=l['name'], Position=V(l['x'], l['z']), Radius=float(l.get('radius', l.get('r', 0)) or 0)) for l in bucket('locations')]
        for id_, name, x, y, r in re.findall(r'\{ TEXT\("(\w+)"\), TEXT\("([^"]+)"\), (-?[\d.]+)f, (-?[\d.]+)f, ([\d.]+)f \}', source):
            if not any(p.Id == id_ for p in places):
                places.append(S(Id=id_, Type='town', Name=name, Position=V(float(x), float(y)), Radius=float(r)))
        net = json.load(open(DATA + '/World/network.json'))
        kinds = {'highway': 'Highway', 'dirt': 'Dirt', 'street': 'Street', 'alley': 'Alley'}
        lines = Arr()
        for field, fixed in (('rivers', 'River'), ('paths', 'Path'), ('edges', None), ('rail', 'Rail')):
            for e in net.get(field, []):
                pts = Arr(flat(p) for p in e['pts'])
                half = e.get('half', 0)
                half = sum(half) / len(half) if isinstance(half, list) else half
                if len(pts) > 1:
                    xs, ys = [p.X for p in pts], [p.Y for p in pts]
                    lines.append(S(Kind=fixed or kinds.get(e.get('kind'), 'Road'), Name=e.get('name') or '', Width=half * .02 if half else 2., Points=pts, Min=V(min(xs), min(ys)), Max=V(max(xs), max(ys))))
        self.map = S(Lines=lines, Lakes=Arr(), Places=Arr(places), FindStreet=lambda v: 'Main Street', FindTown=lambda v: next((p for p in places if p.Radius and (v - p.Position).Size() < p.Radius), None))


def line(speaker, text, **k):
    return S(Speaker=speaker, Text=text, Actor=None, Side=k.get('side', 0.), Left=3., bAmbient=k.get('ambient', False))


def prompt(action, text, **k):
    return S(InputAction=action, Text=text, Detail=k.get('detail', ''), Progress=k.get('progress', -1.), bHold=k.get('hold', False), bCrime=k.get('crime', False), bEnabled=True, Priority=0)


def objective(g, text, title='Lunch', extra=()):
    g.hud.bObjective, g.hud.ObjectiveShown = True, 4.
    g.hud.Line = text
    g.hud.Objective = S(Title=title, Text=text, Extra=Arr(extra), Count=0, Needed=0, TimeLeft=-1., Meter=-1., MeterLabel='', bMeterIsDanger=False)


def with_map(g):
    g.read_map()
    mark = lambda i, kind, at, label, **k: S(Id=i, Kind=kind, Position=point(at), Radius=k.get('radius', 0.), Label=label, bInWorld=False, bEdge=k.get('edge', False), Actor=None, Card=k.get('card') or S(Title='', bStory=False, Giver='', Where='', About='', Length='', Pay='', How='', WhyNot=''))
    card = S(Title='The Outlaw Hour', bStory=False, Giver='Hattie Bloom', Where='at the radio store in Main Street', About='Bring her a record that nobody else in Texas can play on the air.', Length='about 10 minutes', Pay='$60', How='Walk up to Hattie Bloom and press {Interact}.', WhyNot='')
    g.hud.Markers = Arr([mark('run_1', 'objective', (-715, 43), 'Home Bank of Grapevine', edge=True), mark('left_car', 'car', (-690, 66), 'The car you used last', edge=True), mark('story', 'mission_story', (-760, 20), 'Bonnie Parker'), mark('job', 'mission_side', (-640, 90), 'Hattie Bloom', card=card)])
    shops = json.load(open(f'{DATA}/buildings.json'))
    signs = dict(re.findall(r'\{ TEXT\("(\w+)"\), TEXT\("(i_\w+)"\) \}', open(UI + '/BCUISubsystem.cpp').read()))

    g.hud.Houses = Arr([S(Middle=V(b['y']*.01,-b['x']*.01), Size=V(b['w']*.01,b['d']*.01), Yaw=float(b.get('yaw',0))) for b in shops if 'grapevine' in b['id']])
    g.hud.Shops = Arr([S(Place=V(b['x'], b['y'], b['z']), Icon=signs[b['use']], Name=b['name']) for b in shops if b.get('enter') and not b.get('loc') and b['use'] in signs and 'grapevine' in b['id']])
    who = lambda kind, at: S(Kind=kind, Actor=S(Get=lambda: S(GetActorLocation=lambda: point(at)), IsValid=lambda: True))
    g.hud.Blips = Arr([who('Enemy', (-735, 30)), who('Police', (-690, 40)), who('Police', (-680, 75)), who('Friend', (-742, 70))])
    g.hud.GoalOf, g.hud.bWay, g.hud.Way3 = 0, True, point((-715, 43))


# ---------------------------------------------------------------- what is drawn: (page or None for the instruments, preparation, picture behind)
def pause(g):
    objective(g, 'Walk up to the front door')
    g.online.GetCode = lambda: 'K7PQM'
    g.hud.Crew.append(g.friend)


def journal(g):
    objective(g, 'Walk up to the front door')


def shop(g):
    items = bucket('items')
    items = {i['id']: i for i in (items if isinstance(items, list) else items['items'])}
    rows = Arr()
    for i, id_ in enumerate(('bandage', 'coffee', 'sandwich', 'whole_pie', 'rope', 'hacksaw', 'ammo_38', 'crowbar', 'road_map', 'thompson')):
        it = items.get(id_)
        if it:
            rows.append(S(Id=id_, Icon='', Name=it['name'], Sub='', Description=it.get('desc', ''), Price=int(round(it['price'] * 100)), PriceText='', Verb='', bEnabled=True, Why='', Owned=2 if id_ == 'bandage' else 0))
    g.shop = S(Id='grapevine_store', Title='Hobbs General Store', Greeting='Morning. If you do not see it, ask. If I do not have it, you do not need it.', Footer='', Revision=1, Tabs=Arr([S(Name='Buy', Rows=rows, EmptyText=''), S(Name='Sell', Rows=Arr(), EmptyText='')]))


def wheel(g):
    with_map(g)
    h = g.hud
    h.bInCar = h.bDriving = True
    h.Crew.append(g.friend)
    objective(g, 'Drive to the hideout in West Dallas', extra=('Lose the police first',))
    h.ObjectiveShown = 0.
    g.subtitles = Arr([line('Bonnie', "Fourteen dollars and a lunch pail. I hope it's a good lunch."), line('Clyde', "Don't look at me like that. He said the money was in the pail, and it was. Hold on, there's a bend coming.")])


def wanted(g):
    with_map(g)
    h = g.hud
    h.Heat, h.bWanted, h.Hunt, h.HuntOver = 2.4, True, 2, .35
    h.bHolstered, h.WeaponShown, h.Health, h.Clip = False, 1., .62, 2
    h.MoneyShown, h.MoneyChange, h.Bags = 1., 61000, 1
    objective(g, 'Get to the *car*.')
    g.toasts = Arr([S(Text="Dispatcher: Two people with guns at the bank in Grapevine. A dark Ford V8.", Tone='Law', Icon='police', Key='', Age=1., Life=6., Waited=0., bShown=True)])
    h.Prompts = Arr([prompt('Interact', 'Get in', detail='1932 Ford V8 Sedan')])
    h.PromptName = ''


def first(g):
    """The first seconds of a new game: what to do, and the keys."""
    with_map(g)
    h = g.hud
    h.WeaponShown, h.MoneyShown, h.Money = 1., 1., 1200
    h.Line, h.LineAge = 'Go to *Knuckles Doyle*.', 9.
    rows = (('Walk', 'W A S D'), ('Look around', 'Mouse'), ('Run', 'Shift'))
    h.KeyLines = Arr([S(What=a, Keys=Arr(b.split())) for a, b in rows])


def hint(g):
    with_map(g)
    h = g.hud
    h.Hint, h.HintAge, h.HintLife = g.FillKeys("Hold {Aim} to aim."), 2., 8.
    h.PlaceAge = 1.
    h.Prompts = Arr([prompt('Interact', 'Talk', detail='Hold for more'), prompt('Aim', 'Point a gun at him', crime=True)])
    h.PromptName, h.bPromptAt, h.PromptScreen = 'Abner Hobbs', True, V(1050, 520)
    h.Dots = Arr([S(Screen=V(700, 480), Alpha=1., bEnabled=True), S(Screen=V(820, 460), Alpha=.6, bEnabled=False)])


def arrest(g):
    with_map(g)
    view = open(SOURCE + '/BCLaw/Private/BCLawView.cpp').read()
    ask = lambda name: re.search(name + r', TEXT\("((?:[^"\\]|\\.)*)"\)', view)[1]
    g.hud.Custody = 'Jailed'
    g.page = 'Choice'
    rows = ['Pick the lock of the cell', ask('EBCJailChoice::Talk'), 'Climb down from the window', ask('EBCJailChoice::CallOut'), ask('EBCJailChoice::TieRope'), 'Bribe the jailer with $57', 'Pay the fine of $95 and go free']
    g.choice = S(Id='law_jail', Speaker='At the window', Question='You stand on the bunk. You can see the street.\nThe lock: 1 of 4 pins are open. Nobody is near.', Options=Arr(rows), Votes=Arr(), bCanAnswer=True, bOnlyAsked=True, TimeLeft=74., Revision=1)


def how(g):
    title(g)
    g.settings.asked = True


def title(g):
    g.hud.bPlaying = False


def cast(g):
    g.friend.CastId = 'clyde'
    g.hud.Crew.append(g.friend)
    g.online.GetCode = lambda: 'K7PQM'


def mappage(g):
    with_map(g)
    g.hud.Crew.append(g.friend)


def newspaper(g):
    """The morning after, in the words of news.json."""
    g.day = 455
    fill = {'place': 'the Home Bank of Grapevine', 'amount': '$610', 'day': 'Monday', 'robbers': 'A man and a woman', 'n': 'two', 'o': 'Bonnie Parker and Clyde Barrow'}
    rows = [n for n in bucket('news') if n.get('paperName') == 'The Dallas Dispatch' and n.get('body')]
    pick = [n for n in rows if n['id'] == 'news_disp_bank_crowd'] + [n for n in rows if n['event'] == 'quiet' and (n.get('when') or {}).get('from', '1930') <= '1933-05' < (n.get('when') or {}).get('before', '1940')][:6]
    words = lambda t: re.sub(r'\{(\w+)\}', lambda m: fill.get(m[1], m[1]), t)
    news = Arr(S(Headline=words(n['headline']), Body=words(n['body'])[:1].upper() + words(n['body'])[1:], Paper=n['paperName'], Picture='', Day=455) for n in pick)
    news.append(S(Headline='Yesterday', Body='A quiet day.', Paper='The Dallas Dispatch', Picture='', Day=454))
    g.services['IBCLifeInterface'] = S(GetNews=lambda paper, most, out: out.extend(news))


def crew(g):
    pause(g)
    g.friend.bHasPlace, g.friend.Heat = True, 1.4
    g.hud.Crew.append(S(**{**g.friend.__dict__, 'PlayerId': 3, 'Slot': 2, 'Name': 'Alice', 'CastId': 'buck', 'Place': point((-300, 400)), 'Condition': 'Down', 'Heat': 0.}))
    g.hud.Crew.append(S(**{**g.friend.__dict__, 'PlayerId': 4, 'Slot': 3, 'Name': 'Sam', 'CastId': 'blanche', 'bAway': True, 'AwayLeft': 212., 'Heat': 0.}))
    g.online.IsMuted = lambda i: False
    g.online.GetAccess = lambda: 'Local'
    g.online.GetJoinLine = lambda private: 'K7PQM@100.84.12.7' if private else 'K7PQM@192.168.1.20'
    g.services['IBCCombatWorldInterface'] = S(GetFriendlyFire=lambda: True)


def result(g, failed=False):
    m = next(m for m in bucket('missions') if m['id'] == 'bk_grapevine')
    g.hud.Crew.append(g.friend)
    medals = Arr(S(Text=t['text'], bWon=i in (1, 3)) for i, t in enumerate(m['medals']))
    g.mission = S(Id=m['id'], Title=m['title'], Date='May 29, 1933', Giver='', Text=m.get('epilogue') or '', bFinished=not failed, bFailed=failed, bCanPass=failed, bCanAnswer=True, Medals=Arr() if failed else medals, Revision=1, Ready=Arr([2]) if failed else Arr(),
                  LineNames=Arr(['Try again', 'Decided in'] if failed else ['Cash', 'Time', 'Dead']), LineValues=Arr(['1 of 2', '0:24'] if failed else ['$610', '12:41', '0']))
    if failed:
        g.mission.Text = 'Clyde was arrested.'


def offer(g):
    m = next(m for m in bucket('missions') if m['id'] == 'sm_showbiz_hour')
    result(g)
    g.mission.__dict__.update(Title=m['title'], Text=m['blurb'], Giver='', bFinished=False, LineNames=Arr(), LineValues=Arr(), Medals=Arr(S(Text=t['text'], bWon=False) for t in m.get('medals', [])), Ready=Arr([2]))


def epilogue(g):
    g.day = 813
    g.services['IBCRippleInterface'] = S(GetEpilogue=lambda out: out.extend([r['line'] for r in bucket('ripples') if r.get('record') == 'return' and r.get('line')][:5]))


# ---- the instruments, for the sheet hud_now.jpg (hud_sheet.py)
OLD = '/home/user/bonnie-and-clyde-game/docs/unreal/shots/'
STREET, BANK, FIELD, NIGHT = (next((p for p in (ROOT + '/docs/unreal/shots/' + n, OLD + n) if os.path.exists(p)), BACK) for n in ('app1_street_noon.jpg', 'app1_bank_inside.jpg', 'app2_field_road.jpg', 'app2_street_night.jpg'))


def scene(line='', at=None, far='', route=((-716, 60), (-690, 62), (-662, 20)), side=14., edge=None, yaw=20., **k):
    def prepare(g):
        g.read_map()
        h = g.hud
        h.ViewYaw = yaw
        h.Line, h.LineAge, h.bLineShown = line, 2., bool(line)
        strip = lambda side, icon, size, c, goal=False: S(Side=side, Icon=icon, Size=size, Colour=c, bGoal=goal)
        if at or edge:
            h.bWay, h.Way3, h.Route = True, point(route[-1]), Arr(V(*p) for p in route)
            h.Strip.append(strip(side, 'i_goal', 28., Colour(1, 1, 1), True))
            h.Signs = Arr([S(Screen=V(*(at or edge[0])), bEdge=bool(edge), Angle=edge[1] if edge else 0., Icon='i_way', Text='', Sub=far, Colour=Colour(1, 1, 1), Alpha=1., Bar=-1., Goal=0)])
        for name, value in k.items():
            if name == 'police':
                h.Blips = Arr(S(Kind='Police', Actor=S(Get=lambda p=p: S(GetActorLocation=lambda: point(p)), IsValid=lambda: True)) for p in value)
                h.Strip.append(strip(70, 'i_police', 24., Colour(.85, .04, .03)))
            elif name == 'talk':
                g.subtitles = Arr([value])
            elif name == 'friend':
                h.Crew.append(g.friend)
                g.friend.Place = point((-735, 44))
                h.Signs.append(S(Screen=V(*value), bEdge=False, Angle=0., Icon='', Text='Walter', Sub='', Colour=Colour(.06, .30, .85), Alpha=1., Bar=-1., Goal=-1))
            else:
                setattr(h, name, value)
    return prepare


def what(g):
    # E is held, and four things lie within reach.
    scene('', at=(845, 262), far='120 yd')(g)
    g.page = 'Choice'
    g.choice = S(Id='interact', Speaker='', Question='', Options=Arr(['Search the officer', 'Get in', 'Open the door', 'Put the sack down']), Votes=Arr(), bCanAnswer=True, bOnlyAsked=False, TimeLeft=-1., bStopsTheGame=False)


button = lambda words, at, **k: dict(Prompts=Arr([prompt('Interact', words, **k)]), bPromptAt=True, PromptScreen=V(*at))
SCENES = {
    'hud_walk': (scene('Go to the *bank*', at=(845, 262), far='120 yd'), STREET),
    'hud_talk': (scene(at=(845, 262), far='20 yd', talk=S(Speaker='', Text="Ruth! I've been waiting for you. That bank has one guard.", Actor=S(IsValid=lambda: True), Side=0., Left=3., bAmbient=False), **button('Talk', (640, 400))), STREET),
    'hud_gun': (scene('Take the *money*', at=(420, 330), bHolstered=False, **button('Take money', (640, 420), hold=True)), BANK),
    'hud_drive': (scene('Drive to the *hideout*', edge=((1210, 400), 90.), far='1.2 mi', side=130., bInCar=True, bDriving=True, bHintShown=True, Hint='Hold [Space] to brake hard.', HintAge=1., HintLife=5.), FIELD),
    'hud_wanted': (scene('Lose the *police*', police=((-735, 30), (-690, 78)), Heat=2.4, Hunt=1, Health=.55, bInCar=True), FIELD),
    'hud_money': (scene(MoneyShown=2., MoneyChange=2000, Money=3200), STREET),
    'hud_friend': (scene('Meet *Walter*', at=(700, 300), far='30 yd', friend=(560, 350)), STREET),
    'hud_night': (scene('Get back in the *car*', at=(700, 330), far='15 yd', bHolstered=False, Clip=0), NIGHT),
    'hud_why': (scene('Go to the *bank*', Refusal="You can't carry any more", RefusalLife=1.5, bRefusalAt=True, RefusalScreen=V(640, 420)), STREET),
    'hud_dead': (scene(Condition='Dead', Health=0.), STREET)}


# What a page looks like after somebody did something on it: its own variables, before it is built once more
TWO = {
    'reach_two': (scene('', at=(845, 262), far='120 yd', Below=Arr([prompt('EnterVehicle', 'Get in')]), **button('Search the officer', (640, 470), crime=True)), STREET),
    'reach_more': (scene('', at=(845, 262), far='120 yd', Below=Arr([prompt('EnterVehicle', 'Get in'), prompt('Interact', 'More', hold=True)]), **button('Search the officer', (640, 470), crime=True)), STREET)}
LATER = {'pause_more': {'bMore': True}, 'epilogue': {'Shown': 5}, 'truth': {'bTruth': True}, 'settings_keys': {'Tab': 4}, 'settings_reading': {'Tab': 6}}
PAGES = {
    **{k: (None, *v) for k, v in {**SCENES, **TWO}.items()}, 'reach_list': ('Choice', what, STREET),
    'title': ('Title', title, BACK), 'how': ('Title', how, BACK), 'cast': ('Cast', cast, BACK), 'pause': ('Pause', pause, BACK), 'keys': ('Keys', pause, BACK), 'map': ('Map', mappage, None), 'journal': ('Journal', journal, BACK), 'shop': ('Shop', shop, BACK),
    'pause_more': ('Pause', pause, BACK), 'wheel': (None, wheel, WHEEL), 'wanted': (None, wanted, BACK), 'hint': (None, hint, BACK), 'first': (None, first, BACK), 'arrest': ('Choice', arrest, BACK), 'note': ('Note', lambda g: None, BACK), 'join': ('Join', title, BACK), 'host': ('Host', title, BACK), 'pockets': ('Pockets', lambda g: None, BACK),
    'about': ('About', title, BACK), 'newspaper': ('Newspaper', newspaper, BACK), 'settings': ('Settings', lambda g: None, BACK), 'settings_keys': ('Settings', lambda g: None, BACK), 'settings_reading': ('Settings', lambda g: None, BACK), 'crew': ('Crew', crew, BACK),
    'result': ('Result', result, BACK), 'failed': ('Result', lambda g: result(g, True), BACK), 'offer': ('Briefing', offer, BACK), 'epilogue': ('Epilogue', epilogue, BACK), 'truth': ('Epilogue', epilogue, BACK)}


def scale_of(high, wide):
    """The engine's own curve of the size of the interface: there is none in our settings."""
    side, rows = min(high, wide), ((480, .444), (720, .666), (1080, 1.), (8640, 8.))
    for (a, x), (b, y) in zip(rows, rows[1:]):
        if a <= side <= b:
            return x + (y - x) * (side - a) / (b - a)
    return rows[0][1]


def draw(name, size):
    kind, prepare, back = PAGES[name]
    g = Game()
    g.page = kind or ''
    prepare(g)
    w = World(g)
    p = Program(w)
    w.program = p
    g.settings.program = p
    header = open(SOURCE + '/BCCore/Public/Interfaces/BCUIInterface.h').read()
    p.read(re.sub(r'UPROPERTY\([^)]*\)', '', re.search(r'struct BCCORE_API FBCUIArticle\n\{.*?\n\};', header, re.S)[0]))
    p.read(re.search(r'struct FBCSettingDef\n\{.*?\n\};', open(UI + '/BCUISettings.h').read(), re.S)[0])
    for f in ('BCUISettings.cpp', 'BCUIStyle.h', 'SBCPage.h', 'SBCHud.h', 'SBCMap.h', 'BCUIStyle.cpp', 'SBCPage.cpp', 'SBCMap.cpp', 'SBCHud.cpp', 'BCPagesFront.cpp', 'BCPagesGame.cpp', 'BCPagesSettings.cpp', 'BCPageNote.cpp', 'BCPageKeys.cpp', 'BCPageAbout.cpp'):
        if os.path.exists(f'{UI}/{f}'):
            # The paper is a border that only reports to the tests when it is painted.
            p.read(re.sub(r'\tPaper->Reader = Owner;\n', '', open(f'{UI}/{f}').read().replace('SNew(SBCPaper)', 'SNew(SBorder)').replace('TAttribute<float>::CreateLambda(', 'AskNow(').replace('TSharedRef<SBCPaper>', 'TSharedRef<SBorder>')))
    P = Painter(*size, scale_of(size[1], size[0]) * g.settings.values.get('hud.size', 100.) / 100, back)
    if kind in (None, 'Choice'):
        w.draw(w.snew(p, 'SBCHud', [g], None, None), P)
    if kind:
        makers = [f for f in p.functions if f.startswith('BCPages::Make') and f != 'BCPages::Make']
        page = next(x for x in (p.invoke(p.functions[f], [kind, g], None) for f in makers) if x is not None)
        # The button that has the keys when the page opens
        w.done(page)
        if name in LATER:
            page.__dict__.update(LATER[name], LastKey='')
            p.invoke(p.method(page, 'Rebuild')[0], [], page)
        first = p.invoke(p.method(page, 'FindFocus')[0], [], page)
        if first is not None and kind not in ('Note', 'Map'):
            first.focus = True
        w.draw(page, P)
    return P.finish(), P


def main():
    os.makedirs(OUT, exist_ok=True)
    for name in sys.argv[1:] or PAGES:
        for size in SIZES:
            t = time.time()
            picture, P = draw(name, size)
            picture.save(f'{OUT}/pages_{name}_{size[0]}.jpg', quality=80)
            print(f'{name} {size[0]}x{size[1]}: {time.time() - t:.0f} s, page at {getattr(P, "smaller", 1.):.2f}, does not fit: {P.overflow[:6]}', flush=True)


if __name__ == '__main__':
    main()
