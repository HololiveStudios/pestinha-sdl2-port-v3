#include "neuro.h"
#include "network_data.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NS  (PESTINHA_CHANNELS * 6)
#define NL  (PESTINHA_NEURONS - NS)
#define NPOOLS (PESTINHA_CHANNELS + PESTINHA_INTERNEURONS + PESTINHA_MOTORS)
#define PLASTIC_POSTS 4
#define LEARN_MIN  (-0.05)
#define LEARN_MAX  ( 0.08)

struct Brain {
    unsigned int rng;
    int starts[NPOOLS];
    int sizes[NPOOLS];
    int kind[NPOOLS];
    const char *names[NPOOLS];

    float w[PESTINHA_NEURONS * NL];
    int plastic_slot[NL];
    int plastic_offset[NL];
    int plastic_pool[PLASTIC_POSTS];

    double v[NL];
    double adapt[NL];
    double adapt_b[NL];
    double adapt_decay[NL];
    double decay[NL];
    int refractory[NL];

    uint8_t spike[PESTINHA_NEURONS];
    double pre_gain[PESTINHA_NEURONS];

    double sensory_rate[NS];
    double sensory_d[NS];
    double sensory_rec[NS];
    double efficacy[NS];
    double probability[NS];

    double levels[PESTINHA_CHANNELS];
    double eligibility[PESTINHA_CHANNELS];

    double learned[PESTINHA_CHANNELS][PLASTIC_POSTS];
    float plastic_mask[PESTINHA_CHANNELS][PLASTIC_POSTS][72];

    double pool_counts[NPOOLS];
    double pool_rates[NPOOLS];

    double time_ms;
};

static const char *plastic_targets[PLASTIC_POSTS] = {"PLAYFUL", "CALM", "FRUSTRATION", "GLOOM"};

static unsigned int rand_u(unsigned int *s) {
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

static double urand(Brain *b) {
    return ((rand_u(&b->rng) >> 8) + 1.0) / 16777217.0;
}

static double uniform(unsigned int *state) {
    return ((rand_u(state) >> 8) + 1.0) / 16777217.0;
}

static double normal_state(unsigned int *state) {
    double u = uniform(state), v = uniform(state);
    return sqrt(-2.0 * log(u)) * cos(6.283185307179586 * v);
}

int brain_channel_index(const char *n) {
    int i;
    for (i = 0; i < PESTINHA_CHANNELS; ++i)
        if (!strcmp(n, SENS[i].name)) return i;
    return -1;
}

int brain_motor_index(const char *n) {
    int i;
    for (i = 0; i < PESTINHA_MOTORS; ++i)
        if (!strcmp(n, MOTOR[i].name)) return i;
    return -1;
}

static int find_pool(const Brain *b, const char *n) {
    int i;
    for (i = 0; i < NPOOLS; ++i)
        if (!strcmp(n, b->names[i])) return i;
    return -1;
}

const char *brain_channel_name(int i) { return (i >= 0 && i < PESTINHA_CHANNELS) ? SENS[i].name : ""; }
const char *brain_motor_name(int i) { return (i >= 0 && i < PESTINHA_MOTORS) ? MOTOR[i].name : ""; }
const char *brain_interneuron_name(int i) { return (i >= 0 && i < PESTINHA_INTERNEURONS) ? INTER[i].name : ""; }

static void connect_pools(Brain *b, const char *pre, const char *post, double weight, double density) {
    int a = find_pool(b, pre), z = find_pool(b, post), i, j;
    if (a < 0 || z < 0) return;
    for (i = 0; i < b->sizes[a]; ++i) {
        int pre_idx = b->starts[a] + i;
        for (j = 0; j < b->sizes[z]; ++j) {
            int post_idx = b->starts[z] + j;
            if (post_idx >= NS && urand(b) < density) {
                int col = post_idx - NS;
                b->w[pre_idx * NL + col] = (float)weight;
            }
        }
    }
}

Brain *brain_create(unsigned int seed, const char *temperament) {
    Brain *b = calloc(1, sizeof(*b));
    unsigned int plastic_rng_state;
    int i, j, cursor = 0;
    double mean = exp(0.25 * 0.25 / 2.0);
    (void)temperament;
    if (!b) return NULL;
    b->rng = seed ? seed : 7u;
    plastic_rng_state = (seed ? seed : 7u) + 1u;

    for (i = 0; i < PESTINHA_CHANNELS; ++i) {
        int n = SENS[i].n;
        b->starts[i] = cursor;
        b->sizes[i]  = n;
        b->kind[i]   = 0;
        b->names[i]  = SENS[i].name;
        cursor += n;
        for (j = 0; j < n; ++j) {
            int q = b->starts[i] + j;
            b->sensory_rate[q] = SENS[i].rate;
            b->sensory_d[q]    = SENS[i].d;
            b->sensory_rec[q]  = 0.001 / SENS[i].tau_rec;
            b->efficacy[q]     = 1.0;
        }
    }

    for (i = 0; i < PESTINHA_INTERNEURONS; ++i) {
        int p = PESTINHA_CHANNELS + i;
        b->starts[p] = cursor;
        b->sizes[p]  = INTER[i].n;
        b->kind[p]   = !strcmp(INTER[i].kind, "inh") ? 2 : 1;
        b->names[p]  = INTER[i].name;
        cursor += b->sizes[p];
        for (j = 0; j < b->sizes[p]; ++j) {
            int q = b->starts[p] + j - NS;
            b->adapt_b[q]     = INTER[i].b;
            b->adapt_decay[q] = exp(-0.001 / INTER[i].bt);
            b->decay[q]       = exp(-1.0 / INTER[i].tau);
        }
    }

    for (i = 0; i < PESTINHA_MOTORS; ++i) {
        int p = PESTINHA_CHANNELS + PESTINHA_INTERNEURONS + i;
        b->starts[p] = cursor;
        b->sizes[p]  = MOTOR[i].n;
        b->kind[p]   = 3;
        b->names[p]  = MOTOR[i].name;
        cursor += b->sizes[p];
        for (j = 0; j < b->sizes[p]; ++j) {
            int q = b->starts[p] + j - NS;
            b->adapt_b[q]     = MOTOR[i].b;
            b->adapt_decay[q] = exp(-0.001 / MOTOR[i].bt);
            b->decay[q]       = exp(-1.0 / MOTOR[i].tau);
        }
    }

    if (cursor != PESTINHA_NEURONS) { free(b); return NULL; }

    for (i = 0; i < PESTINHA_NEURONS; ++i)
        b->pre_gain[i] = 1.0;

    for (i = 0; i < (int)(sizeof(CONNS) / sizeof(CONNS[0])); ++i) {
        connect_pools(b, CONNS[i].pre, CONNS[i].post, CONNS[i].weight, CONNS[i].density);
    }

    for (i = 0; i < NL; ++i) {
        b->plastic_slot[i]   = -1;
        b->plastic_offset[i] = 0;
    }
    for (j = 0; j < PLASTIC_POSTS; ++j) {
        int pool = find_pool(b, plastic_targets[j]);
        int k;
        b->plastic_pool[j] = pool;
        if (pool >= 0) {
            for (k = 0; k < b->sizes[pool]; ++k) {
                int q = b->starts[pool] + k - NS;
                if (q >= 0 && q < NL) {
                    b->plastic_slot[q]   = j;
                    b->plastic_offset[q] = k;
                }
            }
        }
    }

    for (i = 0; i < PESTINHA_CHANNELS; ++i)
        for (j = 0; j < PLASTIC_POSTS; ++j)
            for (int k = 0; k < 72; ++k)
                b->plastic_mask[i][j][k] = (uniform(&plastic_rng_state) < 0.5)
                    ? (float)(exp(0.25 * normal_state(&plastic_rng_state)) / mean) : 0.0f;

    return b;
}

void brain_destroy(Brain *b) { free(b); }

void brain_stimulate(Brain *b, const double values[PESTINHA_CHANNELS]) {
    int c, j;
    if (!b) return;
    memset(b->probability, 0, sizeof(b->probability));
    for (c = 0; c < PESTINHA_CHANNELS; ++c) {
        double x = fmax(0.0, fmin(1.0, values[c]));
        b->levels[c] = x;
        for (j = 0; j < b->sizes[c]; ++j) {
            int n = b->starts[c] + j;
            b->probability[n] = b->sensory_rate[n] * x * 0.001;
        }
    }
}

static void substep(Brain *b) {
    int i, j;
    double drive[NL];
    memset(drive, 0, sizeof(drive));

    for (i = 0; i < NS; ++i) {
        if (b->probability[i] > 0 && urand(b) < b->probability[i]) {
            b->spike[i] = 1;
            b->efficacy[i] = fmax(0.0, b->efficacy[i] - b->sensory_d[i]);
        } else {
            b->spike[i] = 0;
            b->efficacy[i] = fmin(1.0, b->efficacy[i] + b->sensory_rec[i]);
        }
    }

    for (i = 0; i < PESTINHA_NEURONS; ++i) {
        if (b->spike[i]) {
            double gain = b->pre_gain[i];
            for (j = 0; j < NL; ++j) {
                float weight = b->w[i * NL + j];
                if (weight != 0.0f)
                    drive[j] += weight * gain;
            }
        }
    }

    for (j = 0; j < NL; ++j) {
        int n_idx = NS + j;
        if (b->refractory[j] > 0) {
            b->refractory[j]--;
            b->spike[n_idx] = 0;
        } else {
            b->v[j] = b->v[j] * b->decay[j] + drive[j] - b->adapt[j];
            if (b->v[j] >= 1.0) {
                b->spike[n_idx] = 1;
                b->v[j] = 0.0;
                b->adapt[j] += b->adapt_b[j];
                b->refractory[j] = 3;
            } else {
                b->spike[n_idx] = 0;
            }
        }
        b->adapt[j] *= b->adapt_decay[j];
    }

    for (i = 0; i < NPOOLS; ++i) {
        int start = b->starts[i];
        int sz = b->sizes[i];
        for (j = 0; j < sz; ++j) {
            if (b->spike[start + j])
                b->pool_counts[i] += 1.0;
        }
    }
}

void brain_step(Brain *b, double milliseconds) {
    int n, i;
    if (!b) return;
    n = (int)fmax(1.0, fmin(400.0, round(milliseconds)));
    for (i = 0; i < n; ++i) substep(b);
    for (i = 0; i < NPOOLS; ++i) {
        double r = b->pool_counts[i] / (n * 0.001 * b->sizes[i]);
        double alpha = 1.0 - exp(-(n * 0.001) / 0.5);
        b->pool_rates[i] += alpha * (r - b->pool_rates[i]);
        b->pool_counts[i] = 0.0;
    }
    b->time_ms += n;
}

double brain_motor(const Brain *b, int i) {
    return (b && i >= 0 && i < PESTINHA_MOTORS) ? b->pool_rates[PESTINHA_CHANNELS + PESTINHA_INTERNEURONS + i] : 0.0;
}

double brain_interneuron(const Brain *b, int i) {
    return (b && i >= 0 && i < PESTINHA_INTERNEURONS) ? b->pool_rates[PESTINHA_CHANNELS + i] : 0.0;
}

double brain_efficacy(const Brain *b, int c) {
    int j;
    double sum = 0.0;
    if (!b || c < 0 || c >= PESTINHA_CHANNELS) return 0.0;
    for (j = 0; j < b->sizes[c]; ++j) sum += b->efficacy[b->starts[c] + j];
    return sum / b->sizes[c];
}

void brain_learn(Brain *b, double reward, double seconds, double rate) {
    int i, j;
    if (!b) return;
    for (i = 0; i < PESTINHA_CHANNELS; ++i) {
        for (j = 0; j < PLASTIC_POSTS; ++j) {
            b->learned[i][j] = fmax(LEARN_MIN, fmin(LEARN_MAX, b->learned[i][j] + reward * seconds * rate));
        }
    }
}

void brain_reset_habituation(Brain *b) {
    int i;
    if (!b) return;
    for (i = 0; i < NS; ++i) b->efficacy[i] = b->pre_gain[i] = 1.0;
}

void brain_save(const Brain *b, const char *path) {
    FILE *f;
    int i, j;
    if (!b || !path || (f = fopen(path, "w")) == NULL) return;
    fprintf(f, "PESTINHA_BRAIN 1 %u\n", b->rng);
    for (i = 0; i < NS; ++i) fprintf(f, "%.9g%c", b->efficacy[i], (i + 1) % 12 ? ' ' : '\n');
    for (i = 0; i < PESTINHA_CHANNELS; ++i)
        for (j = 0; j < PLASTIC_POSTS; ++j)
            fprintf(f, "%.9g%c", b->learned[i][j], j + 1 == PLASTIC_POSTS ? '\n' : ' ');
    fclose(f);
}

int brain_load(Brain *b, const char *path) {
    FILE *f;
    char tag[32];
    int ver, i, j;
    unsigned int rng;
    double eff[NS], learn[PESTINHA_CHANNELS][PLASTIC_POSTS];
    if (!b || !path || (f = fopen(path, "r")) == NULL) return 0;
    if (fscanf(f, "%31s %d %u", tag, &ver, &rng) != 3 || strcmp(tag, "PESTINHA_BRAIN") || ver != 1) {
        fclose(f); return 0;
    }
    for (i = 0; i < NS; ++i)
        if (fscanf(f, "%lf", &eff[i]) != 1) { fclose(f); return 0; }
    for (i = 0; i < PESTINHA_CHANNELS; ++i)
        for (j = 0; j < PLASTIC_POSTS; ++j)
            if (fscanf(f, "%lf", &learn[i][j]) != 1) { fclose(f); return 0; }
    fclose(f);
    memcpy(b->efficacy, eff, sizeof(eff));
    memcpy(b->learned, learn, sizeof(learn));
    b->rng = rng;
    for (i = 0; i < NS; ++i) b->pre_gain[i] = b->efficacy[i];
    return 1;
}
