#!/usr/bin/python3.15
import sys
import psutil

root = psutil.Process(int(sys.argv[1]))
total_uss = 0
total_pss = 0

for p in [root, *root.children(recursive=True)]:
    try:
        mem = p.memory_full_info()
        total_uss += mem.uss
        total_pss += mem.pss
    except (psutil.NoSuchProcess, psutil.AccessDenied):
        continue

print(f"PSS: {total_pss // 1024 // 1024} MB")
print(f"USS: {total_uss // 1024 // 1024} MB")
