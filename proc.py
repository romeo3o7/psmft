import psutil
import sys

print(sys.argv[1])
process = psutil.Process(int(sys.argv[1]))

print(f"process id:",process.pid)
print(f"process name:",process.name())
print(f"process parent:",process.ppid())
memory = process.memory_full_info()

print("RSS:", memory.rss / 1024 / 1024, "MB")
print("USS:", memory.uss / 1024 / 1024, "MB")
print("PSS:", memory.pss / 1024 / 1024, "MB")

# children = process.children(recursive=True)

# for child in children:
 #   print(child.pid, child.name(), end="" )
