#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include "mi_common_datatype.h"
#include "iqserver_cali_func.h"

extern char iqserver_data_path[32];

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size);

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size)
{
    int ret = 0;
    int fd_from;

    char filepath[128];
    sprintf(filepath, "%s%s", iqserver_data_path, "isp_api.xml");
    printf("ISP_API_XML .path=%s\n\n", filepath);

    ret = access(filepath, F_OK);
    if (0 == ret)
    {
        char *xml_data_buf;
        struct stat stat_p;
        fd_from = open(filepath, O_RDONLY);
        if (-1 == fd_from)
        {
            printf("Unable to open file:%s\n", filepath);
            return ret;
        }

        if (-1 == stat(filepath, &stat_p))
        {
            printf("file: stat error\n");
            close(fd_from);
            return ret;
        }

        xml_data_buf = (char *)mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
        if (MAP_FAILED == xml_data_buf)
        {
            printf("mmap error\n");
            close(fd_from);
            return ret;
        }

        *pData = (char *)malloc(stat_p.st_size);
        *data_size = stat_p.st_size;
        printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
        memcpy(*pData, xml_data_buf, stat_p.st_size);
        munmap(xml_data_buf, stat_p.st_size);
        close(fd_from);
    }
    else
    {
        ret = -1;
    }

    return ret;
}
