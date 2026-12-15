#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <libproc2/pids.h>

typedef struct {
	int pid;
	int ppid;
} Proc;

typedef struct {
	Proc *proc;
	size_t size;
	size_t cap;
} ArrayList;

static int append(ArrayList *list, int pid, int ppid)
{
	if (list->size == list->cap) {
		size_t ncap = list->cap ? list->cap * 2 : 64;
		Proc *temp = (Proc *)realloc(list->proc,ncap*sizeof(*temp));
		if (!temp) return 1;
		list->proc = temp;
		list->cap = ncap;
	}
	list->proc[list->size] = (Proc){ pid, ppid };
	list->size++;
	return 0;
}

static int strtoint(char *arg)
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

static int getattr(char *dest, size_t destsize, const char *path, const char *targetKey)
{
	FILE *file = fopen(path,"r");
	if (!file) {
		printf("open '%s' failed: %s\n",path,strerror(errno));
		return 1;
	}

	char line[256];
	while (fgets(line, sizeof(line), file) != NULL) {
		char *sep = strchr(line,':');
		if (!sep) continue;
		*sep = '\0';
		if (strcmp(line,targetKey) != 0) continue;
		char *value =  sep + 1 ;
		while(isspace((unsigned char)*value)) value++;
		value[strcspn(value, "\n")] = '\0';
		size_t vallen = strlen(value);
		if (vallen >= destsize) {
			printf("getattr: buffer not sufficient\n");
			return 1;
		}
		memcpy(dest,value,vallen);
		dest[vallen] = '\0';
		break;
	}
	fclose(file);
	return 0;
}

static int rtpss(int pid, unsigned long long *pss)
{
	char smapPath[sizeof("/proc/2147483647/smaps_rollup")];
	snprintf(smapPath,sizeof(smapPath),"/proc/%d/smaps_rollup",pid);
	char charpss[32] = {0};
	if (getattr(charpss, sizeof(charpss), smapPath, "Pss")) return 1;
	if (*charpss == '\0') {
		printf("PSS Value possibly Missing for %d\n", pid);
		return 1;
	}
	if (!isdigit((unsigned char)charpss[0])) return 1;
	errno = 0;
	char *end;
	unsigned long long v = strtoull(charpss, &end, 10);
	if (errno == ERANGE || strcmp(end, " kB") != 0) return 1;
	*pss = v / 1024;
	return 0;
}

static int printPname(int pid)
{
	char path[sizeof("/proc/2147483647/status")];
	snprintf(path,sizeof(path),"/proc/%d/status",pid);
	char pname[16] = {0};
	if (getattr(pname, sizeof(pname), path, "Name")) return 1;
	if (*pname == '\0') {
		printf("Value possibly Missing\n");
		return 1;
	}
	printf("process name: %s\n",pname);
	return 0;
}
int main(int argc, char **argv)
{
	if (argc <= 1) {
		printf("provide process id\n");
		return 0;
	}

	int pid = strtoint(argv[1]);
	if (pid <= 0) {
		printf("invalid pid\n");
		return 1;
	}
	if (printPname(pid)) return 1;
	unsigned long long pss = 0;
	if (rtpss(pid,&pss)) return 1;
	printf("process memory: %lluMB\n",pss);

	return 0;
}
