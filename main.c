#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>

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
	char pss[256] = {0};
	if (getattr(pss,smapPath,"Pss")) return 1;

	if (*pss == '\0') {
		printf("Value possibly Missing\n");
		return 1;
	}

	printf("process memory: %s\n",pss);
	return 0;
}
