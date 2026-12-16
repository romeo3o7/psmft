#!/usr/bin/bash

program=$1
creturn=$(psmft $(pgrep -o $program))
pyreturn=$($HOME/projects/psmft/script/proc.py $(pgrep -o $program))
printf "p: %s\nC: %s\n" "$pyreturn" "$creturn"
