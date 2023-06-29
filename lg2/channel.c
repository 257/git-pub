#include "common.h"
#include "rss.h"

static char *dbmsg = "[OK]";

struct channel_opts {
	int no_options;
	int quiet;
	int bare;
	int initial_commit;
	uint32_t shared;
	const char *template;
	const char *gitdir;
	const char *dir;
};

static uint32_t parse_opts(struct channel_opts *o, int argc, char **argv);
static void rss_channel_free(channel_t *c);

/* TODO: take repo */
static int channel_isvalid(const git_config *channel_cfg)
{
	int err;

	git_config_entry *required = NULL;
#define CHANNEL_X(tag)                                                       \
	err = git_config_get_entry(&required, channel_cfg, "channel." #tag); \
	git_config_entry_free(required);                                     \
	if (err) {                                                           \
		fprintf(stderr, "%s for channel is required\n", #tag);       \
		/* TODO: put ref to w3 docs */                               \
		goto sortir;                                                 \
	}

	CHANNEL_ELEMENTS_REQUIRED
#undef CHANNEL_X

sortir:
#ifdef DEBUG
	check_error2(err, __func__, !QUIT);
#endif

	return err;
}

static int rss_channel_fromcfg(const git_config *cfg, channel_t *c)
{
	int err = channel_isvalid(cfg);
	if (err)
		goto cleanup;

#define CHANNEL_X(tag) git_config_get_entry(&c->tag, cfg, "channel." #tag);
	CHANNEL_ELEMENTS
#undef CHANNEL_X

cleanup:
	return err;
}

/* TODO: out to xmlnodeptr */
int rss_fromcfg(const char **out, const git_config *cfg)
{
	int err = OP_FAILED;
	xmlNodePtr channel_node = xmlNewNode(NULL, BAD_CAST "channel");

	git_config_entry *e = NULL;
#define CHANNEL_X(tag)                                         \
	if (!git_config_get_entry(&e, cfg, "channel." #tag)) { \
		xmlNewChild(channel_node, NULL, BAD_CAST #tag, \
			    BAD_CAST e->value);                \
	}                                                      \
	git_config_entry_free(e);

	CHANNEL_ELEMENTS
#undef CHANNEL_X

	write_rss2(channel_node, "/tmp/r2f.xml");

#ifdef DEBUG
	if (err == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, dbmsg);
#endif
	return err;
}

int r2f_channel(git_repository *repo, int argc, char **argv)
{
	int err;
	git_config *channel_cfg = NULL;
	channel_t channel = { 0 };

	struct channel_opts o = { 1, 0, 0, 0, GIT_REPOSITORY_INIT_SHARED_UMASK,
				  0, 0, 0 };

	if ((err = parse_opts(&o, argc, argv)) == OP_FAILED)
		return err;

	if (!o.no_options) {
		/**
		 * Some command line options were specified, so we'll use the
		 * extended init API to handle them
		 */
		git_repository_init_options initopts =
			GIT_REPOSITORY_INIT_OPTIONS_INIT;
		initopts.flags = GIT_REPOSITORY_INIT_MKPATH;

		if (o.bare)
			initopts.flags |= GIT_REPOSITORY_INIT_BARE;

		if (o.template) {
			initopts.flags |= GIT_REPOSITORY_INIT_EXTERNAL_TEMPLATE;
			initopts.template_path = o.template;
		}

		if (o.gitdir) {
			/**
			 * If you specified a separate git directory, then
			 * initialize the repository at that path and use the
			 * second path as the working directory of the
			 * repository (with a git-link file)
			 */
			initopts.workdir_path = o.dir;
			o.dir = o.gitdir;
		}

		if (o.shared != 0)
			initopts.mode = o.shared;
	}

	/** Print a message to stdout like "git init" does. */

	if (o.bare || o.gitdir)
		o.dir = git_repository_path(repo);
	else
		o.dir = git_repository_workdir(repo);

	size_t gitdir_len = strlen(o.dir),
	       cfgchannel_len = strlen(R2F_CONFIG_FEED);

	size_t channel_cfg_path_len = gitdir_len + 1 + cfgchannel_len;
#define MAX_PATHSPEC 4096
	if (channel_cfg_path_len > MAX_PATHSPEC) {
		fprintf(stderr, "%16.16s(): path too long\n", __func__);
		return OP_FAILED;
	}

	char channel_cfg_path[channel_cfg_path_len];
	memset(channel_cfg_path, 0, channel_cfg_path_len);
	memcpy(channel_cfg_path, o.dir, gitdir_len);
	memcpy(&channel_cfg_path[gitdir_len], R2F_CONFIG_FEED, cfgchannel_len);

	err = git_config_open_ondisk(&channel_cfg, channel_cfg_path);
	check_error2(err, "channel_config_open_ondisk", QUIT);

	/* TODO: move this inside rss_fromcfg() */
	err = rss_channel_fromcfg(channel_cfg, &channel);
	if (err)
		goto cleanup;

	err = rss_fromcfg(NULL, channel_cfg);
	if (err)
		goto cleanup;

cleanup:
	rss_channel_free(&channel);
	git_config_free(channel_cfg);

	return err;
}

static void usage(const char *error, const char *arg)
{
	fprintf(stderr, "error: %s '%s'\n", error, arg);
	fprintf(stderr,
		"usage: channel [-q | --quiet] [--bare] [--template=<dir>]\n"
		"            [--shared[=perms]] [--initial-commit]\n"
		"            [--separate-git-dir] <directory>\n");
}

/** Parse the tail of the --shared= argument. */
static uint32_t parse_shared(const char *shared)
{
	uint32_t err = OP_OK;

	if (!strcmp(shared, "false") || !strcmp(shared, "umask"))
		return GIT_REPOSITORY_INIT_SHARED_UMASK;

	else if (!strcmp(shared, "true") || !strcmp(shared, "group"))
		return GIT_REPOSITORY_INIT_SHARED_GROUP;

	else if (!strcmp(shared, "all") || !strcmp(shared, "world") ||
		 !strcmp(shared, "everybody"))
		return GIT_REPOSITORY_INIT_SHARED_ALL;

	else if (shared[0] == '0') {
		long val;
		char *end = NULL;
		val = strtol(shared + 1, &end, 8);
		if (end == shared + 1 || *end != 0) {
			err = OP_FAILED;
			usage("invalid octal value for --shared", shared);
		} else
			err = (uint32_t)val;
	} else {
		err = OP_FAILED;
		usage("unknown value for --shared", shared);
	}

	return err;
}

static uint32_t parse_opts(struct channel_opts *o, int argc, char **argv)
{
	struct args_info args = ARGS_INFO_INIT;
	const char *sharedarg;
	uint32_t err = OP_OK;

	/** Process arguments. */

	for (args.pos = 1; args.pos < argc; ++args.pos) {
		char *a = argv[args.pos];

		if (a[0] == '-')
			o->no_options = 0;

		if (a[0] != '-') {
			if (o->dir != NULL)
				usage("extra argument", a);
			o->dir = a;
		} else if (!strcmp(a, "-q") || !strcmp(a, "--quiet"))
			o->quiet = 1;
		else if (!strcmp(a, "--bare"))
			o->bare = 1;
		else if (!strcmp(a, "--shared"))
			o->shared = GIT_REPOSITORY_INIT_SHARED_GROUP;
		else if (!strcmp(a, "--initial-commit"))
			o->initial_commit = 1;
		else if (match_str_arg(&sharedarg, &args, "--shared")) {
			o->shared = parse_shared(sharedarg);
			err = OP_FAILED;
		} else if (!match_str_arg(&o->template, &args, "--template") ||
			   !match_str_arg(&o->gitdir, &args,
					  "--separate-git-dir")) {
			err = OP_FAILED;
			usage("unknown option", a);
		}
	}

	if (!o->dir)
		fprintf(stderr, "must specify directory to init\n");

	return err;
}

static void rss_channel_free(channel_t *c)
{
#define CHANNEL_X(tag) git_config_entry_free(c->tag);
	CHANNEL_ELEMENTS
#undef CHANNEL_X

	return;
}
