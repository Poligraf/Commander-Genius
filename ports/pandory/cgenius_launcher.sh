#!/bin/sh
# Commander Genius (Commander Keen) launcher for Pandory DX. Lives in <card>/roms_pandory/scripts/;
# the program is in <card>/pandory/cgenius/. Put your Keen games in <card>/pandory/cgenius/games/.
BIN_NAME="CGeniusExe"
GAME_DIR=""
for DIR in \
    "/media/usb0/pandory/cgenius" \
    "/media/sdcard/pandory/cgenius" \
    "/mnt/sdcard/pandory/cgenius" \
    "/media/mmcblk1p1/pandory/cgenius"
do
    if [ -x "${DIR}/${BIN_NAME}" ]; then GAME_DIR="$DIR"; break; fi
done
if [ -z "$GAME_DIR" ]; then echo "ERROR: Could not find ${BIN_NAME}" >&2; exit 1; fi
cd "$GAME_DIR" || exit 1
mkdir -p games
LOG="${GAME_DIR}/cgenius.log"
[ -e "${GAME_DIR}/nolog" ] && LOG=/dev/null
for GOV in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
    echo performance > "$GOV" 2>/dev/null
done
echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null)" > "$LOG"
echo "stack limit: $(ulimit -s), $(grep -E 'MemFree' /proc/meminfo 2>/dev/null | head -1)" >> "$LOG"
echo "games: $(ls games 2>/dev/null | tr '\n' ' ')" >> "$LOG"
# Sound: the stock sound setup, then the stock card ("default" can be busy).
[ -x /usr/bin/av_config_hp.sh ] && /usr/bin/av_config_hp.sh --set-playback internal >/dev/null 2>&1
amixer cset name='Playback Path' 'HP' >/dev/null 2>&1
AUDIODEV=internal; export AUDIODEV
HOLD=""
for P in $(fuser /dev/snd/pcmC*p 2>/dev/null); do
    case "$P" in *[!0-9]*) continue ;; esac
    HOLD="$HOLD $P($(cat /proc/$P/comm 2>/dev/null))"
done
echo "audio: /tmp/alsa_device.cfg = $(cat /tmp/alsa_device.cfg 2>/dev/null), AUDIODEV=$AUDIODEV, card held by:${HOLD:- nobody}" >> "$LOG"
echo "volume: mixer at $(amixer cget name='Master Playback Volume' 2>/dev/null | sed -n 's/.*: values=//p')" >> "$LOG"
# CG_SCALE=integer|fit|stretch : how the picture fills the screen (default: integer, from the Display menu)
# CG_PROFILE=1 logs frame timing every 120 frames.
# libs/ holds SDL2_image for the Pandora Box DX 1.1 (board K6216), which does not have it. The box's own libraries come first, so every other box uses its own.
HOME="$GAME_DIR" \
LD_LIBRARY_PATH="${LD_LIBRARY_PATH:+$LD_LIBRARY_PATH:}/lib:/usr/lib:$GAME_DIR/libs" \
CG_PROFILE=1 \
    ./"$BIN_NAME" >> "$LOG" 2>&1
EXIT_CODE=$?
echo "${BIN_NAME} exit code: $EXIT_CODE (128 + n: killed by signal n)" >> "$LOG"
exit "$EXIT_CODE"
