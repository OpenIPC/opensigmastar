#include <stdlib.h>
#include <string.h>

#include "mi_ipu.h"
#include "mi_sys.h"
#include "sstar_ovcls_api.h"
#include "ovcls_internal.h"

#define OVCLS_VERSION "ovcls#a02561"

struct model {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	MI_IPU_TensorVector_t out;
	char *path;
};

struct database {
	float *embed;
	int rows;
	int size;
	int count;
	char **label;
	int labels;
};

struct ovcls {
	struct model text;
	struct model image;
	struct vocab vocab;
	struct database images;
	struct database texts;
	void *tokens;
	MI_PHY tokens_phy;
	MI_U32 tokens_size;
};

static int dump;
static const char *dump_ini;

MI_S32 ALGO_OVCLS_SearchRoiByText(void *handle, const char *promopt_text, const OvclsAlgo_Input_t *img_input, int num,
				  OvclsOutputInfo_t *results) __asm__("_Z26ALGO_OVCLS_SearchRoiByTextPvPKcPK17OvclsAlgo_Input_tiP17OvclsOutputInfo_t");

static int model_size(struct model *m, const char *path, MI_U32 *size)
{
	MI_IPU_OfflineModelStaticInfo_t info = {0};

	free(m->path);
	m->path = strdup(path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, m->path, &info)) {
		ALGO_ERR(10, "get Model variable buffer size failed! modelpath:%s\n", m->path);
		return -1;
	}
	*size = info.u32VariableBufferSize;
	return 0;
}

static int model_open(struct model *m)
{
	MI_IPUChnAttr_t attr = {.u32OutputBufDepth = 1, .u32InputBufDepth = 0};
	int ret;

	if (MI_IPU_CreateCHN(&m->chn, &attr, NULL, m->path)) {
		ALGO_ERR(31, "create ipu channel failed! \n");
		MI_IPU_DestroyDevice();
		return 4;
	}
	ret = MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	if (ret) {
		ALGO_ERR(39, "fail to get network description %d\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return 4;
	}
	memset(&m->out, 0, sizeof(m->out));
	MI_IPU_GetOutputTensors(m->chn, &m->out);
	return 0;
}

static void model_close(struct model *m)
{
	MI_IPU_PutOutputTensors(m->chn, &m->out);
	MI_IPU_DestroyCHN(m->chn);
}

static float *model_embed(struct model *m, void *data, MI_PHY phy, int line)
{
	MI_IPU_TensorVector_t in = {0};
	float *embed;
	float *copy;
	int ret;

	in.u32TensorCount = m->desc.u32InputTensorCount;
	in.astArrayTensors[0].ptTensorData[0] = data;
	in.astArrayTensors[0].phyTensorAddr[0] = phy;
	ret = MI_IPU_Invoke(m->chn, &in, &m->out);
	if (ret) {
		ALGO_ERR(line, "MI_IPU_Invoke error, ret[0x%x]\n\n", ret);
		return NULL;
	}
	embed = m->out.astArrayTensors[0].ptTensorData[0];
	copy = malloc(EMBED_SIZE * sizeof(*copy));
	return memcpy(copy, embed, EMBED_SIZE * sizeof(*copy));
}

static float *image_embed(struct ovcls *ovcls, const OvclsAlgo_Input_t *image)
{
	MI_SYS_FlushInvCache(image->p_vir_addr, image->buf_size);
	return model_embed(&ovcls->image, image->p_vir_addr, image->phy_addr, 142);
}

static float *text_embed(struct ovcls *ovcls, const char *text)
{
	MI_S16 narrow[TEXT_TOKENS];
	int tokens[TEXT_TOKENS] = {0};
	int i;

	vocab_encode(&ovcls->vocab, text, tokens, TEXT_TOKENS);
	for (i = 0; i < TEXT_TOKENS; i++)
		narrow[i] = tokens[i];
	memcpy(ovcls->tokens, narrow, sizeof(narrow));
	MI_SYS_FlushInvCache(ovcls->tokens, sizeof(narrow));
	return model_embed(&ovcls->text, ovcls->tokens, ovcls->tokens_phy, 117);
}

static void image_dump(const OvclsAlgo_Input_t *image, int tell)
{
	char dir[256] = "";
	int ret;

	if (!dump)
		return;
	ret = algo_ini_get("SET_ENV", "SS_ALGO_I", dump_ini, dir, sizeof(dir));
	if (tell)
		printf("save data to %s\n", dir);
	if (!ret)
		algo_buffer_save(image->p_vir_addr, image->buf_size, dir, "algo");
}

static void labels_cut(struct database *db, int count)
{
	while (db->labels > count)
		free(db->label[--db->labels]);
}

static void labels_add(struct database *db, const char *text)
{
	db->label = realloc(db->label, (db->labels + 1) * sizeof(*db->label));
	db->label[db->labels++] = strdup(text);
}

static int labels_load(struct database *db, const char *path)
{
	FILE *fp = fopen(path, "r");
	char *line = NULL;
	size_t size = 0;
	ssize_t len;

	labels_cut(db, 0);
	if (!fp) {
		perror(path);
		return 11;
	}
	while ((len = getline(&line, &size, fp)) >= 0) {
		if (len && line[len - 1] == '\n')
			line[len - 1] = '\0';
		labels_add(db, line);
	}
	free(line);
	fclose(fp);
	printf("load %d label from %s\n", db->labels, path);
	return 0;
}

static void *file_load(const char *path, size_t *size)
{
	FILE *fp = fopen(path, "r");
	char *data;

	*size = 0;
	if (!fp) {
		fprintf(stderr, "Can not open %s\n", path);
		return NULL;
	}
	if (fseek(fp, 0, SEEK_END)) {
		fprintf(stderr, "Can not seek END\n");
		fclose(fp);
		return NULL;
	}
	*size = ftell(fp);
	rewind(fp);
	data = malloc(*size);
	if (fread(data, 1, *size, fp) != *size) {
		fprintf(stderr, "fread failed\n");
		*size = 0;
	}
	fclose(fp);
	return data;
}

static void database_load(struct database *db, const char *path)
{
	size_t size;
	void *data = file_load(path, &size);

	db->rows = size / (EMBED_SIZE * sizeof(float));
	printf("load %d items from %s\n", db->rows, path);
	free(db->embed);
	db->embed = db->rows ? malloc(db->rows * EMBED_SIZE * sizeof(float)) : NULL;
	if (db->rows)
		memcpy(db->embed, data, db->rows * EMBED_SIZE * sizeof(float));
	free(data);
}

static int database_open(struct database *db, const char *path, const char *label_path)
{
	int ret;

	database_load(db, path);
	ret = labels_load(db, label_path);
	while (db->labels < db->rows)
		labels_add(db, "");
	db->size = db->rows;
	db->count = db->rows;
	return ret;
}

static void database_clear(struct database *db, int num)
{
	free(db->embed);
	db->embed = num ? calloc(num, EMBED_SIZE * sizeof(float)) : NULL;
	db->rows = num;
	labels_cut(db, num);
	while (db->labels < num)
		labels_add(db, "");
	db->size = num;
	db->count = 0;
}

/* When the database is full the oldest entry makes room: the last keep rows move up */
static int database_add(struct database *db, float *embed, const char *label, int keep)
{
	int row = db->count;
	int i;

	if (!embed || db->size <= 0) {
		free(embed);
		return 5;
	}
	embed_normalize(embed);
	if (db->count >= db->size) {
		row = db->size - 1;
		for (i = 0; i < EMBED_SIZE && keep > 0; i++)
			memmove(&db->embed[i * db->rows], &db->embed[i * db->rows + db->rows - keep], keep * sizeof(float));
		if (db->labels) {
			free(db->label[0]);
			memmove(db->label, db->label + 1, (db->labels - 1) * sizeof(*db->label));
			db->label[db->labels - 1] = strdup(label);
		}
	} else {
		free(db->label[row]);
		db->label[row] = strdup(label);
		db->count++;
	}
	for (i = 0; i < EMBED_SIZE; i++)
		db->embed[i * db->rows + row] = embed[i];
	free(embed);
	return 0;
}

static int database_save(const struct database *db, const char *path, const char *label_path, const char *kind)
{
	FILE *fp = fopen(path, "wb");
	int i;

	if (fp) {
		fwrite(db->embed, sizeof(float), db->rows * EMBED_SIZE, fp);
		fclose(fp);
	}
	printf("save %s database to %s\n", kind, path);
	fp = fopen(label_path, "w");
	if (!fp) {
		perror(label_path);
		return 11;
	}
	for (i = 0; i < db->labels; i++)
		fprintf(fp, "%s\n", db->label[i]);
	fclose(fp);
	printf("save %s label to %s\n", kind, label_path);
	return 0;
}

static int database_search(const struct database *db, float *embed, OvclsOutputInfo_t *result)
{
	float *score;

	if (!embed || db->count <= 0) {
		free(embed);
		return 5;
	}
	score = malloc(db->rows * sizeof(*score));
	embed_normalize(embed);
	embed_match(db->embed, db->rows, embed, score);
	result->class_id = embed_best(score, db->count, &result->score);
	snprintf(result->string, sizeof(result->string), "%s", db->label[result->class_id]);
	free(score);
	free(embed);
	return 0;
}

MI_S32 ALGO_OVCLS_CreateHandle(void **handle)
{
	*handle = calloc(1, sizeof(struct ovcls));
	return 0;
}

MI_S32 ALGO_OVCLS_InitHandle(void *handle, OvclsInitInfo_t *init_info)
{
	MI_IPU_DevAttr_t dev = {0};
	struct ovcls *ovcls = handle;
	MI_U32 text_size = 0;
	MI_U32 image_size = 0;
	MI_PHY phy = 0;
	void *vir;
	int ret;

	printf("libsstar_clip.a release version: %s\n", OVCLS_VERSION);
	if (!init_info) {
		ALGO_ERR(150, "param invaild.\n\n");
		return 5;
	}
	if (!init_info->img_model_path[0]) {
		ALGO_ERR(172, "img model path invalid.\n\n");
		return 7;
	}
	if (!init_info->text_model_path[0]) {
		ALGO_ERR(178, "text model path invalid.\n\n");
		return 7;
	}
	if (!init_info->vocab_path[0]) {
		ALGO_ERR(184, "vocab path invalid.\n\n");
		return 7;
	}
	vocab_load(&ovcls->vocab, init_info->vocab_path);
	model_size(&ovcls->text, init_info->text_model_path, &text_size);
	model_size(&ovcls->image, init_info->img_model_path, &image_size);
	dev.u32MaxVariableBufSize = image_size < text_size ? text_size : image_size;
	ret = MI_IPU_CreateDevice(&dev, NULL, NULL, 0);
	if (ret) {
		fprintf(stderr, "MI_IPU_CreateDevice(%u) failed: %d\n", dev.u32MaxVariableBufSize, ret);
		return 4;
	}
	if (model_open(&ovcls->text)) {
		ALGO_ERR(210, "The txt model init failed!\n");
		return 5;
	}
	if (model_open(&ovcls->image)) {
		ALGO_ERR(218, "The img model init failed!\n");
		return 5;
	}
	if (ovcls->tokens_size)
		puts("text_input should refer to an uninitialized buffer !");
	if (MI_SYS_MMA_Alloc(0, NULL, TEXT_TOKENS * sizeof(MI_S16), &phy)) {
		puts("alloc src buff failed");
		return 4;
	}
	if (MI_SYS_Mmap(phy, TEXT_TOKENS * sizeof(MI_S16), &vir, 1)) {
		puts("mmap src buff failed");
		MI_SYS_MMA_Free(0, phy);
		return 4;
	}
	memset(vir, 0, TEXT_TOKENS * sizeof(MI_S16));
	ovcls->tokens = vir;
	ovcls->tokens_phy = phy;
	ovcls->tokens_size = TEXT_TOKENS * sizeof(MI_S16);

	dump = algo_env_int("ALGO_CLIP_DUMP");
	if (dump)
		puts("clip dump enable");
	setenv("ALGO_CLIP_DUMP_INI_PATH", "0", 0);
	dump_ini = getenv("ALGO_CLIP_DUMP_INI_PATH");
	if (dump_ini)
		printf("clip dump path %s\n", dump_ini);
	return 0;
}

MI_S32 ALGO_OVCLS_GetInputAttr(void *handle, OvclsInputAttr_t *input_attr)
{
	const MI_IPU_TensorDesc_t *in = &((struct ovcls *)handle)->image.desc.astMI_InputTensorDescs[0];

	input_attr->width = in->u32TensorShape[2];
	input_attr->height = in->u32TensorShape[1];
	input_attr->format = in->eElmFormat;
	return 0;
}

/* The threshold is checked but nothing uses it */
MI_S32 ALGO_OVCLS_SetThreshold(void *handle, MI_FLOAT threshold)
{
	return threshold < 0.0f ? -1 : 0;
}

MI_S32 ALGO_OVCLS_CreateImageDatabase(void *handle, int img_num, char *img_database_path, char *img_label_path)
{
	struct database *db = &((struct ovcls *)handle)->images;

	if (!img_database_path) {
		database_clear(db, img_num);
		return 0;
	}
	return database_open(db, img_database_path, img_label_path);
}

MI_S32 ALGO_OVCLS_CreateTextDatabase(void *handle, int text_num, char *text_database_path, char *text_label_path)
{
	struct ovcls *ovcls = handle;

	if (!text_database_path) {
		database_clear(&ovcls->texts, text_num);
		return 0;
	}
	return database_open(&ovcls->texts, text_database_path, text_label_path);
}

MI_S32 ALGO_OVCLS_AddImageToDatabase(void *handle, const OvclsAlgo_Input_t *img_input, const char *img_str)
{
	struct ovcls *ovcls = handle;

	return database_add(&ovcls->images, image_embed(ovcls, img_input), img_str, ovcls->images.size - 1);
}

MI_S32 ALGO_OVCLS_AddTextToDatabase(void *handle, const char *promopt_text, int language_type)
{
	struct ovcls *ovcls = handle;

	if (language_type)
		return 0;
	return database_add(&ovcls->texts, text_embed(ovcls, promopt_text), promopt_text, ovcls->texts.size - 1);
}

MI_S32 ALGO_OVCLS_SaveImageDatabase(void *handle, char *img_database_path, char *img_label_path)
{
	return database_save(&((struct ovcls *)handle)->images, img_database_path, img_label_path, "image");
}

MI_S32 ALGO_OVCLS_SaveTextDatabase(void *handle, char *text_database_path, char *text_label_path)
{
	return database_save(&((struct ovcls *)handle)->texts, text_database_path, text_label_path, "text");
}

MI_S32 ALGO_OVCLS_SearchTextByImage(void *handle, const OvclsAlgo_Input_t *img_input, int language_type, OvclsOutputInfo_t *results)
{
	struct ovcls *ovcls = handle;

	image_dump(img_input, 1);
	return database_search(&ovcls->texts, image_embed(ovcls, img_input), results);
}

MI_S32 ALGO_OVCLS_SearchImageByText(void *handle, const char *promopt_text, int language_type, OvclsOutputInfo_t *results)
{
	struct ovcls *ovcls = handle;

	return database_search(&ovcls->images, text_embed(ovcls, promopt_text), results);
}

/* Which of the pictures fits the text best */
MI_S32 ALGO_OVCLS_SearchRoiByText(void *handle, const char *promopt_text, const OvclsAlgo_Input_t *img_input, int num,
				  OvclsOutputInfo_t *results)
{
	struct ovcls *ovcls = handle;
	float *text = text_embed(ovcls, promopt_text);
	float *matrix = calloc(num, EMBED_SIZE * sizeof(*matrix));
	float *score = malloc(num * sizeof(*score));
	int i, k;

	if (!text || num <= 0)
		goto failed;
	embed_normalize(text);
	for (i = 0; i < num; i++) {
		float *image;
		float norm;

		image_dump(&img_input[i], 0);
		image = image_embed(ovcls, &img_input[i]);
		if (!image)
			goto failed;
		norm = embed_norm(image);
		for (k = 0; k < EMBED_SIZE; k++)
			matrix[k * num + i] = image[k] / norm;
		free(image);
	}
	embed_match(matrix, num, text, score);
	results->class_id = embed_best(score, num, &results->score);
	snprintf(results->string, sizeof(results->string), "%s", promopt_text);
	free(score);
	free(matrix);
	free(text);
	return 0;

failed:
	free(score);
	free(matrix);
	free(text);
	return 5;
}

MI_S32 ALGO_OVCLS_DeInitHandle(void *handle)
{
	struct ovcls *ovcls = handle;

	MI_SYS_FlushInvCache(ovcls->tokens, ovcls->tokens_size);
	MI_SYS_Munmap(ovcls->tokens, ovcls->tokens_size);
	MI_SYS_MMA_Free(0, ovcls->tokens_phy);
	model_close(&ovcls->image);
	model_close(&ovcls->text);
	MI_IPU_DestroyDevice();
	return 0;
}

MI_S32 ALGO_OVCLS_ReleaseHandle(void *handle)
{
	struct ovcls *ovcls = handle;

	if (!ovcls)
		return 0;
	labels_cut(&ovcls->images, 0);
	labels_cut(&ovcls->texts, 0);
	free(ovcls->images.label);
	free(ovcls->texts.label);
	free(ovcls->images.embed);
	free(ovcls->texts.embed);
	vocab_free(&ovcls->vocab);
	free(ovcls->text.path);
	free(ovcls->image.path);
	free(ovcls);
	return 0;
}
