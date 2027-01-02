#include <math.h>

#include "ssl100.h"

int ssl100_is_speech(struct ssl100 *s, const float *frame)
{
	float energy = 0.0f;
	int i;

	for (i = 0; i < SSL100_FFT; i++)
		energy += frame[i] * frame[i];
	if (energy > s->energy_threshold) {
		if (s->state == SSL100_SPEECH) {
			s->silent_frames = 0;
			return 1;
		}
		if (s->state == SSL100_SILENCE) {
			s->speech_frames++;
			if (s->speech_frames >= s->to_speech) {
				s->state = SSL100_SPEECH;
				s->silent_frames = 0;
				return 1;
			}
		}
		return 0;
	}
	if (s->state == SSL100_SPEECH) {
		s->silent_frames++;
		if (s->silent_frames < s->to_silence)
			return 1;
		s->state = SSL100_SILENCE;
		s->speech_frames = 0;
	} else if (s->state == SSL100_SILENCE) {
		s->speech_frames = 0;
	}
	return 0;
}
