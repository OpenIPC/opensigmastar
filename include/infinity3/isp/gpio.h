#ifndef _GPIO_H_
#define _GPIO_H_

typedef struct
{
    int model;
} isp_gpio_handle;

typedef void *GPIO_HANDLE;

GPIO_HANDLE gpio_ircut_init(int model);
void gpio_ircut_uninit(GPIO_HANDLE handle);
int gpio_ircut_set_position(GPIO_HANDLE handle, int pos);

#endif
