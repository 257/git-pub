/*
 * libgit2 "config" example - shows how to use the config API
 *
 * Written by the libgit2 contributors
 *
 * To the extent possible under law, the author(s) have dedicated all copyright
 * and related and neighboring rights to this software to the public domain
 * worldwide. This software is distributed without any warranty.
 *
 * You should have received a copy of the CC0 Public Domain Dedication along
 * with this software. If not, see
 * <http://creativecommons.org/publicdomain/zero/1.0/>.
 */

#include "common.h"

static int print_config(git_config *cfg, const char *key)
{
	git_config_entry *entry;
	int error;

	if ((error = git_config_get_entry(&entry, cfg, key)) < 0) {
		if (error != GIT_ENOTFOUND)
			fprintf(stderr, "Unable to get configuration: %s\n",
				git_error_last()->message);
		return OP_FAILED;
	}

	puts(entry->value);
	return OP_OK;
}

static bool config_get(git_config_entry **out, git_repository *repo,
		      const char *key)
{
	int err;
	git_config *cfg;

	if (git_repository_config(&cfg, repo)) {
		fprintf(stderr, "Unable to obtain repository config: %s\n",
			git_error_last()->message);
		return false;
	}

	err = git_config_get_entry(out, cfg, key);
	switch (err) {
	case GIT_OK:
		err = true;
		break;
	case GIT_ENOTFOUND:
		fprintf(stderr, "%s(): %s", __func__, git_error_last()->message);
	default:
		check_error2(err, __func__, !QUIT);
		*out = NULL;
		err = false;
		break;
	}

	git_config_free(cfg);
	return true;
}

static int config_set(git_config *cfg, const char *key, const char *value)
{
	if (git_config_set_string(cfg, key, value) < 0) {
		printf("Unable to set configuration: %s\n",
		       git_error_last()->message);
		return 1;
	}
	return OP_OK;
}

int lg2_config(git_repository *repo, int argc, char **argv)
{
	git_config *cfg;
	int error;

	if ((error = git_repository_config(&cfg, repo)) < 0) {
		fprintf(stderr, "Unable to obtain repository config: %s\n",
			git_error_last()->message);
		goto out;
	}

	switch (argc) {
	case 1:
	case 2:
		error = print_config(cfg, argv[argc - 1]);
		break;
	case 3:
		error = config_set(cfg, argv[1], argv[2]);
	default:
		fprintf(stderr, "USAGE: %s config <KEY> [<VALUE>]\n", argv[0]);
		error = 1;
		break;
	}

	git_config_free(cfg);
out:
	return error;
}

bool config_get_xmlbase(git_config_entry **out, git_repository *repo)
{
	return config_get(out, repo, "host.xmlbase");
}

bool has_hostprefix_channel(git_repository *repo)
{
	char *cfgpath = "host.url";
	return lg2_config(repo, 1, &cfgpath);
}

int git_config_update_entry(
	git_config *config,
	const char *key,
	const char *value,
	bool overwrite_existing,
	bool only_if_existing)
{
	int error = 0;
	git_config_entry *ce = NULL;

	if ((error = git_config_get_entry(&ce, config, key)) < 0)
		return error;

	if (!ce && only_if_existing) /* entry doesn't exist */
		return 0;
	if (ce && !overwrite_existing) /* entry would be overwritten */
		return 0;
	if (value && ce && ce->value && !strcmp(ce->value, value)) /* no change */
		return 0;
	if (!value && (!ce || !ce->value)) /* asked to delete absent entry */
		return 0;

	if (!value)
		error = git_config_delete_entry(config, key);
	else
		error = git_config_set_string(config, key, value);

	git_config_entry_free(ce);
	return error;
}

int git_config_fromfile(git_config **out, const char *path, bool faildie)
{
	int err;
	err = git_config_open_ondisk(out, path);
	check_error2(err, "channel_config_open_ondisk", faildie);
	return err;
}


int git_config_open_local(git_config **out, git_repository *repo)
{
	int err;

	if ((err = git_repository_config(out, repo))) {
		fprintf(stderr, "Unable to obtain repository config: %s\n",
			git_error_last()->message);
		return err;
	}

	return err;
}
