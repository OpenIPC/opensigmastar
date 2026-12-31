/**
	test/components/common/user_debug_levels.h

	Define the level of debug prints on standard err. The different levels can
	be composed with binary OR.
	The debug levels defined here belong to the test applications

	Copyright (C) 2007-2009 STMicroelectronics
	Copyright (C) 2007-2009 Nokia Corporation and/or its subsidiary(-ies).

	Changed for SigmaStar infinity3, see userspace/infinity3/libOMX_BELA/CHANGES

	This library is free software; you can redistribute it and/or modify it under
	the terms of the GNU Lesser General Public License as published by the Free
	Software Foundation; either version 2.1 of the License, or (at your option)
	any later version.

	This library is distributed in the hope that it will be useful, but WITHOUT
	ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
	FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
	details.

	You should have received a copy of the GNU Lesser General Public License
	along with this library; if not, write to the Free Software Foundation, Inc.,
	51 Franklin St, Fifth Floor, Boston, MA
	02110-1301  USA

*/

#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>
#include <asm/unistd.h>

#include "utils.h"

/** Remove all debug output lines
 */
#define DEB_LEV_NO_OUTPUT  0
/** Messages explaing the reason of critical errors
 */
#define DEB_LEV_ERR        1
/** Messages showing values related to the test and the component/s used
 */
#define DEB_LEV_PARAMS     2   /* level = 2 */
/** Messages representing steps in the execution. These are the simple messages, because
 * they avoid iterations
 */
#define DEB_LEV_SIMPLE_SEQ 4   /* level = 4 */
/** Messages representing steps in the execution. All the steps are described,
 * also with iterations. With this level of output the performance is
 * seriously compromised
 */
#define DEB_LEV_FULL_SEQ   8   /* level = 8 */
/** Messages that indicate the beginning and the end of a function.
 * It can be used to trace the execution
 */
#define DEB_LEV_FUNCTION_NAME 16   /* level = 16 */

/** Messages that are the default test application output. These message should be
	* shown every time
	*/
#define DEFAULT_MESSAGES 32L
#define DEB_ALL_MESS   DEFAULT_MESSAGES

/** All the messages - max value
 */

#define MODULE_LOG_LEVEL  DEFAULT_MESSAGES


#define VSRC_MESSAGES   (DEFAULT_MESSAGES<<1)
#define VSPL_MESSAGES   (DEFAULT_MESSAGES<<2)
#define VMFE_MESSAGES   (DEFAULT_MESSAGES<<3)
#define VVHE_MESSAGES   (DEFAULT_MESSAGES<<4)
#define IJPE_MESSAGES   (DEFAULT_MESSAGES<<5)
#define ADEC_MESSAGES   (DEFAULT_MESSAGES<<6)
#define AENC_MESSAGES   (DEFAULT_MESSAGES<<7)
#define ASIN_MESSAGES   (DEFAULT_MESSAGES<<8)
#define AVQE_MESSAGES   (DEFAULT_MESSAGES<<9)
#define ASPL_MESSAGES   (DEFAULT_MESSAGES<<10)
#define ASRC_MESSAGES   (DEFAULT_MESSAGES<<11)
#define BELA_MESSAGES   (DEFAULT_MESSAGES<<12)
#define ALL_MESS_SHOW   ((DEFAULT_MESSAGES<<13) - 1)

#define FILTER_MASK     63

extern unsigned long OmxDbgLogLevel;
extern unsigned long ModuleDbgLogLevel;

#define DEBUG(n, fmt, args...) \
	do { \
		if ( ((ModuleDbgLogLevel&(n))||(!ModuleDbgLogLevel)) && ((n)&FILTER_MASK&OmxDbgLogLevel) ) { \
			unsigned long long NowTimeUs = _OMX_GetSystemTime(OMX_SYSTIME_MS); \
			fprintf(stderr, "<%llu ms>\tOMX[%ld]\t" fmt, NowTimeUs,(long int)syscall(__NR_gettid), ##args); \
		} \
	}while(0)
