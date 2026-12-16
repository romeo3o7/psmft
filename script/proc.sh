#!/usr/bin/bash
_returnAllChildren() {
    local child
    # $# = args
    (( $# == 0 )) && return
    if (( $# == 1 )); then
        child=$(pgrep -P "$1")
    else
        child=$(for i in "$@"; do pgrep -P "$i"; done )
    fi

    echo "$child"
    _returnAllChildren ${child}
}

parent=$1
pids="$parent $(_returnAllChildren "$parent")"

[[ -z "$pids" ]] && {
    echo "process children lookup error" >&2
    exit 1
}

pstotalpss=0
pstotaluss=0
for pid in ${pids}; do
    psize=$(awk '/^Pss:/ {print $2}' "/proc/$pid/smaps_rollup" 2>/dev/null)
    Private_Clean=$(awk '/^Private_Clean:/ {print $2}' "/proc/$pid/smaps_rollup" 2>/dev/null)
    Private_Dirty=$(awk '/^Private_Dirty:/ {print $2}' "/proc/$pid/smaps_rollup" 2>/dev/null)
    [[ -z "$psize" ]] && {
        echo "can't read file memory (lack of permission): $pid"
        continue
    }
    (( pstotalpss += psize ))
    (( pstotaluss += Private_Clean + Private_Dirty ))
done

printf "Pss: %d MB\n" "$(( pstotalpss / 1024 ))"
printf "Uss: %d MB\n" "$(( pstotaluss / 1024 ))"

exit 0
