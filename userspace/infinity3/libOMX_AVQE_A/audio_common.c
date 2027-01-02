/* chip check and the state shown below /proc/mstar/algorithm */
#include <fcntl.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "audio_common.h"

#define IC_VERSION_I3  0xc2
#define IC_VERSION_REG 0x3c00

#define MSYS_MAP_ID           0x4d530100
#define MSYS_GET_RIUMAP       0x5315
#define MSYS_PROC_CREATE      0x5386
#define MSYS_PROC_ADD_ATTR    0x5388
#define PROFILE_CREATED       0x41475046
#define PROFILE_NAME_MAX      128

struct msys_riu_map
{
    uint32_t id;
    uint32_t base;
    uint32_t reserved;
    uint32_t size;
    uint32_t length;
};

struct msys_proc_entry
{
    char name[PROFILE_NAME_MAX];
    int  size;
    int  handle;
    int  parent;
    int  reserved;
};

struct msys_proc_attribute
{
    int  entry;
    char name[PROFILE_NAME_MAX];
    int  type;
    int  offset;
};

static int open_device(const char *path)
{
    int fd = open(path, O_RDWR | O_SYNC);

    if (fd < 0)
        ALGO_ERR("open %s device error.", path);
    return fd;
}

static int read_register(int mem, int msys, unsigned int reg)
{
    struct msys_riu_map map = {.id = MSYS_MAP_ID, .length = sizeof(map)};
    uint8_t *           riu;
    int                 value;

    if (ioctl(msys, MSYS_GET_RIUMAP, &map))
    {
        ALGO_ERR("MIOMAP_IOC_GET_RIU_MAP failed!!");
        return 0;
    }
    riu = mmap(NULL, map.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem, map.base);
    if (riu == MAP_FAILED)
    {
        ALGO_ERR("mmap failed!!");
        return 0;
    }
    value = *(volatile uint16_t *)(riu + reg);
    munmap(riu, map.size);
    return value;
}

int audio_check_ic(void)
{
    static int checked, supported;
    int        mem, msys;

    if (checked)
        return supported;
    mem = open_device("/dev/mem");
    if (mem >= 0)
    {
        msys = open_device("/dev/msys");
        if (msys >= 0)
        {
            supported = read_register(mem, msys, IC_VERSION_REG) == IC_VERSION_I3;
            close(msys);
        }
        close(mem);
    }
    if (!supported)
        ALGO_ERR("Unexpected IC version");
    checked = 1;
    return supported;
}

static int create_entry(int msys, int parent, const char *name, int size)
{
    struct msys_proc_entry entry;

    if (!name[0] || strlen(name) >= PROFILE_NAME_MAX)
    {
        ALGO_ERR("Profile entry name is incorrect, name is %s", name);
        return 0;
    }
    memset(&entry, 0, sizeof(entry));
    strcpy(entry.name, name);
    entry.size   = size;
    entry.parent = parent;
    ioctl(msys, MSYS_PROC_CREATE, &entry);
    return entry.handle;
}

static int add_attribute(int msys, int entry, const struct audio_profile_attribute *attribute)
{
    struct msys_proc_attribute request;

    memset(&request, 0, sizeof(request));
    strcpy(request.name, attribute->name);
    request.entry  = entry;
    request.type   = attribute->type;
    request.offset = attribute->offset;
    return ioctl(msys, MSYS_PROC_ADD_ATTR, &request);
}

static int map_entry(struct audio_profile *profile, const char *directory, unsigned int size)
{
    char path[2 * PROFILE_NAME_MAX + 32];
    int  fd;

    profile->map = NULL;
    snprintf(path, sizeof(path), "/proc/mstar/%s/%s/.mmap", directory, profile->name);
    fd = open(path, O_RDWR);
    if (fd <= 0)
    {
        ALGO_ERR("Profile can't open entry path %s for mmap", path);
        return 1;
    }
    profile->map = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (profile->map == MAP_FAILED)
    {
        ALGO_ERR("Profile can't mmap the entry");
        profile->map = NULL;
        return 1;
    }
    memset(profile->map, 0, size);
    return 0;
}

int audio_profile_create(struct audio_profile *profile, const struct audio_profile_desc *desc)
{
    const struct audio_profile_attribute *attribute;
    const char *                          slash = strchr(desc->name, '/');
    char                                  directory[PROFILE_NAME_MAX];
    int                                   msys;
    int                                   ret = 0;

    if (profile->directory && profile->created == PROFILE_CREATED)
    {
        ALGO_ERR("Profile '%s' has been created", desc->name);
        return 0;
    }
    if (!slash || strchr(slash + 1, '/'))
    {
        ALGO_ERR("Profile does not suppot this type of path '%s' so far", desc->name);
        return 2;
    }
    snprintf(directory, sizeof(directory), "%.*s", (int)(slash - desc->name), desc->name);
    snprintf(profile->name, sizeof(profile->name), "%s", slash + 1);

    msys = open("/dev/msys", O_RDWR);
    if (msys <= 0)
    {
        ALGO_ERR("Profile can't open /dev/msys");
        return 3;
    }
    profile->directory = create_entry(msys, 0, directory, 0);
    if (!profile->directory)
    {
        ALGO_ERR("Profile can't create root entry");
        ret = 1;
    }
    else
    {
        profile->entry = create_entry(msys, profile->directory, profile->name, desc->size);
        if (!profile->entry)
        {
            ALGO_ERR("Profile can't create entry");
            ret = 1;
        }
        else
        {
            for (attribute = desc->attributes; attribute->type != PROFILE_END; attribute++)
                add_attribute(msys, profile->entry, attribute);
        }
    }
    if (map_entry(profile, directory, desc->size))
        ret = 1;
    close(msys);
    profile->created = PROFILE_CREATED;
    return ret;
}

void audio_profile_destroy(struct audio_profile *profile, const struct audio_profile_desc *desc)
{
    if (!profile->directory || profile->created != PROFILE_CREATED)
        return;
    if (profile->map)
    {
        memset(profile->map, 0, desc->size);
        munmap(profile->map, desc->size);
    }
    memset(profile, 0, sizeof(*profile));
}
