#ifndef R2f_ITEM_H
#define R2f_ITEM_H

#include <string.h>
#include <git2.h>

#include "xml.h"

#include "itunes.h"

typedef struct item item_t;

// GIT_EXTERN(void) item_set_size(item *item);
typedef void GIT_CALLBACK(item_set_size)(item_t *item);
// GIT_EXTERN(size_t) item_get_size(item *item);
typedef size_t GIT_CALLBACK(item_get_size)(item_t *item, unsigned int);

extern int rss_item_fromcfg(item_t *out, const git_config *, git_repository *);
extern int rss_item_fromstrbuf(const char *, item_t *);
extern int rss_item_fromitem_t(git_repository *repo, xmlNodePtr *node, item_t *item);
extern size_t rss_item_count(git_index_entry const **out, git_repository *,
			     git_index *);
void rss_item_free(item_t *item);

struct source {
	git_config_entry *url;
	git_config_entry *anchor;
};
struct enclosure {
	git_config_entry *url;
	git_config_entry *type;
	git_config_entry *length;
	double len;
};

struct category {
	git_config_entry *domain;
	git_config_entry *name;
};


#define ITEM_ELEMENTS_W3_CDATA \
	ITEM_X(description)     \
	ITEM_X(title)

#define ITEM_ELEMENTS_W3_STATIC \
	ITEM_X(author)          \
	ITEM_X(comments)

#define ITEM_ELEMENTS_W3_DYNAMIC \
	ITEM_X(guid)             \
	ITEM_X(pubDate)          \
	ITEM_X(source)

#define ITEM_ELEMENTS_XMLBASE ITEM_X(xmlbase)

#define ITEM_ELEMENTS_W3        \
	ITEM_ELEMENTS_W3_CDATA \
	ITEM_ELEMENTS_W3_STATIC \
	ITEM_ELEMENTS_W3_DYNAMIC

#define ITEM_ELEMENTS_ITUNES ITEM_X(image)

#define ITEM_ELEMENTS    \
	ITEM_ELEMENTS_W3 \
	ITEM_ELEMENTS_XMLBASE

struct item {
#define ITEM_X(tag) git_config_entry *tag;

	ITEM_ELEMENTS

#undef ITEM_X
	git_config_entry *link;
	git_config_entry *type;
	git_config_entry *length;

	struct category category;

	size_t episode;
	/* struct source source; // TODO: implement */
	struct itunes itunes;
	struct enclosure enclosure;
};

/*
void item_init(item_t *item)
{
#define ITEM_X(tag) \
	item->tag.name = #tag; \
	item->tag.free = git_config_entry_free;

	ITEM_ELEMENTS
#undef ITEM_X
}
*/

#endif /* R2F_ITEM_H */
