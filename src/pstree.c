#include <string.h>
#include <libproc2/pids.h>
#include "include/pstree.h"
#include "include/gp.h"

int takepicture(ArrayList *out)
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

int constree(const ArrayList *picture, int psroot, ArrayList *pstree)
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
