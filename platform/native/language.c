// Which language a clip is in, asked of tinylid (part of tinyasr.lib).
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

#define RATE 16000
#define LISTEN (RATE * 20) // looks for speech in this much of the clip
#define SPEECH (RATE * 10) // and judges by this much of it

// From tinyasr's include/tinylid.h.
extern PippoLid *tinylid_load(const uint8_t *model, size_t len);
extern int32_t tinylid_set_vad(PippoLid *m, const uint8_t *vad, size_t len);
extern void tinylid_set_threads(PippoLid *m, uint32_t threads);
extern void tinylid_free(PippoLid *m);
extern uint32_t tinylid_num_languages(const PippoLid *m);
extern const char *tinylid_language(const PippoLid *m, uint32_t i);
extern int64_t tinylid_speech(const PippoLid *m, const float *audio, size_t n, float *out);
extern int32_t tinylid_predict_parallel(const PippoLid *m, const float *audio, size_t n, uint32_t rate,
                                        int32_t exact, float *probs);
extern int32_t tinylid_restrict(const PippoLid *m, const float *probs, const char *langs, float *out);

PippoLid *pippo_lid_load(const uint8_t *model, size_t len, const uint8_t *vad, size_t vad_len) {
    PippoLid *m = tinylid_load(model, len);
    if (m && tinylid_set_vad(m, vad, vad_len) != 0) {
        tinylid_free(m);
        return NULL;
    }
    if (m) tinylid_set_threads(m, 4);
    return m;
}

void pippo_lid_free(PippoLid *m) { tinylid_free(m); }

float pippo_lid_hear(const PippoLid *m, const char *langs, const float *audio, size_t n, float *out, size_t cap) {
    uint32_t count = tinylid_num_languages(m);
    if (n > LISTEN) n = LISTEN;
    float *speech = malloc((n ? n : 1) * sizeof(float));
    float *probs = malloc(count * sizeof(float));
    float seconds = 0.0f;
    for (size_t i = 0; i < cap; i++) out[i] = 0.0f;
    int64_t heard = speech && probs ? tinylid_speech(m, audio, n, speech) : 0;
    if (heard > SPEECH) heard = SPEECH;
    if (heard > 0 && tinylid_predict_parallel(m, speech, (size_t)heard, RATE, 0, probs) == 0 &&
        tinylid_restrict(m, probs, langs, probs) == 0) {
        seconds = (float)heard / RATE;
        size_t at = 0;
        for (const char *lang = langs; *lang && at < cap; at++) {
            size_t len = strcspn(lang, ",");
            for (uint32_t i = 0; i < count; i++) {
                const char *code = tinylid_language(m, i);
                // A language's variants count toward it.
                if (strncmp(code, lang, len) == 0 && (code[len] == 0 || code[len] == '-')) out[at] += probs[i];
            }
            lang += len;
            if (*lang == ',') lang++;
        }
    }
    free(speech);
    free(probs);
    return seconds;
}
