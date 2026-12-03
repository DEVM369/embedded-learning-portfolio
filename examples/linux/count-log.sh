#!/bin/sh

if [ "$#" -ne 1 ] || [ ! -f "$1" ] || [ ! -r "$1" ]; then
    printf 'usage: sh count-events.sh LOG_FILE\n' >&2
    exit 2
fi

info=0
warn=0
invalid=0

count_line() {
    case "$1" in
        *'|'*'|'*) ;;
        *) return 1 ;;
    esac
    seconds=${1%%|*}
    rest=${1#*|}
    level=${rest%%|*}
    message=${rest#*|}
    case "$seconds" in
        ''|*[!0-9]*) return 1 ;;
    esac
    case "$message" in
        ''|*'|'*) return 1 ;;
    esac
    case "$level" in
        INFO) info=$((info + 1)) ;;
        WARN) warn=$((warn + 1)) ;;
        *) return 1 ;;
    esac
    return 0
}

while IFS= read -r line || [ -n "$line" ]; do
    if ! count_line "$line"; then
        invalid=$((invalid + 1))
    fi
done < "$1"

printf 'INFO=%d WARN=%d INVALID=%d\n' "$info" "$warn" "$invalid"
[ "$invalid" -eq 0 ]
