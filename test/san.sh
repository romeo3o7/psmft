#!/usr/bin/bash
[[ -z "$1" ]] && exit 1
program=$1
pid=$(pgrep -o $program)
[[ -z $pid ]] && { printf "process not found\n"; exit 1; }
creturn=$($HOME/projects/psmft/build/release/psmft $pid)
pyreturn=$($HOME/projects/psmft/script/proc.py $pid)
shreturn=$($HOME/projects/psmft/script/proc.sh $pid)
printf "python:\n%s\nC:\n%s\nbash:\n%s\n" "$pyreturn" "$creturn" "$shreturn"
