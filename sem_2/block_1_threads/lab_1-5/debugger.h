#include <stdio.h>

#if defined(DEBUG) && !defined(NDEBUG)
	#define DBG_LOG(thread_name, pid, ppid, tid, fmt, ...)							\
		do {																		\
	   		printf("\033[36m%s[pid:%d, ppid:%d, tid:%d]\033[0m LOG - " fmt "\n", 	\
	    	thread_name, pid, ppid, tid, ##__VA_ARGS__);							\
		} while(0)
	#define DBG_WARN(thread_name, pid, ppid, tid, fmt, ...)								\
		do {																			\
	   		printf("\033[33m%s[pid:%d, ppid:%d, tid:%d]\033[0m WARNING - " fmt "\n", 	\
	    	thread_name, pid, ppid, tid, ##__VA_ARGS__);								\
		} while(0)
	#define DBG_ERR(thread_name, pid, ppid, tid, fmt, ...) 									\
		do {																				\
	   		fprintf(stderr, "\033[31m%s[pid:%d, ppid:%d, tid:%d]\033[0m ERROR - " fmt "\n", \
	    	thread_name, pid, ppid, tid, ##__VA_ARGS__);									\
		} while(0)
#else
	#define DBG_LOG(thread_name, pid, ppid, tid, fmt, ...) ((void)0)
	#define DBG_WARN(thread_name, pid, ppid, tid, fmt, ...) ((void)0)
	#define DBG_ERR(thread_name, pid, ppid, tid, fmt, ...) ((void)0)
#endif
