#ifndef __SS_MBX_H__
#define __SS_MBX_H__

/* What the library returns itself; anything else comes from ioctl() */
#define SS_MBX_OK       0
#define SS_MBX_E_OPEN   1
#define SS_MBX_E_NOINIT 2

typedef struct
{
    unsigned int au32Data[5];
} SS_Mailbox_Msg_t;

int SS_Mailbox_Init(void);
int SS_Mailbox_Deinit(void);
int SS_Mailbox_Enable(unsigned char u8Class);
int SS_Mailbox_Disable(unsigned char u8Class);
int SS_Mailbox_SendMsg(SS_Mailbox_Msg_t *pstMsg);
int SS_Mailbox_RecvMsg(unsigned char u8Class, SS_Mailbox_Msg_t *pstMsg, int s32TimeoutMs);

#endif
