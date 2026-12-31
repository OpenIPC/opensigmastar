#ifndef OMX_BELA_SRC_RATE_CONTROL_H_
#define OMX_BELA_SRC_RATE_CONTROL_H_

#include <omxcore.h>

#define BELA_DEBUG(n, fmt, args...) do { DEBUG(BELA_MESSAGES+n, fmt, ##args);} while (0)

#define COUNT_SEC 5

#define DEFAULT_COUNT_FRAMERATE_DEN 1024
#define DEFAULT_COUNT_FRAMERATE_NUM 30*DEFAULT_COUNT_FRAMERATE_DEN

#define MILLISEC_TIMEBASE 1000
#define MICROSEC_TIMEBASE 1000*1000
#define CURRENT_TIMEBASE MICROSEC_TIMEBASE
#define MAX_COUNT_BOXES (5 * 30)

typedef struct __FrameCountBox {
	OMX_U32 nFrameCount;
	OMX_TICKS nTimestamp;
} FrameCountBox;

typedef struct __FramerateCounterCtx {
	char portName[16];
	FrameCountBox stCountBoxes[MAX_COUNT_BOXES];
	OMX_S32 nCurBoxIdx;
	OMX_U32 nAvailBoxNum;

	FrameRate sFmrate;
	OMX_TICKS nCurrentTimestamp;
	pthread_mutex_t config_mutex;
} FramerateCounterCtx;

void InitFpsCounter(FramerateCounterCtx *pFpsCountCtx, FrameRate* pFmrate);

void DeInitFpsCounter(FramerateCounterCtx *pFpsCountCtx);

void SetControlFramerate(FramerateCounterCtx *pFpsCountCtx, FrameRate* pFmrate);

double GetCurrentFramerate(FramerateCounterCtx *pFpsCountCtx);

double AddNewFrame(FramerateCounterCtx *pFpsCountCtx, OMX_BOOL bFrameInCount, OMX_TICKS nTimestamp);

OMX_BOOL FramerateNeedToSkip(FramerateCounterCtx* pFpsCountCtx, FrameRate* pFmrate, OMX_TICKS *nTimestamp);

#endif
