/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:00
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-04 16:21:31
 * Copyright (C) 2024-2050 Corenetic Technology Inc All rights reserved.
 */
/*
 * FreeRTOS Kernel V11.1.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */

/*
 * This is a simple main that will start the FreeRTOS-Kernel and run a periodic
 * task that only delays if compiled with the template port, this project will
 * do nothing. For more information on getting started please look here:
 * https://freertos.org/FreeRTOS-quick-start-guide.html
 */

/* FreeRTOS includes. */
#include <FreeRTOS.h>
#include <queue.h>
#include <semphr.h>
#include <task.h>
#include <timers.h>

/* Standard includes. */
#include <stdio.h>

/*-----------------------------------------------------------*/

static void exampleTask(void *parameters);

/*-----------------------------------------------------------*/

static void exampleTask(void *parameters) {
  /* Unused parameters. */
  (void)parameters;

  for (;;) {
    /* Example Task Code */
    vTaskDelay(100); /* delay 100 ticks */
  }
}
/*-----------------------------------------------------------*/

void main(void) {
  static StaticTask_t exampleTaskTCB;
  static StackType_t exampleTaskStack[configMINIMAL_STACK_SIZE];

  (void)printf("Example FreeRTOS Project\n");

  (void)xTaskCreateStatic(exampleTask, "example", configMINIMAL_STACK_SIZE,
                          NULL, configMAX_PRIORITIES - 1U,
                          &(exampleTaskStack[0]), &(exampleTaskTCB));

  /* Start the scheduler. */
  vTaskStartScheduler();

  for (;;) {
    /* Should not reach here. */
  }
}
/*-----------------------------------------------------------*/

#if (configCHECK_FOR_STACK_OVERFLOW > 0)

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
  /* Check pcTaskName for the name of the offending task,
   * or pxCurrentTCB if pcTaskName has itself been corrupted. */
  (void)xTask;
  (void)pcTaskName;
  print_info("stack overflow %s\n", pcTaskName);
}

#endif /* #if ( configCHECK_FOR_STACK_OVERFLOW > 0 ) */
/*-----------------------------------------------------------*/
