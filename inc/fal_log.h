/*
 * Copyright (c) 2006-2024, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-06-21     fool-cat     portable log macros for standalone FAL
 */

#ifndef _FAL_LOG_H_
#define _FAL_LOG_H_

#include <stdio.h>
#include <assert.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== Portable Log Macros ==================== */
/* Override these macros in your project to redirect FAL log output */

#ifndef FAL_LOG_I
#define FAL_LOG_I(fmt, ...)   printf("[FAL/I] " fmt "\n", ##__VA_ARGS__)
#endif

#ifndef FAL_LOG_D
#ifdef FAL_USING_DEBUG
#define FAL_LOG_D(fmt, ...)   printf("[FAL/D] " fmt "\n", ##__VA_ARGS__)
#else
#define FAL_LOG_D(fmt, ...)
#endif
#endif

#ifndef FAL_LOG_E
#define FAL_LOG_E(fmt, ...)   printf("[FAL/E] " fmt "\n", ##__VA_ARGS__)
#endif

#ifndef FAL_LOG_W
#define FAL_LOG_W(fmt, ...)   printf("[FAL/W] " fmt "\n", ##__VA_ARGS__)
#endif

#ifndef FAL_ASSERT
#define FAL_ASSERT(expr)      assert(expr)
#endif

#ifdef __cplusplus
}
#endif

#endif /* _FAL_LOG_H_ */
