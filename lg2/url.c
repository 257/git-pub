#include "common.h"
/* from git.git/url.c */
#include "url.h"

int is_urlschemechar(int first_flag, int ch)
{
	/*
	 * The set of valid URL schemes, as per STD66 (RFC3986) is
	 * '[A-Za-z][A-Za-z0-9+.-]*'. But use slightly looser check
	 * of '[A-Za-z0-9][A-Za-z0-9+.-]*' because earlier version
	 * of check used '[A-Za-z0-9]+' so not to break any remote
	 * helpers.
	 */
	int alphanumeric, special;
	alphanumeric = ch > 0 && isalnum(ch);
	special = ch == '+' || ch == '-' || ch == '.';
	return alphanumeric || (!first_flag && special);
}

bool is_url(const char *url)
{
	/* Is "scheme" part reasonable? */
	if (!url || !is_urlschemechar(1, *url++))
		return 0;
	while (*url && *url != ':') {
		if (!is_urlschemechar(0, *url++))
			return 0;
	}
	/* We've seen "scheme"; we want colon-slash-slash */
	return (url[0] == ':' && url[1] == '/' && url[2] == '/');
}

static size_t header_callback(char *buffer, size_t size, size_t nitems,
			      void *userdata)
{
	/* received header is nitems * size long in 'buffer' NOT ZERO TERMINATED */
	/* 'userdata' is set with CURLOPT_HEADERDATA */
	return nitems * size;
}

static void noop_write(void *ptr, size_t size, size_t nmemb, void *stream)
{
	return;
}

double url_fetch_header(struct len_type *out, const unsigned char *url)
{
	fprintf(stderr, "%s(): %s\n", __func__, url);

	curl_easy_setopt(out->curl, CURLOPT_URL, url);

	curl_easy_setopt(out->curl, CURLOPT_HEADERFUNCTION, header_callback);
	curl_easy_setopt(out->curl, CURLOPT_WRITEFUNCTION, noop_write);
	/* complete within 1 seconds */
	curl_easy_setopt(out->curl, CURLOPT_TIMEOUT, 1L);

	curl_easy_perform(out->curl);

	curl_easy_getinfo(out->curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD, out->len);

	/**
	 * The ct pointer will be NULL or
	 * pointing to private memory you MUST NOT free it -
	 * it gets freed when you call curl_easy_cleanup on the corresponding
	 * CURL handle.
	 */
	curl_easy_getinfo(out->curl, CURLINFO_CONTENT_TYPE, out->type);

	return *out->len;
}
