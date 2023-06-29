#ifndef FILE_H
#define FILE_H

#include <stdbool.h>
#include <git2.h>

typedef enum {
	FILE_UNKNOWN = (1u << 0),
	FILE_AUDIO = (1u << 1),
	FILE_VIDEO = (1u << 2),
	FILE_AUDIO_OR_VIDEO = (1u << 3),
	FILE_PLIAN_TEXT = (1u << 4),
	FILE_PLIAN_XML = (1u << 5),
} file_t;

extern bool file_is_media(git_repository *repo, const char *path);
extern bool file_is_plain_text(git_repository *repo, const char *path);
extern bool file_is_xml(git_repository *repo, const char *path);
extern file_t file_file(git_repository *repo, const char *path);
/* out must at least 85 bytes (longest reported by wc on /etc/mime.types) */
#define FILE_MAX_MIMETYPE_SIZE 96
extern size_t file_mimetype(char **out, git_repository *repo, const char *path);


#endif /* FILE_H */
