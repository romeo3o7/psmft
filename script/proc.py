#!/usr/bin/python3.15
import sys
import psutil

root = psutil.Process(int(sys.argv[1]))
total = 0
for p in [root, *root.children(recursive=True)]:
    try:
        pss = p.memory_full_info().pss // 1024 // 1024
        total += pss
    except (psutil.NoSuchProcess, psutil.AccessDenied):
        continue
print("total", total, "MB")
