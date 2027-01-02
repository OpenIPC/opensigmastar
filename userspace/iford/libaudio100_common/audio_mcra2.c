#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_mcra2.h"

#define MCRA2_ERR(...) (printf("[%s, %s] ", "ALGO_MSG_ERR", __func__), printf(__VA_ARGS__))

struct mcra2 *mcra2_init(const struct mcra2_config *config)
{
	struct mcra2 *m;
	float step;
	int low;
	int middle;
	int i;

	if (!config) {
		MCRA2_ERR("mcra2Init is NULL\n");
		return NULL;
	}
	m = malloc(sizeof(*m));
	m->bins = config->bins;
	m->frame = 1;
	m->ad = 0.95f;
	m->ap = 0.2f;
	m->beta = 0.8f;
	m->beta1 = 0.98f;
	m->gamma = 0.998f;
	m->alpha = 0.7f;
	step = (float)config->sample_rate / ((config->bins - 1) * 2);
	low = 1000 / step;
	middle = 3000 / step;
	m->delta = calloc(m->bins, sizeof(float));
	for (i = 0; i < m->bins; i++) {
		if (i <= low)
			m->delta[i] = 2.0f;
		else if (i < middle)
			m->delta[i] = 2.0f;
		else
			m->delta[i] = 5.0f;
	}
	m->spectrum = calloc(m->bins, sizeof(float));
	m->noise = calloc(m->bins, sizeof(float));
	m->pk = calloc(m->bins, sizeof(float));
	m->pxk = calloc(m->bins, sizeof(float));
	m->pxk_old = calloc(m->bins, sizeof(float));
	m->pnk = calloc(m->bins, sizeof(float));
	m->pnk_old = calloc(m->bins, sizeof(float));
	m->srk = calloc(m->bins, sizeof(float));
	m->ikl = calloc(m->bins, sizeof(float));
	m->adk = calloc(m->bins, sizeof(float));
	return m;
}

void mcra2_run(struct mcra2 *m, const float *spectrum)
{
	int i;

	if (!m) {
		MCRA2_ERR("Mcra handle is NULL\n");
		return;
	}
	if (m->frame == 1) {
		memcpy(m->noise, spectrum, m->bins * sizeof(float));
		memcpy(m->pxk, spectrum, m->bins * sizeof(float));
		memcpy(m->pxk_old, spectrum, m->bins * sizeof(float));
		memcpy(m->pnk, spectrum, m->bins * sizeof(float));
		memcpy(m->pnk_old, spectrum, m->bins * sizeof(float));
		m->frame++;
		return;
	}
	for (i = 0; i < m->bins; i++) {
		m->spectrum[i] = spectrum[i];
		m->pxk[i] = m->alpha * m->pxk_old[i] + (1 - m->alpha) * m->spectrum[i];
		if (m->pnk_old[i] < m->pxk[i])
			m->pnk[i] = m->gamma * m->pnk_old[i] +
				    (1 - m->gamma) / (1 - m->beta) * (m->pxk[i] - m->beta * m->pxk_old[i]);
		else
			m->pnk[i] = m->pxk[i];
		m->pxk_old[i] = m->pxk[i];
		m->pnk_old[i] = m->pnk[i];
		m->srk[i] = m->pxk[i] / m->pnk[i];
		if (m->srk[i] > m->delta[i])
			m->ikl[i] = 1.0f;
		else
			m->ikl[i] = 0.0f;
		m->pk[i] = m->ap * m->pk[i] + (1 - m->ap) * m->ikl[i];
		m->adk[i] = m->ad + (1 - m->ad) * m->pk[i];
		m->noise[i] = m->adk[i] * m->noise[i] + (1 - m->adk[i]) * m->pxk[i];
	}
}

void mcra2_free(struct mcra2 *m)
{
	if (!m) {
		MCRA2_ERR("Mcra handle is NULL\n");
		return;
	}
	free(m->delta);
	free(m->spectrum);
	free(m->noise);
	free(m->pk);
	free(m->pxk);
	free(m->pxk_old);
	free(m->pnk);
	free(m->pnk_old);
	free(m->srk);
	free(m->ikl);
	free(m->adk);
	free(m);
}
