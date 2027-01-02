#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "det_internal.h"

#define MODEL_START  "SGSI"

/* Label of the model and label for the caller; those below 0 are for strict mode only */
static const signed char map_pd[][2] = {{1, -1}, {2, -2}};
static const signed char map_pcn[][2] = {{6, -6}};
static const signed char map_pcnhf[][2] = {{6, -6}, {7, -7}};
static const signed char map_pcncd[][2] = {{8, -8}, {9, -9}};
static const signed char map_pcd[][2] = {{1, -1}, {2, -2}, {3, -3}, {4, -4}, {5, -5}, {6, 1}, {7, 2}, {8, -8}, {9, -9}};

static const signed char part_pd[] = {1, 2};
static const signed char part_pcn[] = {-6};
static const signed char part_pcnhf[] = {-6, -7};
static const signed char part_pcncd[] = {-8, -9};

/* The first entry with a matching name of either kind counts */
static const struct {
	const char *model;
	const char *lib;
	const signed char (*map)[2];
	int labels;
	const signed char *part;
	int parts;
} kinds[] = {
	{"syphf", "sypd", map_pd, 2, part_pd, 2},
	{"sypcnh", "sypcn", map_pcn, 1, part_pcn, 1},
	{"sypcnf", NULL, map_pcn, 1, part_pcn, 1},
	{"sypcnhf", NULL, map_pcnhf, 2, part_pcnhf, 2},
	{"sypcncdhf", "sypcncd", map_pcncd, 2, part_pcncd, 2},
	{NULL, "sypcd", map_pcd, 9, part_pcncd, 2},
};

/* Without a start the whole file is the model; a file that was cut off ends with an error */
static MI_S32 model_read(void *buf, int offset, int size, char *model)
{
	struct det_model *m = (struct det_model *)model;
	char *data = m->data ? m->data : m->file;
	size_t left = m->file + m->file_size - data;

	if (offset < 0 || size < 0 || (size_t)offset > left || (size_t)size > left - offset) {
		ALGO_ERR(588, "model %s is too short\n", m->path);
		return -1;
	}
	memcpy(buf, data + offset, size);
	return 0;
}

static void entry_add(struct det_model *m, const char *text, size_t key, size_t key_end, size_t value, size_t value_end)
{
	struct det_entry *e;
	size_t n;

	m->entry = realloc(m->entry, (m->entries + 1) * sizeof(*e));
	e = &m->entry[m->entries++];
	memset(e, 0, sizeof(*e));
	n = key_end - key;
	memcpy(e->key, text + key, n < DET_TEXT ? n : DET_TEXT - 1);
	n = value_end - value;
	memcpy(e->value, text + value, n < DET_TEXT ? n : DET_TEXT - 1);
}

/* Reads the entries up to the start of the model, a zero or the end; data is set when the start was found */
static void entries_read(struct det_model *m, char *text, unsigned long long size, char **data)
{
	size_t key = 0, key_end = 0, value = 0;
	size_t i;

	m->entries = 0;
	for (i = 0; i < size; i++) {
		int start = !strncmp(text + i, MODEL_START, 4);
		char c = text[i];

		if (c == ':') {
			key_end = i;
			value = i + 1;
		}
		if (!start && c && c != ';' && c != '\n')
			continue;
		if (value < i && key < key_end)
			entry_add(m, text, key, key_end, value, i);
		if (start)
			*data = text + i;
		if (start || !c)
			return;
		key = i + 1;
	}
}

static void file_unmap(struct det_model *m)
{
	munmap(m->file, m->file_size);
	m->file = NULL;
	m->data = NULL;
	m->file_size = 0;
}

static int file_map(struct det_model *m, const char *path)
{
	struct stat st = {0};
	int fd;

	m->file = NULL;
	m->data = NULL;
	m->file_size = 0;
	fd = open(path, O_RDONLY);
	if (fd < 0) {
		perror("open error");
		ALGO_ERR(512, "fail to open model %s\n", path);
		return -1;
	}
	if (fstat(fd, &st) < 0) {
		perror("fstat error");
		ALGO_ERR(519, "fail to get stat of %s\n", path);
		close(fd);
		return -1;
	}
	m->file_size = st.st_size;
	m->file = mmap(NULL, m->file_size, PROT_READ, MAP_SHARED, fd, 0);
	if (m->file == MAP_FAILED) {
		perror("failed to do mmap");
		m->file = NULL;
		m->file_size = 0;
		close(fd);
		return -1;
	}
	if (st.st_size < 4) {
		ALGO_ERR(544, "model file size should not be smaller than start pattern!\n");
		file_unmap(m);
		close(fd);
		return -1;
	}
	entries_read(m, m->file, st.st_size - 4, &m->data);
	close(fd);
	return 0;
}

static int file_mapped(const struct det_model *m)
{
	return m->file && m->data && m->file_size;
}

int det_model_size(struct det_model *m, const char *path, MI_U32 *size)
{
	MI_IPU_OfflineModelStaticInfo_t info;

	strcpy(m->path, path);
	if (!file_mapped(m) && file_map(m, path)) {
		ALGO_ERR(588, "failed to get_model_ptr: %s\n", path);
		return 4;
	}
	if (MI_IPU_GetOfflineModeStaticInfo(model_read, (char *)m, &info)) {
		ALGO_ERR(597, "get Model variable buffer size failed! model path:%s\n", m->path);
		return 4;
	}
	*size = info.u32VariableBufferSize;
	return 0;
}

static const char *entry_get(const struct det_model *m, const char *key)
{
	int i;

	for (i = m->entries - 1; i >= 0; i--) {
		if (!strcmp(m->entry[i].key, key))
			return m->entry[i].value;
	}
	return "";
}

static int kind_get(const struct det_model *m)
{
	const char *model = entry_get(m, "model_out");
	const char *lib = entry_get(m, "lib_out");
	unsigned int i;

	if (!model[0] || !lib[0])
		return -1;
	for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
		if ((kinds[i].model && !strcmp(model, kinds[i].model)) || (kinds[i].lib && !strcmp(lib, kinds[i].lib)))
			return i;
	}
	return -1;
}

static void labels_set(struct det_model *m)
{
	int kind = kind_get(m);

	if (!entry_get(m, "model_out")[0] || !entry_get(m, "lib_out")[0])
		return;
	m->label_map = kind < 0 ? NULL : kinds[kind].map;
	m->labels = kind < 0 ? 0 : kinds[kind].labels;
}

void det_model_parts(struct det_model *m, struct det_strict *strict)
{
	int kind = kind_get(m);

	if (kind < 0)
		return;
	strict->part = kinds[kind].part;
	strict->parts = kinds[kind].parts;
	strict->label = 0;
}

static int tensors_get(struct det_model *m)
{
	int ret = MI_IPU_GetOutputTensors(m->chn, &m->out);

	if (ret) {
		ALGO_ERR(39, "fail to get output tensors %d\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return 4;
	}
	return 0;
}

/* Without the start of the model in the file the driver is given its path */
static int path_open(struct det_model *m, MI_IPUChnAttr_t *attr)
{
	int ret;

	if (MI_IPU_CreateCHN(&m->chn, attr, NULL, m->path)) {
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
	return tensors_get(m);
}

int det_model_open(struct det_model *m)
{
	MI_IPUChnAttr_t attr = {.u32InputBufDepth = 0, .u32OutputBufDepth = 1};
	int ret;

	if (!file_mapped(m)) {
		if (!m->path[0]) {
			ALGO_ERR(658, "please call cal_variable_size before call model_init!\n");
			return 4;
		}
		return path_open(m, &attr);
	}
	ret = MI_IPU_CreateCHN(&m->chn, &attr, model_read, (char *)m);
	if (ret) {
		ALGO_ERR(670, "create ipu channel failed! (error code = %x)\n", ret);
		MI_IPU_DestroyDevice();
		file_unmap(m);
		return 4;
	}
	ret = MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	if (ret) {
		ALGO_ERR(684, "fail to get network description %d\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		file_unmap(m);
		return 4;
	}
	if (m->desc.u32OutputTensorCount) {
		struct det_model named = {0};
		char *data;

		entries_read(&named, m->desc.astMI_OutputTensorDescs[0].name, MAX_TENSOR_NAME_LEN, &data);
		if (named.entries) {
			free(m->entry);
			m->entry = named.entry;
			m->entries = named.entries;
		}
	}
	memset(&m->out, 0, sizeof(m->out));
	file_unmap(m);
	labels_set(m);
	return tensors_get(m);
}

void det_model_close(struct det_model *m)
{
	MI_IPU_PutOutputTensors(m->chn, &m->out);
	MI_IPU_DestroyCHN(m->chn);
}

void det_model_free(struct det_model *m)
{
	free(m->entry);
	free(m->found.box);
}

static float limit(float v, float max)
{
	if (v <= 0.0f)
		v = 0.0f;
	return max < v ? max : v;
}

/* Finds the boxes, in the size of the picture */
int det_model_run(struct det_model *m, MI_IPU_TensorVector_t *in, MI_U32 width, MI_U32 height)
{
	const MI_U32 *shape = m->desc.astMI_InputTensorDescs[0].u32TensorShape;
	float w = width, h = height;
	struct det_box *b;
	int ret, i;

	in->u32TensorCount = m->desc.u32InputTensorCount;
	ret = MI_IPU_Invoke(m->chn, in, &m->out);
	if (ret) {
		ALGO_ERR(354, "MI_IPU_Invoke error, ret[0x%x]\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		return ret;
	}
	if (m->desc.u32OutputTensorCount == 1) {
		ALGO_ERR(337, "not realized\n");
		ALGO_ERR(371, "model one_output post process wrong\n");
		return 4;
	}
	ret = det_decode(m);
	if (ret) {
		ALGO_ERR(380, "model post process wrong\n");
		return ret;
	}
	for (i = 0; i < m->found.count; i++) {
		b = &m->found.box[i];
		b->x0 = limit(b->x0 / (float)shape[2] * w, w - 1.0f);
		b->x1 = limit(b->x1 / (float)shape[2] * w, w - 1.0f);
		b->y0 = limit(b->y0 / (float)shape[1] * h, h - 1.0f);
		b->y1 = limit(b->y1 / (float)shape[1] * h, h - 1.0f);
	}
	return 0;
}
