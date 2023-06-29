#include <stddef.h>
#include <dirent.h>
#include <stdio.h>

struct dirent *readdir_skip_dot_and_dotdot(DIR *dirp);

static inline int is_dot_or_dotdot(const char *name)
{
	return (name[0] == '.' &&
		(name[1] == '\0' ||
		 (name[1] == '.' && name[2] == '\0')));
}
