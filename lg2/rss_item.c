#include "rss.h"
#include "item.h"
#include "common.h"

#include <sys/stat.h>
#include <stdio.h>

#if defined(LIBXML_WRITER_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)

#define MY_ENCODING "UTF-8"

#endif

#define OP_OK 0
#define OP_FAILED 1

static int item_enclosure_set(git_repository *repo, xmlNodePtr node, item_t *item);
static int item_link_set(git_repository *repo, xmlNodePtr node, item_t *item);
static int enclosure_url(git_repository *repo, xmlNodePtr enclosure, item_t *item);
static void item_itunes_set(xmlNodePtr item, item_t *);

void rss_item_free(item_t *item)
{
#define ITEM_X(tag) git_config_entry_free(item->tag);

	ITEM_ELEMENTS
#undef ITEM_X

	return;
}

int rss_item_fromcfg(item_t *out, const git_config *cfg, git_repository *repo)
{
#define ITEM_X(tag)      \
	out->tag = NULL; \
	git_config_get_entry(&out->tag, cfg, "item." #tag);

	ITEM_ELEMENTS_W3
#undef ITEM_X

	git_config_get_entry(&out->category.domain, cfg, "category.domain");
	git_config_get_entry(&out->category.name, cfg, "category.name");

	git_config_get_entry(&out->enclosure.type, cfg, "enclosure.type");
	git_config_get_entry(&out->enclosure.length, cfg, "enclosure.length");
	git_config_get_entry(&out->enclosure.url, cfg, "enclosure.path");
	git_config_get_entry(&out->itunes.image, cfg, "item.image");
	git_config_get_entry(&out->itunes.episode, cfg, "item.episode");
	git_config_get_entry(&out->itunes.season, cfg, "item.season");
	// config_get_xmlbase(&out->xmlbase, repo);

	return OP_OK;
}

int rss_item_fromstrbuf(const char *cfg, item_t *item)
{
	int err = OP_OK;
	/**
	 * TODO : expose upstream git_config_backend_from_string()
	 * via git_config_fromstr() perhaps
	 */

	/* TODO: write to e->path.conf then open_ondisk */
	return err;
}

size_t rss_item_count(git_index_entry const **out, git_repository *repo,
		      git_index *index)
{
	size_t tally = 0;
	const git_index_entry *e = NULL;
	git_note *note = NULL;
	size_t i, ecount;

	ecount = git_index_entrycount(index);
	for (i = 0; i < ecount && i < MAX_ITEMS; ++i) {
		e = git_index_get_byindex(index, i);
		if (!git_note_read(&note, repo, NULL, &(e->id))) {
			*out++ = e;
			tally++;
		}
	}

	git_index_free(index);
	return tally;
}

size_t rss_item_items2items(git_index_entry const **out, git_repository *repo)
{
	size_t tally = 0;
	git_index *index = { 0 };
	const git_index_entry *e = NULL;
	git_note *note = NULL;
	size_t i, ecount;

	check_lg2(git_repository_index(&index, repo),
		  "Could not open repository index", NULL);

	ecount = git_index_entrycount(index);
	for (i = 0; i < ecount; ++i) {
		e = git_index_get_byindex(index, i);
		if (!git_note_read(&note, repo, NULL, &(e->id))) {
			*out++ = e;
			tally++;
		}
	}

	git_index_free(index);
	return tally;
}

int rss_item_fromitem_t(git_repository *repo, xmlNodePtr *node, item_t *item)
{
	int err = OP_OK;
	*node = xmlNewNode(NULL, BAD_CAST "item");
	if (!*node) {
		fprintf(stderr, "%s(): failed to create item node\n", __func__);
		err = OP_FAILED;
		goto out;
	}

	/* TODO: item_isvalid() */
	/**
	 * All elements of an item are optional, however at least one of title
	 * or description must be present.
	 */

	xmlNodePtr cdata_node = NULL;
	xmlNodePtr child_node = NULL;
#define ITEM_X(tag)                                                            \
	if (item->tag) {                                                       \
		child_node =                                                   \
			xmlNewTextChild(*node, NULL, BAD_CAST #tag, NULL);     \
		cdata_node = xmlNewCDataBlock(NULL, BAD_CAST item->tag->value, \
					      strlen(item->tag->value));       \
		xmlAddChild(child_node, cdata_node);                           \
	}

	ITEM_ELEMENTS_W3_CDATA

#undef ITEM_X

#define ITEM_X(tag)                                     \
	if (item->tag)                                  \
		xmlNewChild(*node, NULL, BAD_CAST #tag, \
			    BAD_CAST item->tag->value);

	ITEM_ELEMENTS_W3_DYNAMIC
	ITEM_ELEMENTS_W3_STATIC

#undef ITEM_X

	xmlNodePtr category;
	if (item->category.domain && item->category.name) {
		if ((category = xmlNewTextChild(*node, NULL, BAD_CAST "category", NULL))) {
			xmlNodePtr category_cdata = xmlNewCDataBlock(
				NULL,
				BAD_CAST item->category.name->value,
				strlen(item->category.name->value)
			);
			xmlNewProp(category, BAD_CAST "domain", BAD_CAST item->category.domain->value);
			xmlAddChild(category, category_cdata);
		}
	}

	/**
	 * TODO : author here will overwrite author from local cfg (general
	 * author)
	 */

	if (item->enclosure.url) {
		item_itunes_set(*node, item);
		item_enclosure_set(repo, *node, item);
	}
	if (item->link) {
		item_link_set(repo, *node, item);
	}

out:
#ifdef DEBUG
	if (err == OP_FAILED)
		fprintf(stderr, "%32.32s(): %-s\n", __func__, dbmsg);
#endif

	return err;
}

static int item_enclosure_set(git_repository *repo, xmlNodePtr node, item_t *item)
{
	int err = OP_FAILED;
	xmlNodePtr enclosure;
	if (!(enclosure = xmlNewNode(NULL, BAD_CAST "enclosure")))
		return err;

	enclosure_url(repo, enclosure, item);
	if (!xmlAddChild(node, enclosure))
		return err;

	return OP_OK;
}
static int enclosure_url(git_repository *repo, xmlNodePtr enclosure, item_t *item)
{
	xmlChar url[MAX_URL_LEN] = { 0 };
	char mime_type[FILE_MAX_MIMETYPE_SIZE] = { 0 };
	unsigned char *urlp = (unsigned char *)item->enclosure.url->value;
	int ret;
#define NDIGITS 16
	char len[NDIGITS] = { 0 };

	struct len_type lt = {
		.len = &item->enclosure.len,
		.type = (char**)&item->enclosure.type->value,
	};


	size_t xmlbase_len = strlen(item->xmlbase->value);
	size_t enclosure_len = strlen(item->enclosure.url->value);

	if (!(is_url(item->enclosure.url->value))) {
		if (!item->xmlbase->value) {
			fprintf(stderr, "%s(): either enclosure must be a URL or xmlbase must be set", __func__);
			return OP_FAILED;
		}
		if (xmlbase_len + enclosure_len > MAX_URL_LEN) {
			fprintf(stderr, "%s(): %s/%s link is too big!\n",
	   	   	   	   __func__,
	   	   	   	   item->xmlbase->value,
	   	   	   	   item->enclosure.url->value);
			return OP_FAILED;
		}
		memcpy(url, item->xmlbase->value, xmlbase_len);
		unsigned int skip = 0;
		if (url[xmlbase_len - 1] != '/') {
			url[xmlbase_len] = '/';
			skip++;
		}
		memcpy(&url[xmlbase_len + skip], urlp, enclosure_len);

		urlp = url;
	}
	xmlNewProp(enclosure, BAD_CAST "url", BAD_CAST urlp);

	fprintf(stderr, "%s(): type=%s\n", __func__, item->enclosure.type->value);
	if (!(item->enclosure.type && item->enclosure.type->value))
		if ((ret = file_mimetype(mime_type, repo, item->enclosure.url->value)))
			item->enclosure.type->value = (const char*)mime_type;

	if (!(item->enclosure.length)) {
		item->enclosure.len = file_len(repo, item->enclosure.url->value);
		if (!(lt.curl = curl_easy_init()))
     	     	     *lt.len = 0;
		else
			url_fetch_header(&lt, urlp);

		char *buf = gcvt(*lt.len, NDIGITS, len);
		assert(buf == len);
		xmlNewProp(enclosure, BAD_CAST "length", BAD_CAST len);
		if (lt.curl)
			curl_easy_cleanup(lt.curl);

	} else {
		fprintf(stderr, "%s(): lenght=%s\n", __func__, item->enclosure.length->value);
		xmlNewProp(enclosure, BAD_CAST "length",
			   BAD_CAST item->enclosure.length->value);
	}

	xmlNewProp(enclosure, BAD_CAST "type",
		   BAD_CAST item->enclosure.type->value);

	return OP_OK;
}

static int item_link_set(git_repository *repo, xmlNodePtr parent, item_t *item)
{
	int err = OP_FAILED;

	xmlChar url[MAX_URL_LEN] = { 0 };
	unsigned char *urlp = (unsigned char *)item->link->value;
	size_t xmlbase_len = strlen(item->xmlbase->value);

	memcpy(url, item->xmlbase->value, xmlbase_len);
	unsigned int skip = 0;
	if (url[xmlbase_len - 1] != '/') {
		url[xmlbase_len] = '/';
		skip++;
	}
	memcpy(&url[xmlbase_len + skip], urlp, strlen(item->link->value));
	urlp = url;

	if (!xmlNewChild(parent, NULL, BAD_CAST "link", BAD_CAST url))
		return err;

	return OP_OK;
}


static void item_itunes_set(xmlNodePtr node, item_t *item)
{
	xmlNsPtr nsp;
	if (!(nsp = xmlNewNs(NULL, itunes_ns.href, itunes_ns.prefix)))
		return;

	if (item->itunes.image) {
		xmlNodePtr image = xmlNewNode(nsp, BAD_CAST "image");
		xmlNewProp(image, BAD_CAST "href", BAD_CAST item->itunes.image->value);
		xmlAddChild(node, image);
	}
	if (item->itunes.episode)
		xmlNewTextChild(node, nsp, BAD_CAST "episode", BAD_CAST item->itunes.episode->value);
	if (item->itunes.season)
		xmlNewTextChild(node, nsp, BAD_CAST "season", BAD_CAST item->itunes.season->value);
}
