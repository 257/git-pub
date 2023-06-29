#ifndef URL_H
#define URL_H

#include <stdbool.h>
#include <ctype.h>
#include <curl/curl.h>

#define MAX_URL_LEN 8192

struct len_type {
	CURL *curl;
	double *len;
	char **type;
};

extern bool is_url(const char *url);
extern int is_urlschemechar(int first_flag, int ch);

/* caller must cleanup curl_easy_cleanup(out->curl) */
extern double url_fetch_header(struct len_type *out, const unsigned char *url);

// char *url_decode(const char *url);
// char *url_decode_mem(const char *url, int len);

/*
 * Similar to the url_decode_{,mem} methods above, but doesn't assume there
 * is a scheme followed by a : at the start of the string. Instead, %-sequences
 * before any : are also parsed.
 */
// char *url_percent_decode(const char *encoded);

// char *url_decode_parameter_name(const char **query);
// char *url_decode_parameter_value(const char **query);

// void end_url_with_slash(struct strbuf *buf, const char *url);
// void str_end_url_with_slash(const char *url, char **dest);
#endif /* URL_H */
