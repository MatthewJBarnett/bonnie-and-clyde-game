#!/usr/bin/env python3
"""The Esc menu has only what belongs in one. Matthew, 31 December 2026: "wth are they doing in the main menu when you press escape?" """
import pathlib, re, sys
text = (pathlib.Path(__file__).resolve().parent.parent / 'unreal/BonnieClyde/Source/BCUI/Private/BCPagesGame.cpp').read_text()
start = text.find('class SBCPausePage')
page = text[start:text.find('\n\t};', start)] if start >= 0 else ''
if not page:
    sys.exit('menu: SBCPausePage was not found; tell this check where the Esc menu is now')
wrong = [word for word in ('RequestMinigame', 'EBCMinigame', 'saxophone', 'dice', 'poem', 'fishing') if re.search(word, page, re.I)]
if wrong:
    sys.exit('menu: games do not belong into the Esc menu, found ' + ', '.join(wrong))
print('menu: nothing in the Esc menu that does not belong there')
