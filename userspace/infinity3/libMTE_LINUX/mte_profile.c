#include "mte_common.h"
#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"

static int name_ok(const char *name)
{
    return name && name[0] && strlen(name) < PROFILE_NAME_MAX;
}

static void *add_entry(int msys, const char *name, void *parent, U32 size)
{
    MSYS_PROC_DEVICE device = {.size = size, .parentHandle = parent};

    if (!name_ok(name))
    {
        ALGO_ERR("Profile entry name is incorrect, name is %s\n", name);
        return NULL;
    }
    strcpy(device.name, name);
    ioctl(msys, IOCTL_MSYS_REQUEST_PROC_DEVICE, &device);
    return device.handle;
}

static int add_attributes(int msys, void *entry, const struct profile_attribute *attribute)
{
    for (; attribute->type != PROFILE_ATTRIBUTE_END; attribute++)
    {
        MSYS_PROC_ATTRIBUTE request = {.handle = entry, .type = attribute->type, .offset = attribute->offset};

        if (!name_ok(attribute->name))
        {
            ALGO_ERR("Profile can't add attribute '%s' correctly\n", attribute->name);
            ALGO_ERR("Profile got failure when adding attribute %s\n", attribute->name);
            return 0;
        }
        strcpy(request.name, attribute->name);
        ioctl(msys, IOCTL_MSYS_REQUEST_PROC_ATTRIBUTE, &request);
    }
    return 1;
}

static struct profile_data *map_data(const char *root, const char *name, U32 size)
{
    char path[2 * PROFILE_NAME_MAX + 32];
    void *data;
    int fd;

    snprintf(path, sizeof(path), "/proc/mstar/%s/%s/.mmap", root, name);
    fd = open(path, O_RDWR);
    if (fd < 1)
    {
        ALGO_ERR("Profile can't open entry path %s for mmap\n", path);
        return NULL;
    }
    data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED)
    {
        ALGO_ERR("Profile can't mmap the entry\n");
        data = NULL;
    }
    close(fd);
    if (data)
        memset(data, 0, size);
    return data;
}

int profile_create(struct profile *profile, const struct profile_description *description)
{
    const char *slash = strchr(description->path, '/');
    char root[PROFILE_NAME_MAX];
    int msys, ret = 0;

    if (profile->root && profile->magic == PROFILE_MAGIC)
    {
        ALGO_ERR("Profile '%s' has been created\n", description->path);
        return 0;
    }
    if (!slash || strchr(slash + 1, '/'))
    {
        ALGO_ERR("Profile does not suppot this type of path '%s' so far\n", description->path);
        return 2;
    }
    snprintf(root, sizeof(root), "%.*s", (int)(slash - description->path), description->path);
    snprintf(profile->name, sizeof(profile->name), "%s", slash + 1);

    msys = open("/dev/msys", O_RDWR);
    if (msys < 1)
    {
        ALGO_ERR("Profile can't open /dev/msys\n");
        return 3;
    }
    profile->root = add_entry(msys, root, NULL, 0);
    if (!profile->root)
    {
        ALGO_ERR("Profile can't create root entry\n");
        ret = 1;
    }
    else
    {
        profile->entry = add_entry(msys, profile->name, profile->root, description->size);
        if (!profile->entry)
        {
            ALGO_ERR("Profile can't create entry\n");
            ret = 1;
        }
        else if (!add_attributes(msys, profile->entry, description->attributes))
        {
            close(msys);
            profile->magic = PROFILE_MAGIC;
            return 1;
        }
    }
    profile->data = map_data(root, profile->name, description->size);
    close(msys);
    profile->magic = PROFILE_MAGIC;
    return profile->data ? ret : 1;
}

void profile_destroy(struct profile *profile, const struct profile_description *description)
{
    if (!profile->root || profile->magic != PROFILE_MAGIC)
        return;
    if (profile->data)
    {
        memset(profile->data, 0, description->size);
        munmap(profile->data, description->size);
    }
    memset(profile, 0, sizeof(*profile));
}
