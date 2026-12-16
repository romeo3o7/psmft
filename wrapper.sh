#!/usr/bin/bash
# psmft i think should explicity require process id.
# id infering is abit complex and messy
ps_name=$1
[[ -z "$1" ]] && exit 1
ps_id=$(pgrep -o "$ps_name")
[[ -z "$ps_id" ]] && { printf "process not found\n"; exit 1;}
/home/romeo/projects/psmft/build/release/psmft "$ps_id"
