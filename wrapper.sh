#!/usr/bin/bash
# psmft i think should explicity require process id.
# id infering is abit complex and messy
script_path=$(readlink -f "${BASH_SOURCE[0]}")
script_dir=$(dirname "$script_path")

if [[ -z "$1" ]]; then
	exit 1
fi

ps=$1
is_number=0
if [[ $1 =~ ^[0-9]+$ ]]; then
	is_number=1
fi

if [[ "$is_number" -eq 0 ]]; then
	ps=$(pgrep -xo -- "$ps")
fi

if [[ -z "$ps" || ! -f /proc/$ps/status ]]; then
	printf "process not found\n"
	exit 1
fi


"$script_dir"/build/release/psmft "$ps"
