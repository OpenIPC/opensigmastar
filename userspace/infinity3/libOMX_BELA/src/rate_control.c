#include <string.h>
#include <pthread.h>

#include "omxcore.h"
#include "rate_control.h"

static void ResetFpsCounter(FramerateCounterCtx* pFpsCountCtx)
{
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL) {
    BELA_DEBUG(DEB_LEV_ERR, "Out %s(), pFpsCountCtx<NULL>\n", __func__);
    return;
  }
  memset(pFpsCountCtx->stCountBoxes, 0, sizeof(pFpsCountCtx->stCountBoxes));
  pFpsCountCtx->nCurBoxIdx = 0;
  pFpsCountCtx->nCurrentTimestamp = 0;
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "Out %s()\n", __func__);
}

void InitFpsCounter(FramerateCounterCtx* pFpsCountCtx, FrameRate* pFmrate)
{
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s(), framerate\n", __func__);
  if (pFpsCountCtx == NULL) {
    BELA_DEBUG(DEB_LEV_ERR, "Out %s(), pFpsCountCtx<NULL>\n", __func__);
    return;
  }
  memset(pFpsCountCtx, 0, sizeof(FramerateCounterCtx));
  pthread_mutex_init(&pFpsCountCtx->config_mutex, NULL);
  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  pFpsCountCtx->sFmrate.nFmrateNum = DEFAULT_COUNT_FRAMERATE_DEN;
  pFpsCountCtx->sFmrate.nFmrateDen = DEFAULT_COUNT_FRAMERATE_DEN;
  if (pFmrate != NULL) {
    memcpy(&pFpsCountCtx->sFmrate, pFmrate, sizeof(FrameRate));
    if (pFmrate->nFmrateDen == 0) {
      pFpsCountCtx->sFmrate.nFmrateNum = pFmrate->nFmrateNum * DEFAULT_COUNT_FRAMERATE_DEN;
      pFpsCountCtx->sFmrate.nFmrateDen = DEFAULT_COUNT_FRAMERATE_DEN;
    }
    if (pFpsCountCtx->sFmrate.nFmrateNum > pFpsCountCtx->sFmrate.nFmrateDen) {
      pFpsCountCtx->nAvailBoxNum = (double)pFpsCountCtx->sFmrate.nFmrateNum * COUNT_SEC / pFpsCountCtx->sFmrate.nFmrateDen;
      if (pFpsCountCtx->nAvailBoxNum >= MAX_COUNT_BOXES)
        pFpsCountCtx->nAvailBoxNum = MAX_COUNT_BOXES;
    } else {
      pFpsCountCtx->nAvailBoxNum = COUNT_SEC;
    }
  }
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "Out %s()\n", __func__);
}

void DeInitFpsCounter(FramerateCounterCtx* pFpsCountCtx)
{
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL) {
    BELA_DEBUG(DEB_LEV_ERR, "Out %s(), pFpsCountCtx<NULL>\n", __func__);
    return;
  }
  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  ResetFpsCounter(pFpsCountCtx);
  pFpsCountCtx->nAvailBoxNum = 0;
  memset(&pFpsCountCtx->sFmrate, 0, sizeof(FrameRate));
  pFpsCountCtx->nCurrentTimestamp = 0;
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  pthread_mutex_destroy(&pFpsCountCtx->config_mutex);
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "Out %s()\n", __func__);
}

void SetControlFramerate(FramerateCounterCtx* pFpsCountCtx, FrameRate* pFmrate)
{
  FrameRate sFmrate;

  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL) {
    BELA_DEBUG(DEB_LEV_ERR, "Out %s(), pFpsCountCtx<NULL>\n", __func__);
    return;
  }
  sFmrate.nFmrateNum = DEFAULT_COUNT_FRAMERATE_DEN;
  sFmrate.nFmrateDen = DEFAULT_COUNT_FRAMERATE_DEN;
  if (pFmrate != NULL) {
    memcpy(&sFmrate, pFmrate, sizeof(FrameRate));
    if (sFmrate.nFmrateDen == 0) {
      sFmrate.nFmrateNum = sFmrate.nFmrateNum * DEFAULT_COUNT_FRAMERATE_DEN;
      sFmrate.nFmrateDen = DEFAULT_COUNT_FRAMERATE_DEN;
    }
  }
  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  if (sFmrate.nFmrateNum != pFpsCountCtx->sFmrate.nFmrateNum || sFmrate.nFmrateDen != pFpsCountCtx->sFmrate.nFmrateDen) {
    ResetFpsCounter(pFpsCountCtx);
    memcpy(&pFpsCountCtx->sFmrate, &sFmrate, sizeof(FrameRate));
    if (pFpsCountCtx->sFmrate.nFmrateNum > pFpsCountCtx->sFmrate.nFmrateDen)
      pFpsCountCtx->nAvailBoxNum = (double)pFpsCountCtx->sFmrate.nFmrateNum * COUNT_SEC / pFpsCountCtx->sFmrate.nFmrateDen;
    else
      pFpsCountCtx->nAvailBoxNum = COUNT_SEC;
    BELA_DEBUG(DEB_LEV_PARAMS, "In %s(), nAvailBoxNum<%lu>\n", __func__, pFpsCountCtx->nAvailBoxNum);
  }
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "Out %s()\n", __func__);
}

double GetCurrentFramerate(FramerateCounterCtx* pFpsCountCtx)
{
  double fFramerate = 0;
  OMX_U32 _nFrameSum = 0;
  OMX_U32 nIdx;
  OMX_TICKS nTsOldest;
  OMX_TICKS nInterval;

  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL)
    return 0;

  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  if (pFpsCountCtx->nCurrentTimestamp != 0) {
    nTsOldest = pFpsCountCtx->nCurrentTimestamp;
    for (nIdx = 0; nIdx < pFpsCountCtx->nAvailBoxNum; nIdx++) {
      if (pFpsCountCtx->stCountBoxes[nIdx].nFrameCount != 0)
        _nFrameSum++;
      if (pFpsCountCtx->stCountBoxes[nIdx].nTimestamp != 0 && pFpsCountCtx->stCountBoxes[nIdx].nTimestamp < nTsOldest)
        nTsOldest = pFpsCountCtx->stCountBoxes[nIdx].nTimestamp;
    }
    if (_nFrameSum > 0)
      _nFrameSum--;
    nInterval = pFpsCountCtx->nCurrentTimestamp - nTsOldest;
    if (nInterval > 0)
      fFramerate = (double)_nFrameSum * MICROSEC_TIMEBASE / nInterval;
  }
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  return fFramerate;
}

static double GetPreFramerate(FramerateCounterCtx* pFpsCountCtx, OMX_TICKS nTimestamp)
{
  double fFramerate = 0;
  OMX_U32 _nFrameSum = 0;
  OMX_U32 nIdx;
  OMX_TICKS nTsOldest;
  OMX_TICKS nInterval;

  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx->nCurrentTimestamp > 0 && nTimestamp > 0) {
    nTsOldest = nTimestamp;
    for (nIdx = 0; nIdx < pFpsCountCtx->nAvailBoxNum; nIdx++) {
      if (pFpsCountCtx->stCountBoxes[nIdx].nFrameCount != 0 && pFpsCountCtx->stCountBoxes[nIdx].nTimestamp != 0) {
        _nFrameSum++;
        if (pFpsCountCtx->stCountBoxes[nIdx].nTimestamp < nTsOldest)
          nTsOldest = pFpsCountCtx->stCountBoxes[nIdx].nTimestamp;
      }
    }
    nInterval = nTimestamp - nTsOldest;
    if (nInterval > 0)
      fFramerate = (double)_nFrameSum * MICROSEC_TIMEBASE / nInterval;
  }
  return fFramerate;
}

double AddNewFrame(FramerateCounterCtx* pFpsCountCtx, OMX_BOOL bFrameInCount, OMX_TICKS nTimestamp)
{
  double fFramerate = 0;
  OMX_U32 _nFrameSum = 0;
  OMX_U32 nIdx;
  OMX_TICKS nTsOldest;
  OMX_TICKS nInterval;

  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL)
    return 0;

  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  if (nTimestamp == 0 || nTimestamp == pFpsCountCtx->nCurrentTimestamp) {
    BELA_DEBUG(DEB_LEV_ERR, "%s(), input timestamp<%lld, last timestamp<%lld>\n", __func__,
      nTimestamp, pFpsCountCtx->stCountBoxes[pFpsCountCtx->nCurBoxIdx].nTimestamp);
    pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
    return 0;
  }
  if (nTimestamp < pFpsCountCtx->nCurrentTimestamp) {
    BELA_DEBUG(DEB_LEV_ERR, "%s(), in ts<%lld>, last ts<%lld>, ts reverse reset fps count\n", __func__,
      nTimestamp, pFpsCountCtx->nCurrentTimestamp);
    ResetFpsCounter(pFpsCountCtx);
  }
  if (pFpsCountCtx->nCurrentTimestamp != 0 && pFpsCountCtx->sFmrate.nFmrateDen != 0) {
    if ((nTimestamp - pFpsCountCtx->nCurrentTimestamp) / MILLISEC_TIMEBASE * pFpsCountCtx->sFmrate.nFmrateNum >
        pFpsCountCtx->sFmrate.nFmrateDen * 2 * MILLISEC_TIMEBASE) {
      BELA_DEBUG(DEB_LEV_ERR, "%s(), in ts<%lld>, cur ts<%lld>, interval<%lld> too big, reset fps<%lu/%lu> count\n", __func__,
        nTimestamp, pFpsCountCtx->nCurrentTimestamp, nTimestamp - pFpsCountCtx->nCurrentTimestamp,
        pFpsCountCtx->sFmrate.nFmrateNum, pFpsCountCtx->sFmrate.nFmrateDen);
      ResetFpsCounter(pFpsCountCtx);
    }
  }
  pFpsCountCtx->nCurrentTimestamp = nTimestamp;
  if (bFrameInCount) {
    pFpsCountCtx->stCountBoxes[pFpsCountCtx->nCurBoxIdx].nFrameCount = 1;
    pFpsCountCtx->stCountBoxes[pFpsCountCtx->nCurBoxIdx].nTimestamp = nTimestamp;
    pFpsCountCtx->nCurBoxIdx = (pFpsCountCtx->nCurBoxIdx + 1) % pFpsCountCtx->nAvailBoxNum;
  }

  nTsOldest = pFpsCountCtx->nCurrentTimestamp;
  for (nIdx = 0; nIdx < pFpsCountCtx->nAvailBoxNum; nIdx++) {
    if (pFpsCountCtx->stCountBoxes[nIdx].nFrameCount != 0 && pFpsCountCtx->stCountBoxes[nIdx].nTimestamp != 0) {
      _nFrameSum++;
      if (pFpsCountCtx->stCountBoxes[nIdx].nTimestamp < nTsOldest)
        nTsOldest = pFpsCountCtx->stCountBoxes[nIdx].nTimestamp;
    }
  }
  nInterval = pFpsCountCtx->nCurrentTimestamp - nTsOldest;
  if (nInterval > 0)
    fFramerate = (double)_nFrameSum * MICROSEC_TIMEBASE / nInterval;
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  return fFramerate;
}

OMX_BOOL FramerateNeedToSkip(FramerateCounterCtx* pFpsCountCtx, FrameRate* pFmrate, OMX_TICKS* nTimestamp)
{
  OMX_BOOL bNeed2Skip = OMX_TRUE;
  OMX_U32 nPreFactorFps;
  OMX_U32 nSetFactorFps;

  BELA_DEBUG(DEB_LEV_FUNCTION_NAME, "In %s()\n", __func__);
  if (pFpsCountCtx == NULL)
    return OMX_TRUE;

  pthread_mutex_lock(&pFpsCountCtx->config_mutex);
  if (pFpsCountCtx->sFmrate.nFmrateNum != 0 && pFpsCountCtx->sFmrate.nFmrateDen != 0) {
    if (pFpsCountCtx->sFmrate.nFmrateNum != pFmrate->nFmrateNum || pFpsCountCtx->sFmrate.nFmrateDen != pFmrate->nFmrateDen) {
      ResetFpsCounter(pFpsCountCtx);
      memcpy(&pFpsCountCtx->sFmrate, pFmrate, sizeof(FrameRate));
      if (pFpsCountCtx->sFmrate.nFmrateNum > pFpsCountCtx->sFmrate.nFmrateDen)
        pFpsCountCtx->nAvailBoxNum = (double)pFpsCountCtx->sFmrate.nFmrateNum * COUNT_SEC / pFpsCountCtx->sFmrate.nFmrateDen;
      else
        pFpsCountCtx->nAvailBoxNum = COUNT_SEC;
    }
    nSetFactorFps = (double)pFpsCountCtx->sFmrate.nFmrateNum * 1024 / pFpsCountCtx->sFmrate.nFmrateDen;
    nPreFactorFps = GetPreFramerate(pFpsCountCtx, *nTimestamp) * 1024;
    if (nSetFactorFps > 20 * 1024)
      nSetFactorFps += 99;
    else if (nSetFactorFps > 15 * 1024)
      nSetFactorFps += 49;
    else if (nSetFactorFps > 10 * 1024)
      nSetFactorFps += 24;
    else if (nSetFactorFps > 5 * 1024)
      nSetFactorFps += 12;
    if (nPreFactorFps > nSetFactorFps) {
      BELA_DEBUG(DEB_LEV_FULL_SEQ, "Out %s(), framerate control skip frame(%lu>%lu)\n", __func__,
        nPreFactorFps, nSetFactorFps + 99);
      BELA_DEBUG(DEB_LEV_FULL_SEQ, "%s(), in ts<%lld>us, last ts<%lld>, preFps-%lu\n", __func__,
        *nTimestamp, pFpsCountCtx->nCurrentTimestamp, nPreFactorFps);
    } else {
      bNeed2Skip = OMX_FALSE;
    }
  }
  pthread_mutex_unlock(&pFpsCountCtx->config_mutex);
  return bNeed2Skip;
}
