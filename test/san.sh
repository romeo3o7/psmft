#!/usr/bin/bash
[[ -z "$1" ]] && return 1
program=$1
pid=$(pgrep -o $program)
[[ -z $pid ]] && { printf "process not found\n"; exit 1; }
creturn=$(time psmft $pid)
pyreturn=$(time $HOME/projects/psmft/script/proc.py $pid)
shreturn=$(time $HOME/projects/psmft/script/proc.sh $pid)
printf "python:\n%s\nC:\n%s\nbash:\n%s\n" "$pyreturn" "$creturn" "$shreturn"
