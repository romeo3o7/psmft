#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>
#include <libproc2/pids.h>
#define MAX_KIDS 255

// pass 1: scan every process (cheap fields only), collect the children's PIDs
int find_children(int parent, unsigned *kids, int max)
{
	enum pids_item items[] = { PIDS_ID_PID, PIDS_ID_PPID };
	enum { PID, PPID };

	struct pids_info *info = NULL;
	if (procps_pids_new(&info, items, 2) < 0) return -1;

	struct pids_fetch *all = procps_pids_reap(info, PIDS_FETCH_TASKS_ONLY);
	if (!all) {
		procps_pids_unref(&info);
		return -1;
	}

	int n = 0;
	for (int i = 0; i < all->counts->total && n < max; i++) {
		struct pids_stack *s = all->stacks[i];
		if (PIDS_VAL(PPID, s_int, s) != parent) continue;
		kids[n++] = PIDS_VAL(PID, s_int, s);
	}

	procps_pids_unref(&info);
	return n;
}

int strtoint(char *arg)
{
	int pid = 0;
	size_t slen = strlen(arg);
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

int getattr(char *targetValue, const char *path, const char *targetKey)
{
	FILE *file = fopen(path,"r");
	if (!file) {
		perror(path);
		return 1;
	}

	char line[256];
	while (fgets(line, sizeof(line), file) != NULL) {
		char *sep = strchr(line,':');
		if (!sep) continue;
		*sep = '\0';

		if (strcmp(line,targetKey) != 0) continue;

		char *tempValue =  sep + 1 ;
		while(isspace(*tempValue)) tempValue++;
		tempValue[strcspn(tempValue, "\n")] = '\0';
		size_t vallen = strlen(tempValue);

		memcpy(targetValue,tempValue,vallen);
		targetValue[vallen] = '\0';
		break;
	}
	fclose(file);
	return 0;
}

int main(int argc, char **argv)
{
	if (argc <= 1) {
		printf("provide process id\n");
		return 0;
	}

	int pid = strtoint(argv[1]);
	if (pid == -1) {
		printf("invalid pid\n");
		return 1;
	}
	char statusPath[sizeof("/proc/2147483647/status")];
	snprintf(statusPath,sizeof(statusPath),"/proc/%d/status",pid);

	char pname[256] = {0};
	if (getattr(pname,statusPath,"Name")) return 1;

	if (*pname == '\0') {
		printf("Value possibly Missing\n");
		return 1;
	}

	printf("process name: %s\n",pname);

	char smapPath[sizeof("/proc/2147483647/smaps_rollup")];
	snprintf(smapPath,sizeof(smapPath),"/proc/%d/smaps_rollup",pid);
	char mainpss[256] = {0};
	if (getattr(mainpss,smapPath,"Pss")) return 1;

	if (*mainpss == '\0') {
		printf("Value possibly Missing\n");
		return 1;
	}
	printf("process memory: %s\n",mainpss);

	unsigned kids[MAX_KIDS];
	int n = find_children(pid, kids, MAX_KIDS);
	if (n < 0) return 1;
	for (int i = 0; i < n; i++) {
		char kpath[64], name[256] = "", pss[256] = "";

		snprintf(kpath,sizeof(kpath),"/proc/%u/status",kids[i]);
		if (getattr(name,kpath,"Name") == -1) continue;

		snprintf(kpath,sizeof(kpath),"/proc/%u/smaps_rollup",kids[i]);
		getattr(pss,kpath,"Pss");

		printf("  child %u %s %s\n", kids[i], name, pss);
	}
	return 0;
}
