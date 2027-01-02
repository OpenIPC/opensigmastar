#define MI_MODULE_NAME "iqserver"

#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <termios.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vpe_datatype.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_type.h"
#include "mi_syscall.h"

extern char iqserver_data_path[32];

int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size)
{
    int ret = 0;
    int fd_from;
    char filepath[128];

    sprintf(filepath, "%s%s", iqserver_data_path, "isp_api.xml");
    printf("ISP_API_XML .path=%s\n\n", filepath);
    if (access(filepath, 0) == 0)
    {
        char *xml_data_buf = NULL;
        struct stat stat_p;
        fd_from = open(filepath, 0);
        if (fd_from == -1)
        {
            printf("Unable to open file:%s\n", filepath);
            return -1;
        }
        if (stat(&filepath[0], &stat_p) == -1)
        {
            puts("file: stat error");
            close(fd_from);
            return -1;
        }
        xml_data_buf = mmap(0, stat_p.st_size, 1, 1, fd_from, 0);
        if (xml_data_buf == MAP_FAILED)
        {
            puts("mmap error");
            close(fd_from);
            return -1;
        }
        *pData = malloc(stat_p.st_size);
        if (*pData == NULL)
        {
            munmap(xml_data_buf, stat_p.st_size);
            close(fd_from);
            return -1;
        }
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
