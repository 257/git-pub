#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <git2.h>

/* GIT_PUB_CONFIG_FEED .git_pub/config */
#define GIT_PUB_NAME "git_pub"
#define GIT_PUB_CONFIG_HOME ".gitpub"
#define GIT_PUB_CONFIG_FEED GIT_PUB_CONFIG_HOME "/config"

extern bool config_get_xmlbase(git_config_entry **out, git_repository *repo);
extern bool has_hostprefix_channel(git_repository *repo);
extern int git_config_update_entry(git_config *config, const char *key,
				   const char *value, bool overwrite_existing,
				   bool only_if_existing);
extern int git_config_fromfile(git_config **out, const char *path, bool faildie);
extern int git_config_open_local(git_config **out, git_repository *);

#endif /* CONFIG_H */
