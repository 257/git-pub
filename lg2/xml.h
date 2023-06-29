#ifndef R2F_RSS_H
#define R2F_RSS_H

#include <libxml/encoding.h>
#include <libxml/xmlwriter.h>
#include <libxml/tree.h>

#if defined(LIBXML_WRITER_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)

#define MY_ENCODING "UTF-8"

#endif

extern int write_rss(const char *file);
extern int write_rss2(xmlNodePtr xmlnp, const char *file);
extern int write_rss3(xmlNodePtr rss, const char *path);
extern int write_feedxml(const char *path, xmlNodePtr channel, xmlNodePtr items);
extern int publish_feed(const char *path, xmlNodePtr channel);

struct nsbare {
	const xmlChar *prefix;
	const xmlChar *href;
};

typedef struct nsbare nsbare;

extern nsbare atom_ns;
extern nsbare goog_ns;
extern nsbare itunes_ns;
extern nsbare podcast_ns;

// xmlNsPtr ns[5];

#endif /* R2F_RSS_H */
