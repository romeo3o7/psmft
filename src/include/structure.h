#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <stdlib.h>
#define ull unsigned long long

typedef struct {
	int pid;
	int ppid;
} Proc;

typedef struct {
	Proc *proc;
	size_t len;
	size_t cap;
} ArrayList;
#endif
