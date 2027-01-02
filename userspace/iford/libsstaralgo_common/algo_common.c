#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "algo_common.h"

#define PATH_SIZE 256
#define LINE_SIZE 1024
#define LOG_INFO  2

static int log_level;

static void __attribute__((constructor)) log_level_get(void)
{
	const char *level = getenv("ALGO_DEBUG");

	log_level = level ? atoi(level) : 0;
}

int algo_env_int(const char *name)
{
	setenv(name, "0", 0);
	return atoi(getenv(name));
}

/* 1 / (1 + e^-x), e^-x put together from its exponent */
float algo_fast_sigmoid(float x)
{
	union {
		unsigned int u;
		float f;
	} e;

	e.u = (-x * 1.4426950409 + 126.93490600585938) * 8388608.0;
	return 1.0f / (e.f + 1.0f);
}

int algo_ini_get(const char *section, const char *key, const char *file, char *value, size_t room)
{
	char line[LINE_SIZE + 4];
	char title[64];
	int found = 0;
	char *p;
	FILE *fp;

	sprintf(title, "[%s]", section);
	fp = fopen(file, "r");
	if (!fp) {
		perror("fopen");
		return -1;
	}
	while (fgets(line, LINE_SIZE, fp)) {
		if ((line[0] == '/' && line[1] == '/') || line[0] == '#')
			continue;
		p = strchr(line, '=');
		if (!p || !found) {
			if (!strncmp(title, line, strlen(title)))
				found = 1;
			continue;
		}
		if (strncmp(key, line, strlen(key)))
			continue;
		fclose(fp);
		while (p[1] == ' ')
			p++;
		p[1 + strcspn(p + 1, "\r\n")] = '\0';
		if (strlen(p + 1) >= room)
			return -1;
		strcpy(value, p + 1);
		return 0;
	}
	fclose(fp);
	return -1;
}

int algo_buffer_save(const void *buf, size_t size, const char *dir, const char *name)
{
	char path[PATH_SIZE] = "";
	struct timeval tv;
	struct tm *t;
	time_t now;
	ssize_t len;
	int fd;

	gettimeofday(&tv, NULL);
	time(&now);
	t = localtime(&now);
	if (snprintf(path, sizeof(path), "%s/%s_dump_data[%d-%02d-%02d_%02d-%02d-%02d_%03d].bin", dir, name, t->tm_year + 1900,
		     t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, (int)tv.tv_usec / 1000) >= PATH_SIZE) {
		ALGO_ERR(89, "save dir is `%s` too long(max_len %d)\n", dir, PATH_SIZE);
		return 2;
	}
	fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		algo_log_prefix("ERROR:", 96);
		printf("fail to open :%s %s\n", path, strerror(errno));
		return 11;
	}
	len = write(fd, buf, size);
	if (len < 0) {
		ALGO_ERR(108, "failed to write data into %s\n", path);
		close(fd);
		return 11;
	}
	if (log_level >= LOG_INFO)
		ALGO_LOG("INFO", 102, "%zd bytes written into %s\n", len, path);
	close(fd);
	return 0;
}
