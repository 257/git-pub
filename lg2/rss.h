#ifndef RSS_H
#define RSS_H

#include <stdio.h>
#include <string.h>
#include <git2.h>

#include "r2f.h"
#include "xml.h"
#include "itunes.h"

#define MAX_ITEMS 8192

typedef struct channel channel_t;

// GIT_EXTERN(void) channel_set_size(channel *channel);
typedef void GIT_CALLBACK(channel_set_size)(channel_t *channel);
// GIT_EXTERN(size_t) channel_get_size(channel *channel);
typedef size_t GIT_CALLBACK(channel_get_size)(channel_t *channel, unsigned int);

GIT_EXTERN(int) rss_fromcfg(const char **out, const git_config *cfg);

/* https://validator.w3.org/feed/docs/rss2.html#requiredChannelElements */
#define CHANNEL_ELEMENTS_REQUIRED \
	CHANNEL_X(title)          \
	CHANNEL_X(link)           \
	CHANNEL_X(description)

#define CHANNEL_ELEMENTS_OPTIONAL \
	CHANNEL_X(language)       \
	CHANNEL_X(copyright)      \
	CHANNEL_X(managingEditor) \
	CHANNEL_X(webMaster)      \
	CHANNEL_X(pubdata)        \
	CHANNEL_X(lastBuildDate)  \
	CHANNEL_X(category)       \
	CHANNEL_X(generator)      \
	CHANNEL_X(docs)           \
	CHANNEL_X(skipHours)      \
	CHANNEL_X(skipDays)

/* TODO: these could have attributes */
#define CHANNEL_ELEMENTS_SUBS \
	CHANNEL_X(image)    \
	CHANNEL_X(cloud)    \
	CHANNEL_X(ttl)      \
	CHANNEL_X(textInput)

#define CHANNEL_ELEMENTS_SANSUBS \
	CHANNEL_ELEMENTS_REQUIRED  \
	CHANNEL_ELEMENTS_OPTIONAL

#define CHANNEL_ELEMENTS          \
	CHANNEL_ELEMENTS_SANSUBS \
	CHANNEL_ELEMENTS_SUBS

struct channel {
#define CHANNEL_X(tag) git_config_entry *tag;
	CHANNEL_ELEMENTS
#undef CHANNEL_X
	struct itunes itunes;
};

/*
void channel_t_init(channel_t *c)
{
#define CHANNEL_X(tag) \
	c->tag.name = #tag; \
	c->tag.free = git_config_entry_free;

	CHANNEL_ELEMENTS
#undef CHANNEL_X
}

void channel_init2(git_config *cfg)
{
#define CHANNEL_X(tag) \
	git_config_set_string(cfg, #tag, NULL);

	CHANNEL_ELEMENTS
#undef CHANNEL_X
}
*/

/* TODO: channel.generator.value = R2F_NAME; */

#endif /* RSS_H */
