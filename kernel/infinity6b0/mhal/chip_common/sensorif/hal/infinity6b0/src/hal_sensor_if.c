
unsigned int HalSensorPatchCropStartX(unsigned int nStartX);
int HalSensorSetI2CMaster(unsigned int nGroup, unsigned int nI2CMaster);
int HalSensorGetI2CMaster(unsigned int nGroup);

unsigned char gSensorI2CMaster[1] = {1};

unsigned int HalSensorPatchCropStartX(unsigned int nStartX)
{
    return (nStartX + 3) & ~0x3;
}

int HalSensorSetI2CMaster(unsigned int nGroup, unsigned int nI2CMaster)
{
    if (nGroup == 0)
    {
        gSensorI2CMaster[0] = (u8)nI2CMaster;
        return 0;
    }
    return -1;
}

int HalSensorGetI2CMaster(unsigned int nGroup)
{
    return gSensorI2CMaster[nGroup];
}
