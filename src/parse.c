#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "include/parse.h"


static int rdprocfile(int pid, char *fileName, char *databuffer, size_t buffersize)
{
	// size came from the size of /proc/PID_MAX/NAME_MAX\0
	char smappath[280];
	snprintf(smappath,sizeof(smappath),"/proc/%d/%s",pid,fileName);

	int fd = open(smappath,O_RDONLY);
	if (fd < 0) {
		return 1;
	}

	ssize_t biread = read(fd,databuffer,buffersize);
	if (biread  == -1) {
		close(fd);
		return 1;
	}
	close(fd);

	if ((size_t)biread >= buffersize) {
		return 1;
	}
	databuffer[biread] = '\0';
	return 0;
}

int readsmap(int pid, ull *pss, ull *uss)
{
	*pss = 0;
	*uss = 0;
	const char *targetKey[] = {"Private_Clean","Pss","Private_Dirty"};

	char fdata[2056];
	size_t fsize = sizeof(fdata);
	if (rdprocfile(pid, "smaps_rollup", fdata, fsize)) return 1;

	FILE *file = fmemopen(fdata, strlen(fdata), "r");
	if (!file) {
		return 1;
	}
	char line[256];

	while (fgets(line, sizeof(line), file) != NULL)
	{
		char *sep = strchr(line,':');
		if (!sep) continue;
		*sep = '\0';

		int i = 0;
		for (; i < 3; i++) {
			if (strcmp(line,targetKey[i]) != 0) continue;
			break;
		}
		if (i == 3) continue;

		char *value =  sep + 1 ;
		while(isspace((unsigned char)*value)) value++;
		value[strcspn(value, "\n")] = '\0';
		if (!isdigit((unsigned char)value[0])) { fclose(file); return 1; }
		errno = 0;
		char *end;
		ull v = strtoull(value, &end, 10);
		if (errno == ERANGE || strcmp(end, " kB") != 0) { fclose(file); return 1; }

		if (i % 2 == 0) *uss += v;
		else *pss += v;
	}
	fclose(file);
	return 0;
}

//static int printPname(int pid)
//{
//	char path[sizeof("/proc/2147483647/status")];
//	snprintf(path,sizeof(path),"/proc/%d/status",pid);
//	char pname[16] = {0};
//	if (getattr(pname, sizeof(pname), path, "Name")) return 1;
//	if (*pname == '\0') {
//		printf("Value possibly Missing\n");
//		return 1;
//	}
//	printf("process name: %s\n",pname);
//	return 0;
//}
