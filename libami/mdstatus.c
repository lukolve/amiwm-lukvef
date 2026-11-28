#include <stdlib.h>
#include <string.h>

#include "libami.h"
#include "module.h"

void
md_update_status(const char *status_text)
{
	struct mcmd_update_status st;
	int res;

	memset(&st, 0, sizeof(st));
	if (status_text != NULL) {
		strncpy(st.status_text, status_text, sizeof(st.status_text) - 1);
	}

	res = md_command0(None, MCMD_UPDATE_STATUS, &st, sizeof(st));
	(void) res;
}
