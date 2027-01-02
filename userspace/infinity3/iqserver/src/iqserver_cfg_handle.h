#ifndef _IQSERVER_CFG_HANDLE_H_
#define _IQSERVER_CFG_HANDLE_H_

#define DMEM_NAME_MAX 64
#define DMEM_NAME_LEN 64

/* The memory blocks named in iqserver.cfg, one name in a line, stay in place while the server runs. */
void GetDmemName(void);
void FreeDmemName(void);
void SetDmemAtti(int Flag);
void SetDmemFixed(void);
void SetDmemUnfixed(void);

#endif
