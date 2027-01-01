#!/bin/bash
# The first check after compiling, without a person: is this build worth playing? Under 60 minutes, usually about 43.
#   Scripts/check_next.sh                 everything
#   Scripts/check_next.sh short           is the short game fit to be given away? The bank and fifteen more, in 20 minutes at most. Table and pictures: Saved/CheckNext/morning
#   Scripts/check_next.sh walk shoot      only these: start title newgame intro fear job2 ready walk talk shoot drive runover fences moves shop rob mug jack arrest nojail cell shot hud street reach whole save load again leave twice die keys job caught scenes bank two sound heard
#   Scripts/check_next.sh sound           only what one hears: eight short recordings, sound_*.wav, measured in dB. The computer must not be silent for it: the game plays aloud
#   MINUTES=60 Scripts/check_next.sh      more time, for a computer that starts slowly
#   SCREEN=0 Scripts/check_next.sh        without windows and pictures
# Before: compile (Scripts/build_mac.sh) and build L_Grapevine (Scripts/build.sh assets). Hands off while it runs: windows open and close by themselves.
# Every test has its own time limit. A crash or a hang costs that test alone: the program is started again with the rest.
# Result: Saved/CheckNext/send_back.txt, and a picture of every test beside it. Exit code 0: all passed. 1: something failed or did not run. 2: it could not begin.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
. Scripts/reporters.sh
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
[ -f Content/Generated/Slice/L_Grapevine.umap ] || { echo "The map L_Grapevine has not been built: Scripts/build.sh assets" >&2; exit 2; }

SOLO="start title newgame intro ready walk talk shoot drive runover fences moves shop rob fear mug jack job2 arrest nojail cell shot hud street reach whole save load again leave twice die keys job caught scenes"
ALL="$SOLO bank two sound heard"
QUIET=(-nosound); RUN=one_player
# What the short game is made of. People are talked to and robbed before anybody is shot, or the street would be empty.
SHORT="start title newgame intro hud reach whole talk rob fear mug jack job2 shoot runover arrest nojail shot save load"
ORDER="$SOLO"; IS_SHORT=0
if [ "${1:-}" = short ]; then IS_SHORT=1; ORDER="$SHORT"; set -- $SHORT bank; MINUTES="${MINUTES:-20}"; BANK_SECONDS="${BANK_SECONDS:-300}"; fi
WANTED="${*:-$ALL}"
for name in $WANTED; do case " $ALL " in *" $name "*) ;; *) echo "No such test: $name. There are: $ALL" >&2; exit 2 ;; esac; done
OUT="$PWD/Saved/CheckNext"; STEPS="$OUT/steps.txt"; RESULTS="$OUT/results.txt"
mkdir -p "$OUT" Saved/Logs
BEGAN=$(date +%s); END=$((BEGAN + ${MINUTES:-58} * 60))
# The results of the last time go into a folder of their own. Nothing is deleted.
if [ -f "$OUT/send_back.txt" ] || [ -f "$RESULTS" ]; then
	mkdir -p "$OUT/before_$BEGAN"
	find "$OUT" -maxdepth 1 -type f -exec mv {} "$OUT/before_$BEGAN/" \;
fi
: >"$RESULTS"
# This check plays as a user of its own, new each time, so that no saved game is there at the start and nobody's own is touched.
WHO="check$BEGAN"
if [ "${SCREEN:-1}" = 0 ]; then LOOK=(-nullrhi); else LOOK=(-windowed -ResX=1280 -ResY=720); fi
PID=""; GUEST=""
stop_game() { # only the program that this script has started, and the second player whom that program has started
	local one game="$PID" guests="$GUEST"
	[ -z "$GUEST" ] || kill $GUEST 2>/dev/null
	GUEST=""
	[ -n "$PID" ] || return 0
	kill "$PID" 2>/dev/null; for _ in 1 2 3 4 5 6; do kill -0 "$PID" 2>/dev/null || break; sleep "${NAP:-1}"; done
	kill -9 "$PID" 2>/dev/null; wait "$PID" 2>/dev/null; PID=""
	# The name of the log: bank() has one of its own.
	for one in $game $guests; do crc_after "$one" "${log:-${LOG:-}}"; done
}
# As on the Mac of the first player: a half made large map lies there, and Grapevine has to open all the same. Only what is missing is put there, and taken away again.
FAKES="$PWD/Saved/CheckNext_fakes.txt"
no_fakes() { [ -f "$FAKES" ] && while IFS= read -r one; do [ -s "$one" ] && ! grep -q "check_next" "$one" || rm -f "$one"; done <"$FAKES"; rm -f "$FAKES"; }
no_fakes
for one in Content/Data/world_ready.txt Content/Generated/World/BC_World.umap; do
	[ -e "$one" ] || { mkdir -p "$(dirname "$one")"; echo "$one" >>"$FAKES"; echo "check_next" >"$one"; }
done
trap 'stop_game; no_fakes' EXIT; trap 'exit 130' INT TERM
if command -v caffeinate >/dev/null; then caffeinate -dims -w $$ & fi

left() { echo $((END - $(date +%s))); }
result() { # passed, failed or "not run", name, words
	printf '%s\t%s\t%s\n' "$1" "$2" "$3" >>"$RESULTS"
	printf '%-8s %-8s %s\n' "$1" "$2" "$3"
}
first_error() { # the first line of a log that says what went wrong
	[ -f "$1" ] || { echo "no log was written"; return; }
	local line
	line="$(grep -m1 -E "Fatal error|Assertion failed|Unhandled Exception|Critical error: *[^ =]" "$1")"
	[ -n "$line" ] || line="$(grep -m1 -E "Ensure condition failed|: Error: " "$1")"
	[ -n "$line" ] || line="no error in the log. Its last line: $(tail -n 1 "$1")"
	printf '%s' "$line" | tr '\t\r\n' '   ' | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-260
}
limit_of() { # seconds without news from this step: its own limit, and the time to open a world first
	case "$1" in start) echo 420 ;; sound) echo 730 ;; scenes) echo 720 ;; heard) echo 440 ;; intro) echo 440 ;; runover) echo 390 ;; job2) echo 540 ;; newgame|load|keys) echo 260 ;; arrest) echo 440 ;; talk) echo 300 ;; twice|leave|die|job|caught) echo 480 ;; whole) echo 520 ;; cell|hud|street|reach|nojail) echo 260 ;; *) echo 330 ;; esac
}
without() { echo " $TODO " | sed "s/ $1 / /; s/^ *//; s/ *$//"; }

# ---------------------------------------------------------------- one player, one program, step after step
alone() {
TODO=""; for name in $ORDER; do case " $WANTED " in *" $name "*) TODO="$TODO $name" ;; esac; done
TODO="${TODO# }"; STARTS=0; TITLE=1
case " $TODO " in *" title "*|*" newgame "*) ;; *) TITLE=0 ;; esac
while [ -n "$TODO" ]; do
	WHY=""; [ "$STARTS" -ge 6 ] && WHY="the program was started six times before"; [ "$(left)" -lt 60 ] && WHY="the time was over"
	if [ -n "$WHY" ]; then for name in $TODO; do result "not run" "$name" "$WHY"; done; break; fi
	STARTS=$((STARTS + 1)); LOG="$OUT/${RUN}_$STARTS.log"; : >"$STEPS"
	EXTRA=(); [ "$TITLE" = 1 ] || EXTRA=(-BCSkipTitle)
	"$EDITOR" "$PWD/BonnieClyde.uproject" -game -unattended ${QUIET[@]+"${QUIET[@]}"} -nosplash -BCUser="$WHO" -dpcvars=bc.Cars.Watch=1 -BCCheck="$(echo "$TODO" | tr ' ' ',')" "${LOOK[@]}" ${EXTRA[@]+"${EXTRA[@]}"} -abslog="$LOG" >/dev/null 2>&1 &
	PID=$!; SEEN=0; NOW_STEP=""; NEWS=$(date +%s); WHY=""; FINISHED=0
	while :; do
		ALIVE=1; kill -0 "$PID" 2>/dev/null || ALIVE=0
		LINES=$(wc -l <"$STEPS")
		while [ "$SEEN" -lt "$LINES" ]; do
			SEEN=$((SEEN + 1)); NEWS=$(date +%s); LINE="$(sed -n "${SEEN}p" "$STEPS")"
			case "$LINE" in
				"begin "*) NOW_STEP="${LINE#begin }" ;;
				"yes "*|"NO "*)
					REST="${LINE#* }"; NAME="${REST%%:*}"; NOW_STEP=""
					if [ "${LINE%% *}" = yes ]; then result passed "$NAME" "${REST#*: }"; else result failed "$NAME" "${REST#*: } | $(first_error "$LOG")"; fi
					TODO="$(without "$NAME")" ;;
				finished) FINISHED=1 ;;
			esac
		done
		[ "$ALIVE" = 1 ] || { WHY="the program ended"; break; }
		# "finished" and still there: it has a quarter of a minute to close.
		if [ "$FINISHED" = 1 ] && [ $(($(date +%s) - NEWS)) -gt 15 ]; then break; fi
		LIMIT="$(limit_of "${NOW_STEP:-start}")"; [ "$SEEN" -gt 0 ] || LIMIT=600
		LIMIT="${HANG:-$LIMIT}"
		if [ $(($(date +%s) - NEWS)) -gt "$LIMIT" ]; then WHY="it hung for $LIMIT s"; break; fi
		if [ "$(left)" -le 0 ]; then WHY="the time was over"; break; fi
		sleep "${NAP:-1}"
	done
	stop_game
	if [ "$FINISHED" = 0 ]; then
		if [ "$SEEN" = 0 ]; then NOW_STEP="${TODO%% *}"; fi
		if [ -n "$NOW_STEP" ]; then result failed "$NOW_STEP" "$WHY | $(first_error "$LOG")"; TODO="$(without "$NOW_STEP")"; fi
	fi
	# The pages of the start are tried once. After that straight into a game.
	case " $TODO " in *" title "*) ;; *) TITLE=0 ;; esac
	case " $TODO " in *" newgame "*) if [ "$TITLE" = 0 ]; then result "not run" newgame "the first page did not work"; TODO="$(without newgame)"; fi ;; esac
	# Whatever is left after a clean end would only be asked for again.
	if [ "$FINISHED" = 1 ] && [ -n "$TODO" ]; then for name in $TODO; do result "not run" "$name" "the program did not begin it"; done; TODO=""; fi
done
}

# ---------------------------------------------------------------- the bank job, alone and with a second program that joins
bank() { # name, test, longest time in seconds
	local name="$1" test="$2" limit="$3" log="$OUT/$1.log" guest="$PWD/Saved/Logs/SliceGuest.log" since why="" said no
	if [ "$(left)" -lt 150 ]; then
		[ "$test" = TwoPlayers ] && result "not run" join "the time was over"
		result "not run" "$name" "the time was over"; return
	fi
	[ "$(left)" -ge "$limit" ] || limit="$(left)"
	[ -f "$guest" ] && : >"$guest"
	"$EDITOR" "$PWD/BonnieClyde.uproject" -game -BCSkipTitle -unattended -nosound -nosplash "${LOOK[@]}" -abslog="$log" -ExecCmds="Automation RunTests BC.Slice.$test;Quit" >/dev/null 2>&1 &
	PID=$!; since=$(date +%s)
	while kill -0 "$PID" 2>/dev/null; do
		GUEST="$(pgrep -P "$PID" -f -- -BCGuest | tr '\n' ' ')"
		if grep -q "SLICE .* result:" "$log" 2>/dev/null; then sleep "${NAP:-10}"; break; fi
		if [ $(($(date +%s) - since)) -gt "$limit" ]; then why="longer than $((limit / 60)) minutes"; break; fi
		sleep "${NAP:-1}"
	done
	stop_game
	said="$(grep -o "SLICE .* result: .*" "$log" 2>/dev/null | head -n 1)"
	no="$(grep -oh "SLICE [a-z]* *[0-9]* NO .*" "$log" 2>/dev/null | head -n 1 | cut -c1-200)"
	if [ "$test" = TwoPlayers ]; then
		if grep -q "SLICE .* yes  the second player joins" "$log" 2>/dev/null && grep -q "SLICE .* yes  joins the host" "$guest" 2>/dev/null; then result passed join "a second program joins, and both have a body"
		else result failed join "nobody joined | $(first_error "$([ -s "$guest" ] && echo "$guest" || echo "$log")")"; fi
	fi
	case "$said" in
		*", 0 NO") result passed "$name" "${said##*result: }" ;;
		"") result failed "$name" "${why:-the program ended} | $(first_error "$log")" ;;
		*) result failed "$name" "${said##*result: }. First: $no" ;;
	esac
	{ echo "== $name"; grep -o "SLICE .*" "$log" 2>/dev/null | awk '!seen[$0]++'; [ "$test" = TwoPlayers ] && grep -o "SLICE .*" "$guest" 2>/dev/null | awk '!seen[$0]++'; } >>"$OUT/bank_steps.txt"
}
touch "$RESULTS.mark"
# In the short check the bank comes first: it matters most, and the time may run out.
[ "$IS_SHORT" = 1 ] || alone
case " $WANTED " in *" bank "*) bank bank Alone "${BANK_SECONDS:-540}" ;; esac
[ "$IS_SHORT" = 0 ] || alone
case " $WANTED " in *" two "*) bank two TwoPlayers "${TWO_SECONDS:-720}" ;; esac
# What one hears needs a program with sound, so it has one of its own.
case " $WANTED " in *" sound "*|*" heard "*) KEPT="$ORDER"; ORDER="sound heard"; QUIET=(); RUN=sound; alone; ORDER="$KEPT" ;; esac
# Whoever fell through the town was put back, and the step went on: that is a fault all the same.
FELL="$(grep -h -m1 -E "Fell through the ground|No floor:" "$OUT"/*.log 2>/dev/null | head -n 1 | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-260)"
if [ -n "$FELL" ]; then result failed ground "$FELL"; else result passed ground "nobody fell through the town"; fi
[ -d Saved/Screenshots ] && find Saved/Screenshots -name 'Slice*.png' -newer "$RESULTS.mark" -exec cp {} "$OUT/" \;

# ---------------------------------------------------------------- a table for docs/MORNING.md, with a picture of each
label_of() {
	case "$1" in
		start) echo "The game starts" ;; title) echo "First page" ;; newgame) echo "New game" ;; intro) echo "The first scene" ;; fear) echo "Fear in a robbery" ;; scenes) echo "All scenes and talks, also skipped" ;; job2) echo "The second job, from start to pay" ;; hud) echo "Map, compass and gun on the screen" ;; talk) echo "Talking to people" ;;
		bank) echo "The bank job, from start to pay" ;; rob) echo "Robbing the store" ;; mug) echo "Robbing somebody in the street" ;; jack) echo "Taking a car from its driver" ;;
		shoot) echo "Shooting somebody" ;; reach) echo "Everything near can be done" ;; whole) echo "The town is never half there" ;; nojail) echo "Free again after every arrest and death" ;; runover) echo "Hitting people with a car" ;; arrest) echo "Being arrested" ;; shot) echo "Dying" ;; save) echo "Saving" ;; load) echo "Loading" ;; sound) echo "Voices, cars, shots, street and cafe by ear" ;; heard) echo "Who is heard after what happens in the street" ;; *) echo "$1" ;;
	esac
}
picture_of() { # the moment that matters, or how the step ended
	local found="" file
	if [ "$1" = bank ]; then set -- SliceEnd_Alone_host SliceMoney_host; elif [ "$1" = intro ]; then set -- intro_2 intro_1 intro_NO; elif [ "$1" = job2 ]; then set -- job2_a3_marks job2_a2_button job2_a1_opal job2_NO; elif [ "$1" = fear ]; then set -- fear_2 fear_1 fear_NO; else set -- "$1_yes" "$1_moment" "$1_NO"; fi
	for file in "$@"; do [ -f "$OUT/$file.png" ] && found="$OUT/$file.png"; done
	echo "$found"
}
# In all of it: does a car that is only just there bounce? bc.Cars.Watch writes a line for each. A driven one goes over kerbs, so only the empty ones count.
QUIET_CARS="$(cat "$OUT"/*.log 2>/dev/null | grep -c "CARS WATCH yes: [^,]*, empty")"; BOUNCED="$(cat "$OUT"/*.log 2>/dev/null | grep -o "CARS WATCH NO: [^,]*, empty.*" | sort | uniq -c | sort -rn)"
if [ -n "$BOUNCED" ]; then result failed cars "$(echo "$BOUNCED" | wc -l | tr -d ' ') parked cars moved by themselves, $QUIET_CARS did not. First: $(echo "$BOUNCED" | head -n 1 | sed 's/^ *[0-9]* //')"
elif [ "$QUIET_CARS" -gt 0 ]; then result passed cars "$QUIET_CARS parked cars, none moved by itself"; fi
MORNING="$OUT/morning"
if [ -d "$MORNING" ]; then mkdir -p "$OUT/before_$BEGAN"; mv "$MORNING" "$OUT/before_$BEGAN/"; fi
mkdir -p "$MORNING"
{
	echo "| What | Works | What happened | Picture |"
	echo "|---|---|---|---|"
	for name in bank $ORDER sound heard; do
		ROW="$(awk -F'\t' -v name="$name" '$2 == name {print $1 "\t" $3; exit}' "$RESULTS")"
		[ -n "$ROW" ] || continue
		STATE="${ROW%%$'\t'*}"; SAID="${ROW#*$'\t'}"; SAID="${SAID%% | *}"; SAID="$(printf '%s' "$SAID" | tr '|' '/')"
		[ "$name" != bank ] || SAID="the whole job is played with the keys, step by step: $SAID"
		case "$STATE" in passed) STATE=yes ;; failed) STATE="**no**" ;; *) STATE="not tried" ;; esac
		LINK=""; FROM="$(picture_of "$name")"
		if [ -n "$FROM" ]; then
			if command -v sips >/dev/null && sips -s format jpeg "$FROM" --out "$MORNING/$name.jpg" >/dev/null 2>&1; then FILE="$name.jpg"; else cp "$FROM" "$MORNING/$name.png"; FILE="$name.png"; fi
			LINK="[picture](unreal/shots/check/$FILE)"
		fi
		echo "| $(label_of "$name") | $STATE | $SAID | $LINK |"
	done
} >"$MORNING/table.md"

# ---------------------------------------------------------------- one short file
count() { awk -F'\t' -v what="$1" '$1 == what {n++} END {print n + 0}' "$RESULTS"; }
{
	echo "check_next.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, version $(git rev-parse --short HEAD 2>/dev/null || echo unknown), $(basename "${EDITOR%%/Engine/Binaries/*}"), $((($(date +%s) - BEGAN + 59) / 60)) minutes"
	echo "$(count passed) passed, $(count failed) failed, $(count 'not run') not run"
	for what in failed "not run" passed; do
		[ "$(count "$what")" = 0 ] || { echo; echo "$what" | tr '[:lower:]' '[:upper:]'; awk -F'\t' -v what="$what" '$1 == what {printf "  %-8s %s\n", $2, $3}' "$RESULTS"; }
	done
	grep -h "SLICE measured" "$OUT/bank_steps.txt" 2>/dev/null | sed 's/^SLICE measured/  police  /' | sort -u
	[ -f "$OUT/sound.txt" ] && { echo; echo "SOUND (0 dB is the loudest a file can hold)"; cat "$OUT/sound.txt"; echo "To listen: $(find "$OUT" -maxdepth 1 -name 'sound_*.wav' | sort | tr '\n' ' ')"; }
	echo; echo "For docs/MORNING.md: Saved/CheckNext/morning/table.md. Its pictures lie beside it and belong into docs/unreal/shots/check."
	echo "Pictures: $(find "$OUT" -maxdepth 1 -name '*.png' | wc -l | tr -d ' ') in Saved/CheckNext. Every step of the bank: bank_steps.txt. Every line of the conversations: talk.txt. Logs: *.log"
} | sed "s#$HOME#~#g" >"$OUT/send_back.txt"
echo; cat "$OUT/send_back.txt"
[ "$(count failed)" = 0 ] && [ "$(count 'not run')" = 0 ]
