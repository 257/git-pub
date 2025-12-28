#include <magic.h>

#include "common.h"
#include <stdio.h>


double file_len(git_repository *repo, const char *path)
{
        char abspath[MAX_ABS_PATH] = { 0 };
        char *abs_path = abspath;
        if (r2f_get_abspath(&abs_path, repo, path) == OP_FAILED) {
                return 0;
        }

        int fd = 0;
        FILE *fp = NULL;
        fp = fdopen(fd, "r");
        struct stat st;
        if (fstat(fd, &st)) {
                fprintf(stderr, "cannot fstat gitattributes file '%s'", path);
                fclose(fp);
                return 0;
        } else {
                return st.st_size;
        }
}


static file_t file_file(git_repository *repo, const char *path)
{
        char abspath[MAX_ABS_PATH] = { 0 };
        char *abs_path = abspath;
        const char *magic_full;
        magic_t magic_cookie;
        file_t ft = FILE_UNKNOWN;

        if (r2f_get_abspath(&abs_path, repo, path) == OP_FAILED)
                return ft;

        magic_cookie = magic_open(MAGIC_MIME_TYPE);

        if (magic_cookie == NULL) {
                fprintf(stderr, "unable to initialize magic library\n");
                return ft;
        }

        if (magic_load(magic_cookie, NULL) != 0) {
                printf("cannot load magic database - %s\n",
                       magic_error(magic_cookie));
                goto out;
        }

        magic_full = magic_file(magic_cookie, path);
        if (!strcmp(magic_full, "text/plain"))
                ft = FILE_PLIAN_TEXT;
        else if (!strcmp(magic_full, "text/xml"))
                ft = FILE_PLIAN_XML;
        else if (strstr(magic_full, "video/") || strstr(magic_full, "audio/"))
                ft = FILE_AUDIO_OR_VIDEO;
        else
                fprintf(stderr, "magic_full: %s path:%s\n", magic_full, path);

out:
        magic_close(magic_cookie);
        return ft;
}

bool file_is_media(git_repository *repo, const char *path)
{
        return (file_file(repo, path) == FILE_AUDIO_OR_VIDEO);
}

bool file_is_xml(git_repository *repo, const char *path)
{
        return (file_file(repo, path) == FILE_PLIAN_XML);
}

size_t file_mimetype(char *out, git_repository *repo, const char *path)
{
        size_t size = 0;
        char abspath[MAX_ABS_PATH] = { 0 };
        char *abs_path = abspath;
        const char *magic_full;
        magic_t magic_cookie;

        if (r2f_get_abspath(&abs_path, repo, path) == OP_FAILED)
                return size;

        magic_cookie = magic_open(MAGIC_MIME_TYPE);

        if (magic_cookie == NULL) {
                fprintf(stderr, "unable to initialize magic library\n");
                return size;
        }

        if (magic_load(magic_cookie, NULL) != 0) {
                printf("cannot load magic database - %s\n",
                       magic_error(magic_cookie));
                goto out;
        }

        magic_full = magic_file(magic_cookie, path);
        size = strlen(magic_full);
        if (size > FILE_MAX_MIMETYPE_SIZE)
                return 0;

        memset(out, 0, size);
        memcpy(out, magic_full, size);

out:
        magic_close(magic_cookie);
        return size;
}
