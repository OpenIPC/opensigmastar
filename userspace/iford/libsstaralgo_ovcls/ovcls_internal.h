#ifndef OVCLS_INTERNAL_H
#define OVCLS_INTERNAL_H

#include "algo_common.h"

#pragma GCC visibility push(hidden)

#define EMBED_SIZE  1024
#define TEXT_TOKENS 52

struct vocab_word {
	char *text;
	size_t len;
	int id;
};

struct vocab {
	struct vocab_word *word;
	unsigned int size;
	unsigned int count;
};

int vocab_load(struct vocab *v, const char *path);
void vocab_free(struct vocab *v);
void vocab_encode(struct vocab *v, const char *text, int *tokens, int room);

/* The embeddings of a matrix lie row after row in each column */
void embed_normalize(float *v);
float embed_norm(const float *v);
void embed_match(const float *matrix, int rows, const float *v, float *out);
int embed_best(float *score, int count, float *best);

#pragma GCC visibility pop

#endif
