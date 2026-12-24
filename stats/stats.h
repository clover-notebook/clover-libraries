#ifndef CLOVER_STATS_H
#define CLOVER_STATS_H
/* Streaming descriptive statistics. Start with Stats s = {0}.
   On Linux, link the math library with -lm. */
#include <math.h>
#include <stddef.h>

#if defined(__cplusplus) || (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L)
#define CLOVER_STATS static inline
#elif defined(__GNUC__)
#define CLOVER_STATS static __inline__
#elif defined(_MSC_VER)
#define CLOVER_STATS static __inline
#else
#define CLOVER_STATS static
#endif
/* C89 has no NAN. */
#ifdef NAN
#define CLOVER_STATS_NAN ((double)NAN)
#else
#define CLOVER_STATS_NAN (HUGE_VAL - HUGE_VAL)
#endif

typedef struct Stats {
    size_t count;
    double mean, m2, min, max;
} Stats;

CLOVER_STATS void stats_push(Stats *s, double value) {
    double delta = value - s->mean;
    if (!s->count || value < s->min) s->min = value;
    if (!s->count || value > s->max) s->max = value;
    s->count++;
    s->mean += delta / (double)s->count;
    s->m2 += delta * (value - s->mean);
}

CLOVER_STATS double stats_mean(const Stats *s) {
    return s->count ? s->mean : CLOVER_STATS_NAN;
}

CLOVER_STATS double stats_variance(const Stats *s) {
    return s->count ? s->m2 / (double)s->count : CLOVER_STATS_NAN;
}

CLOVER_STATS double stats_stddev(const Stats *s) {
    return sqrt(stats_variance(s));
}
#undef CLOVER_STATS
#endif
