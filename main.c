#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <libproc2/pids.h>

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


static int append(ArrayList *list, int pid, int ppid)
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

static int takepicture(ArrayList *out)
{
	enum pids_item items[] = { PIDS_ID_PID, PIDS_ID_PPID };
	enum { PID, PPID };

	struct pids_info *info = NULL;
	if (procps_pids_new(&info, items, sizeof items / sizeof items[0]) < 0)
		return 1;

	struct pids_fetch *all = procps_pids_reap(info, PIDS_FETCH_TASKS_ONLY);
	if (!all) {
		procps_pids_unref(&info);
		return 1;
	}

	for (int i = 0; i < all->counts->total; i++) {
		struct pids_stack *s = all->stacks[i];
		if (append(out, PIDS_VAL(PID, s_int, s), PIDS_VAL(PPID, s_int, s))) {
			procps_pids_unref(&info);
			return 1;
		}
	}
	procps_pids_unref(&info);
	return 0;
}

static int constree(const ArrayList *picture, int psroot, ArrayList *pstree)
{
	if (append(pstree, psroot, 0)) return 1;
	for (size_t i = 0; i < pstree->len; i++) {
		int parent = pstree->proc[i].pid;
		for (size_t j = 0; j < picture->len; j++) {
			if (picture->proc[j].ppid != parent) continue;
			if (append(pstree, picture->proc[j].pid, parent)) return 1;
		}
	}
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
			fclose(file);
			return 1;
		}
		memcpy(dest,value,vallen);
		dest[vallen] = '\0';
		break;
	}
	fclose(file);
	return 0;
}

static int readsmap(int pid, ull *pss, char *type)
{
	char smapPath[sizeof("/proc/2147483647/smaps_rollup")];
	snprintf(smapPath,sizeof(smapPath),"/proc/%d/smaps_rollup",pid);
	char charpss[32] = {0};
	if (getattr(charpss, sizeof(charpss), smapPath, type)) return 1;
	if (*charpss == '\0') {
		printf("PSS Value possibly Missing for %d\n", pid);
		return 1;
	}
	if (!isdigit((unsigned char)charpss[0])) return 1;
	errno = 0;
	char *end;
	ull v = strtoull(charpss, &end, 10);
	if (errno == ERANGE || strcmp(end, " kB") != 0) return 1;
	*pss = v;
	return 0;
}

static int rtuss(int pid, ull *uss)
{
	ull Private_Clean = 0;
	ull Private_Dirty = 0;
	if ( readsmap(pid,&Private_Clean,"Private_Clean") ||
		readsmap(pid,&Private_Dirty,"Private_Dirty")) return 1;

	*uss = Private_Clean + Private_Dirty;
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

	int rootpid = strtoint(argv[1]);
	if (rootpid <= 0) {
		printf("invalid pid\n");
		return 1;
	}

	//if (printPname(rootpid)) return 1;
	ArrayList picture = {0}, pstree = {0};
	ull pstotalpss = 0, pstotaluss = 0;
	if (takepicture(&picture)) goto cleanup;

	if (constree(&picture, rootpid, &pstree)) goto cleanup;

	for (size_t i = 0; i < pstree.len; i++) {
		int pid = pstree.proc[i].pid;
		ull uss = 0;
		ull pss = 0;
		if (readsmap(pid,&pss,"Pss")) continue;
		if (rtuss(pid,&uss)) continue;
		pstotalpss += pss;
		pstotaluss += uss;
	}
	printf("PSS: %llu MB\n", pstotalpss / 1024);
	printf("USS: %llu MB\n", pstotaluss / 1024);

cleanup:
	free(picture.proc);
	free(pstree.proc);
	return 0;
}
