#!/bin/bash
# To be read by other scripts with `.`: where a packaged app may write. macOS keeps it in a folder of its own, ~/Library/Containers/<its name>/Data, and
# -abslog to any other place writes nothing, without a word. The first look into that folder makes macOS ask whether the terminal may: Allow.

# app_box <app>: that folder, or nothing when the app runs without one.
app_box() {
	codesign -d --entitlements - "$1" 2>/dev/null | grep -q 'app-sandbox' || return 0
	local name; name="$(plutil -extract CFBundleIdentifier raw "$1/Contents/Info.plist" 2>/dev/null)"
	[ -z "$name" ] || echo "$HOME/Library/Containers/$name/Data"
}
# app_log <app> <file>: the path for -abslog. file: the one that would be used without the box.
app_log() {
	local box; box="$(app_box "$1")"
	if [ -n "$box" ]; then echo "$box/tmp/$(basename "$2")"; else echo "$2"; fi
}
