#include "common.h"
#include "rss.h"

struct channel_opts {
        unsigned int no_options;
        unsigned int quiet;
        unsigned int bare;
        unsigned int init;
        unsigned int initial_commit;
        uint32_t shared;
        const char *cfgf;
        const char *gitdir;
        const char *output;
        const char *dir;
        const char *template;
        git_repository *repo;
        const char *xmlbase;
};

/* TODO: take repo */
static int channel_isvalid(const git_config *cfg)
{
        int err;
        git_config_entry *required = NULL;
#define CHANNEL_X(tag)                                                 \
        err = git_config_get_entry(&required, cfg, "channel." #tag);   \
        git_config_entry_free(required);                               \
        if (err) {                                                     \
        check_error2(err, __func__, !QUIT);                    \
        fprintf(stderr, "%s for channel is required\n", #tag); \
        /* TODO: put ref to w3 docs */                         \
        return OP_FAILED;                                      \
}

CHANNEL_ELEMENTS_REQUIRED
#undef CHANNEL_X

return OP_OK;
}

static int rss_channel_fromcfg(const git_config *cfg, channel_t *c)
{
        int err = channel_isvalid(cfg);
        if (err == OP_FAILED)
                return err;

#define CHANNEL_X(tag)                                           \
        if (git_config_get_entry(&c->tag, cfg, "channel." #tag)) \
                c->tag = NULL;

        CHANNEL_ELEMENTS
        #undef CHANNEL_X

        git_config_get_entry(&c->image, cfg, "image.url");
        git_config_get_entry(&c->itunes.type, cfg, "channel.type");

        return err;
}

static int rss_channel_img(xmlNodePtr *cn, channel_t *chan)
{
        if (!(chan->image))
                return OP_OK;

        xmlNodePtr imgnode = NULL;

        if (!(imgnode = xmlNewNode(NULL, BAD_CAST "image")))
                return OP_FAILED;

        if (!xmlNewChild(imgnode, NULL, BAD_CAST "url",
                         BAD_CAST chan->image->value))
                goto failed;
        if (!xmlNewTextChild(imgnode, NULL, BAD_CAST "title",
                             BAD_CAST chan->title->value))
                goto failed;
        if (!xmlNewChild(imgnode, NULL, BAD_CAST "link",
                         BAD_CAST chan->link->value))
                goto failed;
        if (!xmlAddChild(*cn, imgnode))
                goto failed;

        return OP_OK;
failed:
        xmlFreeNode(imgnode);
        return OP_FAILED;
}

static int chan_itunes_set(xmlNodePtr *cn, channel_t *chan)
{
        if (!(chan->itunes.type))
                return OP_OK;

        int err = OP_FAILED;
        xmlNsPtr nsp;
        if (!(nsp = xmlNewNs(NULL, itunes_ns.href, itunes_ns.prefix)))
                return err;

        if (!xmlNewTextChild(*cn, nsp, BAD_CAST "type",
                             BAD_CAST chan->itunes.type->value))
                return err;
        else
                return OP_OK;
}


static int rss_channel_fromct(xmlNodePtr *cn, channel_t *ct)
{
        if (!(*cn = xmlNewNode(NULL, BAD_CAST "channel")))
                return OP_FAILED;

#define CHANNEL_X(tag)                                    \
        if (ct->tag)                                      \
                xmlNewTextChild(*cn, NULL, BAD_CAST #tag, \
                                BAD_CAST ct->tag->value);

        CHANNEL_ELEMENTS_SANSUBS
        #undef CHANNEL_X

        rss_channel_img(cn, ct);
        chan_itunes_set(cn, ct);

        return OP_OK;
}

/* TODO: out to xmlnodeptr */
int rss_fromcfg(const char **out, const git_config *cfg)
{
        int err = OP_OK;
        xmlNodePtr channel_node = xmlNewNode(NULL, BAD_CAST "channel");
        if (!channel_node) {
                err = OP_FAILED;
                goto out;
        }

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

out:
#ifdef DEBUG
        if (err == OP_FAILED)
                fprintf(stderr, "%16.16s(): %-s\n", __func__, dbmsg);
#endif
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
                else if (!strcmp(a, "--init"))
                        o->init = 1;
                else if (match_str_arg(&sharedarg, &args, "--shared")) {
                        o->shared = parse_shared(sharedarg);
                        err = OP_FAILED;
                } else if (match_str_arg(&o->xmlbase, &args, "--xmlbase")) {
                        ;
                } else if (match_str_arg(&o->output, &args, "--output")) {
                        ;
                } else if (!match_str_arg(&o->cfgf, &args, "--config-file") ||
                        !match_str_arg(&o->gitdir, &args,
                                       "--separate-git-dir"))

                {
                        err = OP_OK;
                }
        }

        return err;
}

static void rss_channel_free(channel_t *c)
{
#define CHANNEL_X(tag) git_config_entry_free(c->tag);
        CHANNEL_ELEMENTS
        #undef CHANNEL_X

        return;
}

static int rss_channel_opencfg(git_config **out, struct channel_opts *o)
{
        size_t gitdir_len = strlen(o->dir);
        size_t relpath_len;
        // char const *relpath = o->cfgf ? o->cfgf : GIT_PUB_CONFIG_FEED;
        char const *relpath = o->cfgf;
        if (!relpath) {
                int err = 0;
                git_config *cfg;
                git_config_entry *entry = NULL;
                git_config_open_local(&cfg, o->repo);
                err = git_config_get_entry(&entry, cfg, "channel.cfgf");
                if (err) {
                        fprintf(stderr,
                                "%s(): no channel section in default config",
                                __func__);
                        return OP_FAILED;
                } else if (!entry) {
                        fprintf(stderr,
                                "%s(): no-- config - file was passed...\n"
                                "and we didn't find any channel entry in local config either...\n"
                                "using %s?\n",
                                __func__, GIT_PUB_CONFIG_FEED);
                        relpath = GIT_PUB_CONFIG_FEED;
                } else {
                        relpath = entry->value;
                }
                o->cfgf = relpath;
        }

        relpath_len = strlen(relpath);

#define MAX_PATHSPEC 4096
        size_t abspath_len = gitdir_len + 1 + relpath_len;
        if (abspath_len > MAX_PATHSPEC) {
                fprintf(stderr,
                        "%s(): %s is too long\n"
                        "      max is %d\n",
                        __func__, relpath, MAX_PATHSPEC - (int)gitdir_len);
                return OP_FAILED;
        }
        char abspath[abspath_len + 1];

        memset(abspath, 0, abspath_len);
        memcpy(abspath, o->dir, gitdir_len);
        memcpy(&abspath[gitdir_len], relpath, relpath_len);

        return git_config_open_ondisk(out, o->cfgf);
}

int rss(git_repository *repo, int argc, char **argv)
{
        int err = OP_OK;
        git_config *channel_cfg = NULL;
        git_index *index = NULL;
        xmlNodePtr cn = NULL;
        channel_t ct = { 0 };

        struct channel_opts o = {
                .no_options = 1,
                .shared = GIT_REPOSITORY_INIT_SHARED_UMASK,
                .repo = repo,
        };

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

        if (o.bare || o.gitdir)
                o.dir = git_repository_path(repo);
        else
                o.dir = git_repository_workdir(repo);

        xmlNodePtr itnodes[MAX_ITEMS] = { 0 };

        /* FIXME: don't die here, do the cleanup */
        check_lg2(git_repository_index(&index, repo),
                  "Could not open repository index", NULL);

        size_t ecount = git_index_entrycount(index);
        if (!ecount) {
                git_index_free(index);
                return OP_OK;
        }

        if ((err = rss_channel_opencfg(&channel_cfg, &o))) {
                check_error2(err, "channel_config_open_ondisk", QUIT);
                err = OP_FAILED;
                goto freeindex;
        }
        /* TODO: move this inside rss_fromcfg() */
        if ((err = rss_channel_fromcfg(channel_cfg, &ct) == OP_FAILED))
                goto cleanup;

        for (size_t i = 0; i < ecount; i++) {
                const git_index_entry *e;
                e = git_index_get_byindex(index, i);
                /* TODO: check is_textplain(eout->path); */
                if ((file_is_xml(repo, e->path)) || (!strcmp(e->path, o.cfgf)))
                        continue;

                git_config *itemcfg;
                err = git_config_open_ondisk(&itemcfg, e->path);
                /* FIXME: don't die here: do the cleanup */
                /* FIXME: skip xmls */
                if (err) {
                        check_error2(err, "item_config_open_ondisk", !QUIT);
                        continue;
                }
                item_t tmp_item = { 0 };
                const char *chan_xml_name = "channel.xmlbase";

                if (o.xmlbase)
                        err = git_config_set_string(channel_cfg, chan_xml_name,
                                                    o.xmlbase);

                err = git_config_get_entry(&tmp_item.xmlbase, channel_cfg,
                                           chan_xml_name);
                if (err) {
                        check_error2(err, __func__, !QUIT);
                        continue;
                }
                /* TODO: check ret val */
                err = rss_item_fromcfg(&tmp_item, itemcfg, repo);
                /* TODO: check ret val */
                err = rss_item_fromitem_t(repo, &itnodes[i], &tmp_item);
        }

        /* TODO: move this inside rss_fromcfg() */
        if ((err = rss_channel_fromct(&cn, &ct)) == OP_FAILED)
                goto cleanup;

        for (size_t i = 0; i < ecount; i++)
                xmlAddChild(cn, itnodes[i]);

        // err = rss_fromcfg(NULL, channel_cfg);
        if ((err = publish_feed(o.output, cn) == OP_FAILED))
                goto cleanup;

cleanup:
        rss_channel_free(&ct);
        git_config_free(channel_cfg);
        /* no need, publish_feed(), frees the doc */
        /* recursive; will free any item nodes as well */
        // xmlFreeNode(cn);
freeindex:
        git_index_free(index);

        return err;
}
