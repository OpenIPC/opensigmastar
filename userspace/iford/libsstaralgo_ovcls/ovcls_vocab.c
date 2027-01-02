#include <stdlib.h>
#include <string.h>

#include "ovcls_internal.h"

#define TOKEN_START 101
#define TOKEN_END   102

static struct vocab_word *vocab_slot(const struct vocab *v, const char *text, size_t len)
{
	unsigned int hash = 2166136261u;
	size_t i;

	for (i = 0; i < len; i++)
		hash = (hash ^ (unsigned char)text[i]) * 16777619u;
	while (v->word[hash % v->size].text && (v->word[hash % v->size].len != len || memcmp(v->word[hash % v->size].text, text, len)))
		hash++;
	return &v->word[hash % v->size];
}

static void vocab_grow(struct vocab *v)
{
	struct vocab_word *old = v->word;
	unsigned int size = v->size;
	unsigned int i;

	v->size = size ? size * 2 : 1024;
	v->word = calloc(v->size, sizeof(*v->word));
	for (i = 0; i < size; i++) {
		if (old[i].text)
			*vocab_slot(v, old[i].text, old[i].len) = old[i];
	}
	free(old);
}

/* The id of a word; one that is not there yet is added with the given id */
static int vocab_get(struct vocab *v, const char *text, size_t len, int id)
{
	struct vocab_word *word;

	if (v->count * 2 >= v->size)
		vocab_grow(v);
	word = vocab_slot(v, text, len);
	if (!word->text) {
		word->text = malloc(len + 1);
		memcpy(word->text, text, len);
		word->len = len;
		word->id = id;
		v->count++;
	}
	return word->id;
}

/* One word per line, the number of the line is its id */
int vocab_load(struct vocab *v, const char *path)
{
	FILE *fp = fopen(path, "r");
	char *line = NULL;
	size_t size = 0;
	ssize_t len;
	int id = 0;

	if (!fp) {
		perror(path);
		return 5;
	}
	while ((len = getline(&line, &size, fp)) >= 0) {
		if (len && line[len - 1] == '\n')
			len--;
		vocab_get(v, line, len, id++);
	}
	free(line);
	fclose(fp);
	return 0;
}

void vocab_free(struct vocab *v)
{
	unsigned int i;

	for (i = 0; i < v->size; i++)
		free(v->word[i].text);
	free(v->word);
	memset(v, 0, sizeof(*v));
}

static size_t char_size(unsigned char c)
{
	if ((c & 0xf8) == 0xf0)
		return 4;
	if ((c & 0xf0) == 0xe0)
		return 3;
	return (c & 0xe0) == 0xc0 ? 2 : 1;
}

/* Words are split at spaces; one that is not in the list goes in character by character. A long text is cut */
void vocab_encode(struct vocab *v, const char *text, int *tokens, int room)
{
	int *end = tokens + room - 1;

	*tokens++ = TOKEN_START;
	while (tokens < end && *(text += strspn(text, " "))) {
		size_t len = strcspn(text, " ");
		struct vocab_word *word = v->size ? vocab_slot(v, text, len) : NULL;

		if (word && word->text) {
			*tokens++ = word->id;
			text += len;
			continue;
		}
		while (len && tokens < end) {
			size_t n = char_size(*text);

			if (n > len)
				n = 1;
			*tokens++ = vocab_get(v, text, n, 0);
			text += n;
			len -= n;
		}
	}
	*tokens = TOKEN_END;
}
