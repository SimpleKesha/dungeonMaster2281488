#ifndef BITSET_H
#define BITSET_H

#include <stddef.h>

typedef unsigned long long bsw_t;

#define BS_WORD_BITS 64u
#define BS_HIGH_BIT  0x8000000000000000ull
#define BS_LOW_BIT   1ull

#define BS_OK           0
#define BS_ERR_NULL     (-1)
#define BS_ERR_RANGE    (-2)
#define BS_ERR_MEMORY   (-3)
#define BS_ERR_INDEX    (-4)
#define BS_ERR_SIZE     (-5)
#define BS_ERR_LOCKED   (-6)

#define BS_NO_ELEMENT   ((size_t)-1)

typedef enum bs_mode {
    BS_MODE_SHIFT = 0,
    BS_MODE_DIV   = 1
} bs_mode;

typedef struct bs_set {
    bsw_t *words;
    size_t range;
    size_t wordCount;
    bsw_t tailMask;
    bs_mode mode;
} bs_set;

const char *bs_strerror(int code);

size_t bs_words_needed(size_t range);

int bs_create(size_t range, bs_set **out, bs_mode mode);

void bs_destroy(bs_set *s);

bs_mode bs_mode_of(const bs_set *s);
void    bs_set_mode(bs_set *s, bs_mode mode);

size_t bs_word_index(const bs_set *s, size_t value, bs_mode mode);

unsigned bs_bit_index(const bs_set *s, size_t value, bs_mode mode);

int bs_insert(bs_set *s, size_t value);
int bs_erase(bs_set *s, size_t value);

int bs_contains(const bs_set *s, size_t value, int *out);

int bs_union(const bs_set *dst, const bs_set *a, const bs_set *b);
int bs_intersect(const bs_set *dst, const bs_set *a, const bs_set *b);
int bs_difference(const bs_set *dst, const bs_set *a, const bs_set *b);

int bs_complement(const bs_set *dst, const bs_set *src);

size_t bs_count(const bs_set *s);

void bs_clear(const bs_set *s);

void bs_fill(const bs_set *s);

int bs_is_empty(const bs_set *s);
int bs_is_full(const bs_set *s);
int bs_is_subset(const bs_set *a, const bs_set *b);

size_t bs_popcount_word(bsw_t w);

size_t bs_last(const bs_set *s);

int bs_exists(const bs_set *s, size_t value);

int bs_first(const bs_set *s, size_t *out);
int bs_next(const bs_set *s, size_t value, size_t *out);

#endif
