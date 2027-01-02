#ifndef SE_NNET_H
#define SE_NNET_H

enum se_activation {
	ACTIVATION_SIGMOID = 1,
	ACTIVATION_TANH,
	ACTIVATION_RELU,
};

struct se_dense {
	const float *bias;
	const float *weights;
	int inputs;
	int neurons;
	enum se_activation activation;
};

/* Bias: update, reset and output gate for the input, then the same three for the state */
struct se_gru {
	const float *bias;
	const float *weights;
	const float *recurrent;
	int inputs;
	int neurons;
	enum se_activation activation;
};

struct se_model {
	struct se_dense in;
	struct se_gru gru[3];
	struct se_dense out;
};

#pragma GCC visibility push(hidden)

extern const struct se_model se_model_8k;
extern const struct se_model se_model_16k;

#pragma GCC visibility pop

#endif
