"""The key table of the game, read from the C++."""
import re
from slate import SOURCE, UI, Key


def table():
    """[(binding, gamepad, key)] in the order of the controls screen."""
    text = open(SOURCE + '/BCCore/Private/BCInputSubsystem.cpp').read()
    out = []
    for action, suffix, key, pad in re.findall(r'\{ (?:BCInput::)?(\w+), TEXT\("([^"]*)"\), \w+, EPush::\w+, EKeys::(\w+), (true|false) \}', text):
        out.append((action + suffix, pad == 'true', key))
    return out


def labels(mac=True):
    text = open(UI + '/BCUISubsystem.cpp').read()
    short = re.search(r'FString UBCUISubsystem::GetKeyLabel\(const FKey& Key\)\n\{(.*?)\n\}', text, re.S)[1]
    out = {}
    for key, a, b, c in re.findall(r'\{ EKeys::(\w+), (?:PLATFORM_MAC \? TEXT\("([^"]*)"\) : TEXT\("([^"]*)"\)|TEXT\("([^"]*)"\)) \}', short):
        word = (a if mac else b) or c
        out[key] = re.sub(r'\\u([0-9a-fA-F]{4})', lambda m: chr(int(m[1], 16)), word)
    return out


def label(binding, pad=False, mac=True):
    if binding == 'Horn' and not pad:
        # Its own key is one of the extra ones. A click does it.
        binding = 'Fire'
    rows, names = table(), labels(mac)
    key = binding if isinstance(binding, Key) else next((k for b, p, k in rows if b == binding and p == pad), None) or next((k for b, p, k in rows if b == binding), '?')
    digits = dict(zip('One Two Three Four Five Six Seven Eight Nine Zero'.split(), '1234567890'))
    return names.get(key, digits.get(key, str(key)))


def bindings():
    """The rows of the settings page: (binding, gamepad, key, context, whether it can be changed)."""
    text = open(SOURCE + '/BCCore/Private/BCInputSubsystem.cpp').read()
    words = dict(re.findall(r'inline const FName (\w+) = TEXT\("(\w+)"\)', open(SOURCE + '/BCCore/Public/BCInputSubsystem.h').read()))
    return [(words.get(action, action) + suffix, pad == 'true', key, words.get(context, context), push not in ('Mouse', 'Stick', 'Wheel'))
            for action, suffix, context, push, key, pad in re.findall(r'\{ (?:BCInput::)?(\w+), TEXT\("([^"]*)"\), (?:BCInput::)?(\w+), EPush::(\w+), EKeys::(\w+), (true|false) \}', text)]
