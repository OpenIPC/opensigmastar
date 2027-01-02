#ifndef _IQSERVER_H_
#define _IQSERVER_H_

typedef enum {
	IQServer_Default = 0,
	IQServer_IQOnly = 1,
} IQServer_Mode;

/* serverMode 0: wait for connections, else connect to ServerDomain */
int IQSERVER_Open(int width, int height, int serverMode);
int IQSERVER_SetMode(IQServer_Mode mode);
int IQSERVER_Close(void);

extern int g_width;
extern int g_height;
extern IQServer_Mode eMode;

#endif
