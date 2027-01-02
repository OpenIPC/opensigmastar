int __system_properties_init(void);

void __attribute__((constructor)) at_sys_init(void)
{
    __system_properties_init();
}

char version[32] = "MVX1####gc5d0264CM_AT########XVM";
