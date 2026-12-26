#ifndef HTTP_PROXY_DEBUGGER_H
#define HTTP_PROXY_DEBUGGER_H

#include <stdio.h>
#include <unistd.h>

#if defined(DEBUG) && !defined(NDEBUG)

#define DBG_PRINT(level, color, thread_name, ...)                                \
	do                                                                           \
	{                                                                            \
		fprintf(stderr,                                                          \
				color "%s[pid:%ld, ppid:%ld, tid:%ld] {%s}\033[0m " level " - ", \
				(thread_name) ? (thread_name) : "UNKNOWN",                       \
				(long)getpid(),                                                  \
				(long)getppid(),                                                 \
				(long)gettid(),                                                  \
				__func__);                                                       \
		fprintf(stderr, __VA_ARGS__);                                            \
		fputc('\n', stderr);                                                     \
	} while (0)

#define DBG_LOG(thread_name, ...) \
	DBG_PRINT("LOG", "\033[36m", thread_name, __VA_ARGS__)

#define DBG_WARN(thread_name, ...) \
	DBG_PRINT("WARNING", "\033[33m", thread_name, __VA_ARGS__)

#define DBG_ERR(thread_name, ...) \
	DBG_PRINT("ERROR", "\033[31m", thread_name, __VA_ARGS__)

#else
#define DBG_LOG(thread_name, fmt, ...) ((void)0)
#define DBG_WARN(thread_name, fmt, ...) ((void)0)
#define DBG_ERR(thread_name, fmt, ...) ((void)0)
#endif

#endif // HTTP_PROXY_DEBUGGER_H