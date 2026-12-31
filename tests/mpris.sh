#!/usr/bin/env bash
set -eu

player=$1
ffmpeg=$2
manifest=$3
work=$(mktemp -d)
trap 'kill "${pid:-}" 2>/dev/null || true; rm -rf "$work"' EXIT
export XDG_CONFIG_HOME="$work/config"
export XDG_DATA_HOME="$work/data"
export QT_QPA_PLATFORM=offscreen
export QT_QUICK_BACKEND=software
export QT_MEDIA_BACKEND=ffmpeg

"$ffmpeg" -loglevel error -f lavfi -i 'sine=frequency=440:duration=5' "$work/reference.wav"
"$player" > "$work/output" 2>&1 &
pid=$!
service=org.mpris.MediaPlayer2.younglion
object=/org/mpris/MediaPlayer2
interface=org.mpris.MediaPlayer2.Player
for attempt in {1..60}; do
    if busctl --user get-property "$service" "$object" "$interface" PlaybackStatus >/dev/null 2>&1; then
        break
    fi
    sleep 0.1
done
busctl --user call "$service" "$object" "$interface" OpenUri s "file://$work/reference.wav"
for attempt in {1..25}; do
    status=$(busctl --user get-property "$service" "$object" "$interface" PlaybackStatus)
    if [[ "$status" == 's "Playing"' ]]; then
        break
    fi
    sleep 0.1
done
[[ "$status" == 's "Playing"' ]]
busctl --user get-property "$service" "$object" "$interface" Metadata | grep -q reference.wav
busctl --user call "$service" "$object" "$interface" Pause
[[ $(busctl --user get-property "$service" "$object" "$interface" PlaybackStatus) == 's "Paused"' ]]

track_id() {
    busctl --user get-property "$service" "$object" "$interface" Metadata |
        grep -o '/xyz/younglion/track/[[:alnum:]_]*'
}
first=$(track_id)

# A second queue entry for the exact same URL must restart the source.
# Seek while paused, wait for the backend to expose the new position,
# then open the same URI and ensure playback resumes near its beginning.
busctl --user call "$service" "$object" "$interface" Seek x 2000000
position=0
for attempt in {1..25}; do
    read -r _ position <<< "$(busctl --user get-property "$service" "$object" "$interface" Position)"
    if (( position >= 1500000 )); then
        break
    fi
    sleep 0.1
done
(( position >= 1500000 ))
busctl --user call "$service" "$object" "$interface" OpenUri s "file://$work/reference.wav"
for attempt in {1..25}; do
    status=$(busctl --user get-property "$service" "$object" "$interface" PlaybackStatus)
    read -r _ position <<< "$(busctl --user get-property "$service" "$object" "$interface" Position)"
    if [[ "$status" == 's "Playing"' ]] && (( position < 1500000 )); then
        break
    fi
    sleep 0.1
done
[[ "$status" == 's "Playing"' ]]
(( position < 1500000 ))

second=$(track_id)
[[ "$second" != "$first" ]]
busctl --user call "$service" "$object" "$interface" Pause
busctl --user call "$service" "$object" "$interface" Previous
[[ $(track_id) == "$first" ]]
busctl --user call "$service" "$object" "$interface" Next
[[ $(track_id) == "$second" ]]

# The #71 stream lacks a seek index and its bitrate estimate exceeds 70 s.
"$ffmpeg" -loglevel error -f lavfi -i 'anullsrc=r=44100:cl=stereo:d=5' \
    -f lavfi -i 'anoisesrc=r=44100:d=20:c=pink:s=5:a=0.1' \
    -filter_complex '[0:a][1:a]concat=n=2:v=0:a=1' -ac 2 -q:a 2 -write_xing 0 "$work/variable.mp3"
busctl --user call "$service" "$object" "$interface" OpenUri s "file://$work/variable.mp3"
for attempt in {1..40}; do
    metadata=$(busctl --user get-property "$service" "$object" "$interface" Metadata)
    if [[ "$metadata" == *variable.mp3* && "$metadata" =~ 25[0-9]{6} ]]; then
        break
    fi
    sleep 0.1
done
[[ "$metadata" == *variable.mp3* ]]
grep -Eq '"mpris:length" x 25[0-9]{6} ' <<< "$metadata"
[[ $(busctl --user get-property "$service" "$object" "$interface" CanSeek) == 'b false' ]]

kill "$pid"
wait "$pid" 2>/dev/null || true
unset pid
export XDG_CONFIG_HOME="$work/playback-config"
export XDG_DATA_HOME="$work/playback-data"
"$player" --verify-playback "$work/reference.wav" "$manifest"
