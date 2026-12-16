#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include "include/structure.h"
#include "include/gp.h"

int append(ArrayList *list, int pid, int ppid)
{
	if (list->len == list->cap) {
		size_t ncap = list->cap ? list->cap * 2 : 64;
		Proc *temp = (Proc *)realloc(list->proc,ncap*sizeof(*temp));
		if (!temp) return 1;
		list->proc = temp;
		list->cap = ncap;
	}
	list->proc[list->len] = (Proc){ pid, ppid };
	list->len++;
	return 0;
}

int strtoint(char *arg)
{
	int pid = 0;
	size_t slen = strlen(arg);
	// 1 is valid pid
	if (slen == 0) return -1;

	for (size_t i = 0; i < slen; i++) {
		char c = arg[i];
		if (c >= '0' && c <= '9') {
				// int_max / 10 == thershold
			if (pid > INT_MAX / 10 ||
				// append up to 7 only if pid == thershold
					(pid == INT_MAX / 10 && c - '0' > 7)) return -1;
			pid = (pid * 10) + (c - '0');
			continue;
		}
		return -1;
	}
	return pid;
}

