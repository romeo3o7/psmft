_returnAllChildren() {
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
_returnNameOFchildren() {
	for pid in $(_returnAllChildren $(pgrep -o $1)); do
		echo $(cat "/proc/$pid/status" | head -n 1)
	done
}

[[ -z $1 ]] || [[ -z $2 ]] && {
	printf "usgae: proc <flag> <process Name>\nFlags:\np:Parent\nmf:Memory footprint\n"
    exit 0
}
parent=$(pgrep -o $2)
[[ -z $parent ]] && { printf "Process not found\n"; exit; }
case $1 in
	p)
		 ppid=$(awk '/^PPid:/ {print $2}' "/proc/"$parent"/status" 2>/dev/null )
		(( ppid == 0 )) && { echo "(its ADAM himself)"; exit 0; }
		 name=$(awk '/^Name:/ {print $2}' "/proc/"$ppid"/status" 2>/dev/null)
		printf "parent:"$name"\nparent Id:"$ppid"\n"
	;;

	mf)
		 pids="$parent $(_returnAllChildren "$parent")"

		[[ -z "$pids" ]] && {
		    echo "process children lookup error" >&2
		    exit 1
		}

		 totalmem=0

		for pid in ${pids}; do
		    psize=$(awk '/^Pss:/ {print $2}' "/proc/$pid/smaps_rollup" 2>/dev/null)

		    [[ -z "$psize" ]] && {
		        echo "can't read file memory (lack of permission): $pid"
		        continue
		    }

		    (( totalmem += psize ))
		done

		printf "%d MB\n" "$(( totalmem / 1024 ))"
	;;

	*) printf "Flag not known";;
esac
exit 0

