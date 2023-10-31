#ifndef R2f_ITUNES_H
#define R2f_ITUNES_H

#include "xml.h"
#include <git2.h>

struct itunes {
	git_config_entry *episode;
	git_config_entry *image;
	git_config_entry *season;
	git_config_entry *title;
	git_config_entry *type;
};


extern nsbare itunes_ns;
#endif /* R2F_ITUNES_H */
