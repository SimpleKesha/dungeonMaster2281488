#include "bitset.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void bs_trim_tail(const bs_set *s)
{
    if (s->wordCount > 0) {
        s->words[s->wordCount - 1] &= s->tailMask;
    }
}

static int bs_check(const bs_set *s, size_t value)
{
    if (s == NULL) {
        return BS_ERR_NULL;
    }
    if (value >= s->range) {
        return BS_ERR_INDEX;
    }
    return BS_OK;
}

const char *bs_strerror(int code)
{
    switch (code) {
    case BS_OK:          return "успех";
    case BS_ERR_NULL:    return "BS_ERR_NULL: нулевой указатель";
    case BS_ERR_RANGE:   return "BS_ERR_RANGE: размер диапазона должен быть > 0";
    case BS_ERR_MEMORY:  return "BS_ERR_MEMORY: не удалось выделить память";
    case BS_ERR_INDEX:   return "BS_ERR_INDEX: число вне диапазона";
    case BS_ERR_SIZE:    return "BS_ERR_SIZE: множества разного размера";
    case BS_ERR_LOCKED:  return "BS_ERR_LOCKED: множество защищено от изменений";
    default:             return "неизвестный код ошибки";
    }
}

size_t bs_words_needed(size_t range)
{
    if (range == 0) {
        return 0;
    }

    return range / BS_WORD_BITS + (range % BS_WORD_BITS != 0 ? 1 : 0);
}

int bs_create(size_t range, bs_set **out, bs_mode mode)
{
    bs_set *s;
    unsigned tailBits;

    if (out == NULL) {
        return BS_ERR_NULL;
    }
    *out = NULL;
    if (range == 0) {
        return BS_ERR_RANGE;
    }
    s = (bs_set *)malloc(sizeof *s);
    if (s == NULL) {
        return BS_ERR_MEMORY;
    }

    memset(s, 0, sizeof *s);
    s->mode = mode;
    s->range = range;
    s->wordCount = bs_words_needed(range);
    s->words = (bsw_t *)calloc(s->wordCount, sizeof(bsw_t));
    if (s->words == NULL) {
        free(s);
        return BS_ERR_MEMORY;
    }

    tailBits = (unsigned)(range % BS_WORD_BITS);
    s->tailMask = (tailBits == 0) ? ~(bsw_t)0
                                  : (((bsw_t)1 << tailBits) - 1);

    *out = s;
    return BS_OK;
}

void bs_destroy(bs_set *s)
{
    if (s == NULL) {
        return;
    }
    free(s->words);
    s->words = NULL;
    s->range = 0;
    s->wordCount = 0;
    s->tailMask = 0;
}

bs_mode bs_mode_of(const bs_set *s)
{
    return s->mode;
}

void bs_set_mode(bs_set *s, bs_mode mode)
{
    if (s != NULL) {
        s->mode = mode;
    }
}

size_t bs_word_index(const bs_set *s, size_t value, bs_mode mode)
{
    (void)s;
    if (mode == BS_MODE_DIV) {
        return value / BS_WORD_BITS;
    }
    return value >> 6;
}

unsigned bs_bit_index(const bs_set *s, size_t value, bs_mode mode)
{
    (void)s;
    if (mode == BS_MODE_DIV) {
        return (unsigned)(value % BS_WORD_BITS);
    }
    return (unsigned)(value & (BS_WORD_BITS - 1));
}

int bs_insert(bs_set *s, size_t value)
{
    int rc = bs_check(s, value);
    if (rc != BS_OK) {
        return rc;
    }
    s->words[bs_word_index(s, value, s->mode)] |=
        BS_LOW_BIT << bs_bit_index(s, value, s->mode);
    return BS_OK;
}

int bs_erase(bs_set *s, size_t value)
{
    int rc = bs_check(s, value);
    if (rc != BS_OK) {
        return rc;
    }
    s->words[bs_word_index(s, value, s->mode)] &=
        ~(BS_LOW_BIT << bs_bit_index(s, value, s->mode));
    return BS_OK;
}

int bs_contains(const bs_set *s, size_t value, int *out)
{
    int rc = bs_check(s, value);
    if (rc != BS_OK) {
        return rc;
    }
    if (out == NULL) {
        return BS_ERR_NULL;
    }
    *out = (s->words[bs_word_index(s, value, s->mode)] &
            (BS_LOW_BIT << bs_bit_index(s, value, s->mode))) != 0;
    return BS_OK;
}

int bs_union(const bs_set *dst, const bs_set *a, const bs_set *b)
{
    if (dst == NULL || a == NULL || b == NULL) {
        return BS_ERR_NULL;
    }
    if (a->range != b->range || a->range != dst->range) {
        return BS_ERR_SIZE;
    }
    for (size_t i = 0; i < a->wordCount; ++i) {
        dst->words[i] = a->words[i] | b->words[i];
    }
    bs_trim_tail(dst);
    return BS_OK;
}

int bs_intersect(const bs_set *dst, const bs_set *a, const bs_set *b)
{
    if (dst == NULL || a == NULL || b == NULL) {
        return BS_ERR_NULL;
    }
    if (a->range != b->range || a->range != dst->range) {
        return BS_ERR_SIZE;
    }
    for (size_t i = 0; i < a->wordCount; ++i) {
        dst->words[i] = a->words[i] & b->words[i];
    }
    bs_trim_tail(dst);
    return BS_OK;
}

int bs_difference(const bs_set *dst, const bs_set *a, const bs_set *b)
{
    if (dst == NULL || a == NULL || b == NULL) {
        return BS_ERR_NULL;
    }
    if (a->range != b->range || a->range != dst->range) {
        return BS_ERR_SIZE;
    }
    for (size_t i = 0; i < a->wordCount; ++i) {
        dst->words[i] = a->words[i] & ~b->words[i];
    }
    bs_trim_tail(dst);
    return BS_OK;
}

int bs_complement(const bs_set *dst, const bs_set *src)
{
    if (dst == NULL || src == NULL) {
        return BS_ERR_NULL;
    }
    if (dst->range != src->range) {
        return BS_ERR_SIZE;
    }
    for (size_t i = 0; i < src->wordCount; ++i) {
        dst->words[i] = ~src->words[i];
    }

    bs_trim_tail(dst);
    return BS_OK;
}

size_t bs_count(const bs_set *s)
{
    size_t total = 0;

    if (s == NULL) {
        return 0;
    }
    for (size_t i = 0; i < s->wordCount; ++i) {
        total += bs_popcount_word(s->words[i]);
    }
    return total;
}

size_t bs_popcount_word(bsw_t w)
{
    size_t total = 0;

    while (w != 0) {
        w &= w - 1;
        ++total;
    }
    return total;
}

void bs_clear(const bs_set *s)
{
    if (s != NULL) {
        memset(s->words, 0, s->wordCount * sizeof(bsw_t));
    }
}

void bs_fill(const bs_set *s)
{
    if (s == NULL) {
        return;
    }
    for (size_t i = 0; i < s->wordCount; ++i) {
        s->words[i] = ~(bsw_t)0;
    }
    bs_trim_tail(s);
}

int bs_is_empty(const bs_set *s)
{
    if (s == NULL) {
        return 1;
    }
    for (size_t i = 0; i < s->wordCount; ++i) {
        if (s->words[i] != 0) {
            return 0;
        }
    }
    return 1;
}

int bs_is_full(const bs_set *s)
{
    size_t last = 0;

    if (s == NULL) {
        return 0;
    }
    if (s->wordCount == 0) {
        return 1;
    }

    for (size_t i = 0; i + 1 < s->wordCount; ++i) {
        if (s->words[i] != ~(bsw_t)0) {
            return 0;
        }
    }
    last = s->wordCount - 1;
    return s->words[last] == s->tailMask;
}

int bs_is_subset(const bs_set *a, const bs_set *b)
{
    if (a == NULL || b == NULL || a->range != b->range) {
        return 0;
    }
    for (size_t i = 0; i < a->wordCount; ++i) {
        if ((a->words[i] & ~b->words[i]) != 0) {
            return 0;
        }
    }
    return 1;
}

int bs_exists(const bs_set *s, size_t value)
{
    int v = 0;

    if (bs_contains(s, value, &v) != BS_OK) {
        return BS_ERR_INDEX;
    }
    return v;
}

size_t bs_last(const bs_set *s)
{
    if (s == NULL) {
        return BS_NO_ELEMENT;
    }
    for (size_t i = s->wordCount; i-- > 0;) {
        if (s->words[i] != 0) {
            unsigned bit = BS_WORD_BITS - 1;
            while ((s->words[i] & (BS_LOW_BIT << bit)) == 0) {
                --bit;
            }
            return i * BS_WORD_BITS + bit;
        }
    }
    return BS_NO_ELEMENT;
}

int bs_first(const bs_set *s, size_t *out){
    if (s == NULL || out == NULL) {
        return BS_ERR_NULL;
    }
    for (size_t i = 0; i < s->wordCount; ++i) {
        if (s->words[i] != 0) {
            unsigned bit = 0;
            while ((s->words[i] & (BS_LOW_BIT << bit)) == 0) {
                ++bit;
            }
            *out = i * BS_WORD_BITS + bit;
            return BS_OK;
        }
    }
    *out = BS_NO_ELEMENT;
    return BS_OK;
}

int bs_next(const bs_set *s, size_t value, size_t *out)
{
    unsigned bit;
    size_t word;

    if (s == NULL || out == NULL) {
        return BS_ERR_NULL;
    }
    if (value >= s->range) {

        *out = BS_NO_ELEMENT;
        return BS_OK;
    }

    word = value / BS_WORD_BITS;
    bit = (unsigned)(value % BS_WORD_BITS) + 1u;

    if (bit < BS_WORD_BITS) {
        bsw_t rest = s->words[word] & (~(bsw_t)0 << bit);
        if (rest != 0) {
            bit = 0;
            while ((rest & (BS_LOW_BIT << bit)) == 0) {
                ++bit;
            }
            *out = word * BS_WORD_BITS + bit;
            return BS_OK;
        }
    }

    for (size_t i = word + 1; i < s->wordCount; ++i) {
        if (s->words[i] != 0) {
            unsigned b = 0;
            while ((s->words[i] & (BS_LOW_BIT << b)) == 0) {
                ++b;
            }
            *out = i * BS_WORD_BITS + b;
            return BS_OK;
        }
    }

    *out = BS_NO_ELEMENT;
    return BS_OK;
}
