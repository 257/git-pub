#include "lg2/common.h"


typedef int (*pub_format_fn)(git_repository *, int , char **);

struct {
	char *name;
	pub_format_fn fn;
	char requires_repo;
} formats[] = {
	{ "rss", rss, 1 },
};

static int format_output(pub_format_fn fn, git_repository *repo, struct args_info args)
{
	int error;

	/* Run the command. If something goes wrong, print the error message to stderr */
	error = fn(repo, args.argc - args.pos, &args.argv[args.pos]);
	if (error < 0) {
		if (git_error_last() == NULL)
			fprintf(stderr, "Error without message");
		else
			fprintf(stderr, "Bad news:\n %s\n", git_error_last()->message);
	}

	return !!error;
}

void usage(const char *prog)
{
	fprintf(stderr, "usage: %s --fomat...\n\nAvailable formats:\n\n", prog);
	for (size_t i = 0; i < ARRAY_SIZE(formats); i++)
		fprintf(stderr, "\t%s\n", formats[i].name);
}

int main(int argc, char **argv)
{
	struct args_info args = ARGS_INFO_INIT;
	git_repository *repo = NULL;
	const char *git_dir = NULL;
	const char *format = NULL;
	int return_code = 1;
	unsigned int user_err = 0;
	size_t i;

	git_libgit2_init();

	for (args.pos = 1; args.pos < args.argc; ++args.pos) {
		char *a = args.argv[args.pos];

		if (a[0] != '-')
			/* non-arg */
			break;
		else if (match_str_arg(&format, &args, "--format"))
			break;
		else if (match_arg_separator(&args))
			break;
		else if (optional_str_arg(&git_dir, &args, "--git-dir", ".git"))
			continue;
	}

	if ((args.pos == args.argc) || !format) {
		user_err = 1;
		goto shutdown;
	}

	if (!git_dir)
		git_dir = ".";

	for (i = 0; i < ARRAY_SIZE(formats); ++i) {
		if (strcmp(format, formats[i].name))
			continue;

		/*
		 * Before running the actual command, create an instance
		 * of the local repository and pass it to the function.
		 * */
		if (formats[i].requires_repo) {
			check_lg2(git_repository_open_ext(&repo, git_dir, 0, NULL),
				  "Unable to open repository '%s'", git_dir);
		}

		return_code = format_output(formats[i].fn, repo, args);
		goto cleanup;
	}

	fprintf(stderr, "%s output is not supported\n", format);

cleanup:
	git_repository_free(repo);
shutdown:
	if (user_err)
		usage(argv[0]);
	git_libgit2_shutdown();

	return return_code;
}
