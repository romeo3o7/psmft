#include <stdio.h>
#include "src/include/structure.h"
#include "src/include/parse.h"
#include "src/include/gp.h"
#include "src/include/pstree.h"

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

	int status = 0;
	//if (printPname(rootpid)) return 1;
	ArrayList picture = {0}, pstree = {0};
	ull pstotalpss = 0, pstotaluss = 0;
	if (takepicture(&picture)) {
		status = 1;
		goto cleanup;
	}

	if (constree(&picture, rootpid, &pstree)) {
		status = 1;
		goto cleanup;
	}

	for (size_t i = 0; i < pstree.len; i++) {
		int pid = pstree.proc[i].pid;
		ull uss = 0;
		ull pss = 0;
		if (readsmap(pid,&pss,&uss)) {
			status = 1;
			continue;
		}
		pstotalpss += pss;
		pstotaluss += uss;
	}
	printf("PSS: %llu MB\n", pstotalpss / 1024);
	printf("USS: %llu MB\n", pstotaluss / 1024);

cleanup:
	free(picture.proc);
	free(pstree.proc);
	return status;
}
