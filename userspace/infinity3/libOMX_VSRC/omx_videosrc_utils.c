#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "omx_comp_debug_levels.h"
#include "omx_videosrc_types.h"
#include "omx_videosrc_utils.h"

void create_timer(int signo, unsigned int init_ns, unsigned int periodic_ns, timer_t *timerid, timer_handler_t timer_handler)
{
    struct sigevent sev;
    struct itimerspec its;
    sigset_t mask;
    struct sigaction sa;

    DEBUG(DEB_LEV_FULL_SEQ, "Establishing handler for signal %d\r\n", signo);
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = timer_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(signo, &sa, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    /* no signal before the timer is ready */
    DEBUG(DEB_LEV_FULL_SEQ, "Blocking signal %d\n", signo);
    sigemptyset(&mask);
    sigaddset(&mask, signo);
    if (sigprocmask(SIG_SETMASK, &mask, NULL) == -1)
    {
        perror("sigprocmask");
        exit(EXIT_FAILURE);
    }

    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = signo;
    sev.sigev_value.sival_ptr = timerid;
    if (timer_create(CLOCK_REALTIME, &sev, timerid) == -1)
    {
        perror("timer_create");
        exit(EXIT_FAILURE);
    }
    DEBUG(DEB_LEV_ERR, "timer ID is 0x%lx \r\n", (long)*timerid);

    its.it_value.tv_sec = init_ns / 1000000000;
    its.it_value.tv_nsec = init_ns % 1000000000;
    its.it_interval.tv_sec = periodic_ns / 1000000000;
    its.it_interval.tv_nsec = periodic_ns % 1000000000;
    if (timer_settime(*timerid, 0, &its, NULL) == -1)
    {
        perror("timer_settime");
        exit(EXIT_FAILURE);
    }

    DEBUG(DEB_LEV_FULL_SEQ, "Unblocking signal %d \r\n", signo);
    if (sigprocmask(SIG_UNBLOCK, &mask, NULL) == -1)
    {
        perror("sigprocmask");
        exit(EXIT_FAILURE);
    }
}

void delete_timer(timer_t timerid, int signo)
{
    sigset_t mask;

    DEBUG(DEB_LEV_FULL_SEQ, "Blocking signal %d \r\n", signo);
    sigemptyset(&mask);
    sigaddset(&mask, signo);
    if (sigprocmask(SIG_SETMASK, &mask, NULL) == -1)
    {
        perror("sigprocmask");
        exit(EXIT_FAILURE);
    }
    if (timer_delete(timerid) < 0)
    {
        perror("timer_delete");
        exit(EXIT_FAILURE);
    }
}

int time_log_init(MS_TIME_LOG *pLog, char *name)
{
    size_t nStrLen;

    if (pLog == NULL)
        return -1;

    memset(pLog, 0, sizeof(MS_TIME_LOG));
    nStrLen = strlen(name);
    if (nStrLen > sizeof(pLog->strName))
        nStrLen = sizeof(pLog->strName);
    strncpy((char *)pLog->strName, name, nStrLen);

    return 0;
}

int time_log_push(MS_TIME_LOG *pLog, OMX_U32 nEntry)
{
    if (pLog == NULL)
        return -1;

    if (pLog->nCount >= 1024)
    {
        DEBUG(DEFAULT_MESSAGES, "(%s) %s array full! \r\n", __func__, pLog->strName);
        return -1;
    }
    pLog->nTimes[pLog->nCount++] = nEntry;

    return 0;
}

void time_log_print(MS_TIME_LOG *pLog)
{
    OMX_U16 nIndex;

    if (pLog == NULL || pLog->nCount == 0)
        return;

    DEBUG(DEFAULT_MESSAGES, "========== %s ========== \r\n", pLog->strName);
    for (nIndex = 0; nIndex < pLog->nCount; nIndex++)
    {
        DEBUG(DEFAULT_MESSAGES, "%lu \r\n", pLog->nTimes[nIndex]);
    }
    DEBUG(DEFAULT_MESSAGES, "\r\n");
}
