#include <math.h>

#include <algorithm>
#include <iostream>

#include "kws_internal.h"

typedef std::vector<std::vector<float>> matrix;

/* Offset between two inferences, in output frames */
#define KWS_STEP 32
/* A chunk after a reset needs more features than this */
#define KWS_FEATURES_MIN 59
#define KWS_BLANK_MAX 0.98

static void kws_log_softmax(const float *in, matrix &probs)
{
	std::vector<float> max(KWS_PROBS, 0);
	matrix value(KWS_PROBS, std::vector<float>(KWS_UNITS, 0));
	int n = 0;
	int i;
	int j;

	for (i = 0; i < KWS_PROBS; i++) {
		for (j = 0; j < KWS_UNITS; j++) {
			value[i][j] = in[n++];
			max[i] = max[i] < value[i][j] ? value[i][j] : max[i];
		}
	}

	std::vector<float> sum(KWS_PROBS, 0);
	matrix power(KWS_PROBS, std::vector<float>(KWS_UNITS, 0));

	for (i = 0; i < KWS_PROBS; i++) {
		for (j = 0; j < KWS_UNITS; j++) {
			value[i][j] -= max[i];
			power[i][j] = expf(value[i][j]);
			sum[i] += power[i][j];
		}
		sum[i] = logf(sum[i]);
	}
	for (i = 0; i < KWS_PROBS; i++)
		for (j = 0; j < KWS_UNITS; j++)
			probs[i][j] = value[i][j] - sum[i];
}

static void kws_extract_features(struct kws *k)
{
	matrix features;
	std::vector<float> wave;
	int frames;
	int used;
	int i;

	wave.insert(wave.end(), k->left.begin(), k->left.end());
	wave.insert(wave.end(), k->pcm.begin(), k->pcm.begin() + k->samples);
	frames = k->fbank->Compute(k->fft, wave, &features);
	used = k->speech ? frames : frames - 1;
	for (i = 0; i < used; i++)
		k->features.push(features[i]);
	k->left.resize(wave.size() - frames * KWS_SHIFT);
	std::copy(wave.begin() + frames * KWS_SHIFT, wave.end(), k->left.begin());
	k->samples = 0;
}

static void kws_find_keyword(struct kws *k)
{
	std::string text;
	float score_max = -100;
	int result = -1;
	int keyword = -1;
	int i;
	int j;

	k->decoder->Rescoring();
	if (k->decoder->DecodedSomething())
		text += k->decoder->result()[0].sentence;

	const std::vector<wenet::DecodeResult> &results = k->decoder->result();

	for (i = 0; i < (int)results.size(); i++) {
		for (j = 0; j < (int)k->keywords.size(); j++) {
			if (results[i].sentence == k->keywords[j] && results[i].score > k->threshold[j] &&
			    results[i].score > score_max) {
				score_max = results[i].score;
				result = i;
				keyword = j;
			}
		}
	}
	if (result != -1 && keyword != -1) {
		int time = k->frame_index * KWS_FRAME / k->sample_rate;

		k->keyword = keyword;
		LOG(INFO) << "Timestamps: " << time << " Result: " << results[result].sentence
			  << " Score: " << results[result].score << " Index: " << k->keyword << std::endl;
		k->skip_count = k->skip_frames;
	}
}

static bool kws_infer(struct kws *k, const matrix &features)
{
	float chunk[KWS_CHUNK * KWS_MELS] = { 0 };
	void *out = NULL;
	int out_size = -1;
	int n = 0;
	int i;
	int j;

	if (k->decode_index == 1) {
		k->decoder->Reset();
		k->offset[0] = 0;
	}
	for (i = 0; i < KWS_CHUNK; i++)
		for (j = 0; j < KWS_MELS; j++)
			chunk[n++] = features[i][j];
	if (kws_ipu_run(k->ipu, chunk, k->offset, &out, &out_size))
		return false;
	k->offset[0] += KWS_STEP;

	matrix probs(KWS_PROBS, std::vector<float>(KWS_UNITS, 0));
	matrix spoken;

	kws_log_softmax((const float *)out, probs);
	for (i = 0; i < (int)probs.size(); i++) {
		if (expf(probs[i][0]) < KWS_BLANK_MAX)
			spoken.push_back(probs[i]);
	}
	k->decoder->WfstDecode(spoken);
	if (k->last && k->decode_index <= 2) {
		KWS_DEBUG(387, "final rescoring\n");
		kws_find_keyword(k);
	}
	k->decode_index++;
	return true;
}

static void kws_restart(struct kws *k)
{
	k->last = 0;
	k->decode_index = 1;
	k->cached.clear();
	k->silent_frames = 0;
}

void kws_process_frame(struct kws *k)
{
	matrix chunk;
	int missing;
	int i;

	k->wanted = k->decode_index == 1 ? KWS_CHUNK : KWS_CHUNK - KWS_CACHED;
	kws_extract_features(k);
	if (k->skip_count) {
		k->skip_count--;
		return;
	}
	if (k->decode_index == 5) {
		KWS_DEBUG(186, "force to quit decode\n");
		kws_restart(k);
		return;
	}
	if (k->features.size() < (size_t)k->wanted && k->silent_frames <= k->break_frames)
		return;
	KWS_DEBUG(198, "feature_queue size: %d, silence_count: %d\n", (int)k->features.size(), k->silent_frames);
	if (k->decode_index == 1 && k->features.size() < KWS_FEATURES_MIN) {
		k->silent_frames = 0;
		return;
	}

	for (i = 0; i < (int)k->cached.size(); i++)
		chunk.push_back(k->cached[i]);
	while (chunk.size() < KWS_CHUNK && !k->features.empty()) {
		chunk.push_back(k->features.front());
		k->features.pop();
	}
	if (chunk.size() < KWS_CHUNK) {
		std::vector<float> silence(KWS_MELS, 0);

		missing = KWS_CHUNK - chunk.size();
		for (i = 0; i < missing; i++)
			chunk.push_back(silence);
	}

	if (k->silent_frames > k->break_frames) {
		if (k->decode_index != 1)
			KWS_DEBUG(230, "case 1 inference state, frame_index is %d, decode_index is %d, VAD flag is %d, "
				  "silence count is %d\n", (int)k->frame_index, k->decode_index, k->speech, k->silent_frames);
		else
			KWS_DEBUG(241, "case 2 inference state, frame_index is %d, decode_index is %d, VAD flag is %d, "
				  "silence count is %d\n", (int)k->frame_index, k->decode_index, k->speech, k->silent_frames);
		k->last = 1;
		kws_infer(k, chunk);
		kws_restart(k);
		return;
	}
	KWS_DEBUG(253, "case 3 inference state, frame_index is %d, decode_index is %d, VAD flag is %d, "
		  "silence count is %d\n", (int)k->frame_index, k->decode_index, k->speech, k->silent_frames);
	if (!kws_infer(k, chunk)) {
		kws_restart(k);
		return;
	}
	k->cached.resize(KWS_CACHED);
	for (i = 0; i < KWS_CACHED; i++)
		k->cached[i] = chunk[chunk.size() - KWS_CACHED + i];
}
