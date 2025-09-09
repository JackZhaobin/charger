/*
 * @Description: log print
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-03 10:16:59
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-07-03 10:42:01
 * Copyright (C) 2024-2050 Corenetic Technology Inc All rights reserved.
 */
#ifndef __LOG_H
#define __LOG_H
#include "SEGGER_RTT.h"
#define LOG_DEBUG   1


/* 颜色控制码 */
#define RTT_COLOR_BLACK       "\x1B[30m"
#define RTT_COLOR_RED         "\x1B[31m"
#define RTT_COLOR_GREEN       "\x1B[32m"
#define RTT_COLOR_YELLOW      "\x1B[33m"
#define RTT_COLOR_BLUE        "\x1B[34m"
#define RTT_COLOR_MAGENTA     "\x1B[35m"
#define RTT_COLOR_CYAN        "\x1B[36m"
#define RTT_COLOR_WHITE       "\x1B[37m"
#define RTT_COLOR_RESET       "\x1B[0m"

#if LOG_DEBUG
    #define LOG_PRINT(type,color,format,...)   SEGGER_RTT_printf(0,"%s%s"format"%s", color,type,##__VA_ARGS__,RTT_CTRL_RESET)
    /* 清屏*/
    #define LOG_CLEAR() SEGGER_RTT_WriteString(0, RTT_CTRL_CLEAR)
    /* 无颜色日志输出 */
    #define print_info(format,...) LOG_PRINT("","",format,##__VA_ARGS__)
    /* 有颜色格式日志输出 */
    #define prinf_log(format,...)       LOG_PRINT("LOG: ", RTT_COLOR_GREEN, format, ##__VA_ARGS__)
    #define print_warning(format,...)   LOG_PRINT("WAR: ", RTT_COLOR_YELLOW, format, ##__VA_ARGS__)
    #define print_error(format,...)     LOG_PRINT("ERR: ", RTT_COLOR_RED   , format, ##__VA_ARGS__)
#else
    #define LOG_CLEAR()
    #define LOG
    #define LOG_INFO(format,...)
    #define LOG_WARNING(format,...)
    #define LOG_ERROR(format,...)
#endif


#endif


