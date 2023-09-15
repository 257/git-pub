#include "xml.h"
#include "itunes.h"

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define OP_OK       0
#define OP_FAILED   1

static char *msg = "[OK]";

nsbare atom_ns = {
	BAD_CAST "atom",
	BAD_CAST "http://www.w3.org/2005/Atom",
};
nsbare goog_ns = {
	BAD_CAST "googleplay",
	BAD_CAST "https://www.google.com/schemas/play-podcasts/1.0/play-podcasts.xsd",
};
nsbare podcast_ns = {
	BAD_CAST "podcast",
	BAD_CAST "https://podcastindex.org/namespace/1.0",
};
nsbare itunes_ns = {
	BAD_CAST "itunes",
	BAD_CAST "http://www.itunes.com/dtds/podcast-1.0.dtd",
};


static nsbare *nsini[] = { &atom_ns, &goog_ns, &itunes_ns, &podcast_ns, NULL };

static int r2f_declare_ns(xmlNodePtr rss)
{
	nsbare **barerunner = nsini;
	int ret = OP_OK;

	while (*barerunner) {
		if (!xmlNewNs(rss, (*barerunner)->href,
			      (*barerunner)->prefix)) {
			msg = "xmlNewNs failed";
			ret = OP_FAILED;
			goto out;
		}
		barerunner++;
	}

	if (!xmlNewProp(rss, BAD_CAST "version", BAD_CAST "2.0")) {
		msg = "Error sertting version for rss";
		ret = OP_FAILED;
		goto out;
	}
out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

static int add_item_to_channel(xmlNodePtr channel)
{
	int ret = OP_OK;
	xmlNodePtr pubsub = NULL;
	xmlNodePtr self_link = NULL;

	pubsub = xmlNewNode(NULL, BAD_CAST "link");
	if (!pubsub) {
		msg = "failed pubsub";
		ret = OP_FAILED;
		goto out;
	}
	xmlNewProp(pubsub, BAD_CAST "rel", BAD_CAST "hub");
	xmlNewProp(pubsub, BAD_CAST "href",
		   BAD_CAST "https://pubsubhubbub.appspot.com/");

	if (!xmlAddChild(channel, pubsub)) {
		msg = "failed adding pubsub to channel";
		ret = OP_FAILED;
		goto out;
	}

	self_link = xmlNewNode(NULL, BAD_CAST "link");
	if (!self_link) {
		msg = "failed self_link";
		ret = OP_FAILED;
		goto out;
	}
	xmlNewProp(self_link, BAD_CAST "rel", BAD_CAST "self");
	xmlNewProp(self_link, BAD_CAST "href",
		   BAD_CAST "http://jrun.nsupdate.org/podcasts");
	if (!xmlAddChild(channel, self_link)) {
		msg = "failed adding self_link to channel";
		ret = OP_FAILED;
		goto out;
	}

out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

static int add_item_to_channel2(xmlNodePtr channel, xmlNodePtr item)
{
	int ret = OP_OK;

	if (!xmlAddChild(channel, item)) {
		msg = "failed adding item to channel";
		ret = OP_FAILED;
		goto out;
	}
out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

int write_rss(const char *file)
{
	int ret = OP_OK;
	xmlTextWriterPtr writer = NULL;
	xmlDocPtr doc = NULL;
	xmlNodePtr rss = NULL;
	xmlNodePtr channel = NULL;

	doc = xmlNewDoc(BAD_CAST XML_DEFAULT_VERSION);
	if (doc == NULL) {
		msg = "Error creating the xml document tree";
		ret = OP_FAILED;
		goto out;
	}

	rss = xmlNewNode(NULL, BAD_CAST "rss");
	if (!rss) {
		msg = "Error creating rss node";
		ret = OP_FAILED;
		goto out;
	}

	if (r2f_declare_ns(rss) == OP_FAILED)
		goto out;

	channel = xmlNewNode(NULL, BAD_CAST "channel");
	if (!channel) {
		msg = "Error creating channel node";
		ret = OP_FAILED;
		goto out;
	}

	if (add_item_to_channel(channel) == OP_FAILED)
		goto out;

	if (!xmlAddChild(rss, channel)) {
		msg = "Error adding channel to rss";
		ret = OP_FAILED;
		goto out;
	}

	xmlDocSetRootElement(doc, rss);
	if (!doc->children) {
		msg = "Error setting rss as root";
		ret = OP_FAILED;
		goto out;
	};

	/* Create a new XmlWriter for DOM tree, with no compression. */
	writer = xmlNewTextWriterTree(doc, rss, 0);
	if (!writer) {
		msg = "Error creating the xml writer";
		ret = OP_FAILED;
		goto out;
	}

	if (xmlSaveFileEnc(file, doc, MY_ENCODING) == -1) {
		msg = "xmlSaveFileEnc failed!";
		ret = OP_FAILED;
		goto out;
	}

	xmlFreeDoc(doc);
out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

int write_rss2(xmlNodePtr xmlnp, const char *file)
{
	int ret = OP_OK;
	xmlTextWriterPtr writer = NULL;
	xmlDocPtr doc = NULL;
	xmlNodePtr rss = NULL;
	xmlNodePtr channel = NULL;

	doc = xmlNewDoc(BAD_CAST XML_DEFAULT_VERSION);
	if (!doc) {
		msg = "Error creating the xml document tree";
		ret = OP_FAILED;
		goto out;
	}

	xmlNodePtr css = xmlNewDocPI(doc, BAD_CAST "xml-stylesheet", BAD_CAST "");
	if (!css) {
		msg = "Error adding xml-stylesheet PI";
		ret = OP_FAILED;
		goto out;
	}
	if (!xmlNewProp(rss, BAD_CAST "href", BAD_CAST "/rss.xsl")) {
		msg = "Error adding href to xml-stylesheet PI";
		ret = OP_FAILED;
		goto out;
	}
	if (!xmlNewProp(rss, BAD_CAST "type", BAD_CAST "text/xsl")) {
		msg = "Error adding type to xml-stylesheet PI";
		ret = OP_FAILED;
		goto out;
	}

	rss = xmlNewNode(NULL, BAD_CAST "rss");
	if (!rss) {
		msg = "Error creating rss node";
		ret = OP_FAILED;
		goto out;
	}

	if (r2f_declare_ns(rss) == OP_FAILED)
		goto out;

	channel = xmlNewNode(NULL, BAD_CAST "channel");
	if (!channel) {
		msg = "Error creating channel node";
		ret = OP_FAILED;
		goto out;
	}

	if (add_item_to_channel2(channel, xmlnp) == OP_FAILED)
		goto out;

	if (!xmlAddChild(rss, channel)) {
		msg = "Error adding channel to rss";
		ret = OP_FAILED;
		goto out;
	}

	xmlDocSetRootElement(doc, rss);
	if (!doc->children) {
		msg = "Error setting rss as root";
		ret = OP_FAILED;
		goto out;
	};

	/* Create a new XmlWriter for DOM tree, with no compression. */
	writer = xmlNewTextWriterTree(doc, rss, 0);
	if (!writer) {
		msg = "Error creating the xml writer";
		ret = OP_FAILED;
		goto out;
	}

	if (xmlSaveFileEnc(file, doc, MY_ENCODING) == -1) {
		msg = "xmlSaveFileEnc failed!";
		ret = OP_FAILED;
		goto out;
	}

	xmlFreeDoc(doc);
out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

int write_rss3(xmlNodePtr rss, const char *path)
{
	int ret = OP_OK;
	xmlTextWriterPtr writer = NULL;
	xmlDocPtr doc = NULL;

	doc = xmlNewDoc(BAD_CAST XML_DEFAULT_VERSION);
	if (doc == NULL) {
		msg = "Error creating the xml document tree";
		ret = OP_FAILED;
		goto out;
	}

	xmlDocSetRootElement(doc, rss);
	if (!doc->children) {
		msg = "Error setting rss as root";
		ret = OP_FAILED;
		goto out;
	};

	/* Create a new XmlWriter for DOM tree, with no compression. */
	writer = xmlNewTextWriterTree(doc, rss, 0);
	if (!writer) {
		msg = "Error creating the xml writer";
		ret = OP_FAILED;
		goto out;
	}

	if (xmlSaveFileEnc(path, doc, MY_ENCODING) == -1) {
		msg = "xmlSaveFileEnc failed!";
		ret = OP_FAILED;
		goto out;
	}

	xmlFreeDoc(doc);
out:
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%16.16s(): %-s\n", __func__, msg);
#endif
	return ret;
}

int publish_feed(const char *path, xmlNodePtr channel)
{
	int ret = OP_OK;
	xmlTextWriterPtr writer = NULL;
	xmlDocPtr doc = NULL;
	xmlNodePtr rss = NULL;

	rss = xmlNewNode(NULL, BAD_CAST "rss");
	if (!rss) {
		msg = "Error creating the xml document tree";
		ret = OP_FAILED;
		goto cleanup;
	}

	if (r2f_declare_ns(rss) == OP_FAILED)
		goto cleanup;

	if (!xmlAddChild(rss, channel)) {
		msg = "Error adding channel to rss";
		ret = OP_FAILED;
		goto cleanup;
	}

	doc = xmlNewDoc(BAD_CAST XML_DEFAULT_VERSION);
	if (!doc) {
		fprintf(stderr, "xmlNewDoc failed\n");
		return OP_FAILED;
	}

	xmlNodePtr css = xmlNewDocPI(doc, BAD_CAST "xml-stylesheet",
				     BAD_CAST
				     "href=\"/rss.xsl\" type=\"text/xsl\"");

	if (!css) {
		msg = "failed to cread css";
		ret = OP_FAILED;
		goto cleanup;
	}
	/*
	if (!xmlNewProp(css, BAD_CAST "href", BAD_CAST "/rss.xsl")) {
		msg = "failed set href of css";
		ret = OP_FAILED;
		goto cleanup;
	}
	if (!xmlNewProp(css, BAD_CAST "type", BAD_CAST "text/xsl")) {
		msg = "failed set type of css";
		ret = OP_FAILED;
		goto cleanup;
	}
	*/

	xmlDocSetRootElement(doc, css);
	if (xmlDocGetRootElement(doc) == css) {
		msg = "css is not doc's root";
		ret = OP_FAILED;
		goto cleanup;
	}
	xmlAddNextSibling(css, rss);

	/* Create a new XmlWriter for DOM tree, with no compression. */
	writer = xmlNewTextWriterTree(doc, rss, 0);
	if (!writer) {
		msg = "Error creating the xml writer";
		ret = OP_FAILED;
		goto cleanup;
	}

#ifdef DEBUG
	if (xmlSaveFormatFileEnc("-", doc, MY_ENCODING, 1) == -1) {
		xmlFreeTextWriter(writer);
		msg = "xmlSaveFormatFileEnc failed!";
		ret = OP_FAILED;
	}
#endif

	if (xmlSaveFormatFileEnc(path, doc, MY_ENCODING, 1) == -1) {
		xmlFreeTextWriter(writer);
		msg = "xmlSaveFileEnc failed!";
		ret = OP_FAILED;
	}

cleanup:
	xmlFreeDoc(doc);
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%32.32s(): %-s\n", __func__, msg);
#endif
	return ret;
}

int publish_feed2(const char *path, xmlNodePtr channel)
{
	int ret = OP_OK;
	xmlTextWriterPtr writer = NULL;
	xmlDocPtr doc = NULL;
	xmlNodePtr rss = NULL;

	doc = xmlNewDoc(BAD_CAST XML_DEFAULT_VERSION);
	if (!doc) {
		msg = "Error creating the xml document tree";
		return OP_FAILED;
	}

	rss = xmlNewNode(NULL, BAD_CAST "rss");
	if (!rss) {
		msg = "Error creating the xml document tree";
		ret = OP_FAILED;
		goto cleanup;
	}

	if (r2f_declare_ns(rss) == OP_FAILED)
		goto cleanup;

	if (!xmlAddChild(rss, channel)) {
		msg = "Error adding channel to rss";
		ret = OP_FAILED;
		goto cleanup;
	}

	xmlDocSetRootElement(doc, rss);
	if (!doc->children) {
		msg = "Error setting rss as root";
		ret = OP_FAILED;
		goto cleanup;
	};

	/* Create a new XmlWriter for DOM tree, with no compression. */
	writer = xmlNewTextWriterTree(doc, rss, 0);
	if (!writer) {
		msg = "Error creating the xml writer";
		ret = OP_FAILED;
		goto cleanup;
	}

	if (xmlSaveFileEnc(path, doc, MY_ENCODING) == -1) {
		xmlFreeTextWriter(writer);
		msg = "xmlSaveFileEnc failed!";
		ret = OP_FAILED;
	}

cleanup:
	xmlFreeDoc(doc);
#ifdef DEBUG
	if (ret == OP_FAILED)
		fprintf(stderr, "%32.32s(): %-s\n", __func__, msg);
#endif
	return ret;
}
