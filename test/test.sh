#!/usr/bin/bash
program=$1
pid=$(pgrep -o $program)
[[ -z $pid ]] && { printf "process not found\n"; exit 1; }
creturn=$(psmft $pid)
pyreturn=$($HOME/projects/psmft/script/proc.py $pid)
printf "python:\n%s\nC:\n%s\n" "$pyreturn" "$creturn"
