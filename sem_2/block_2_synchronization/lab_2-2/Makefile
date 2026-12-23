TARGET_1 = queue-example
SRCS_1 = queue.c queue-example.c

TARGET_2 = queue-threads
SRCS_2 = queue.c queue-threads.c

TARGET_SPIN = queue-spinlock
SRCS_SPIN = queue_spinlock.c queue-threads.c

TARGET_MUTEX = queue-mutex
SRCS_MUTEX = queue_mutex.c queue-threads.c

TARGET_CONDVAR = queue-condvar
SRCS_CONDVAR = queue_condvar.c queue-threads.c

TARGET_SEMA = queue-semaphore
SRCS_SEMA = queue_semaphore.c queue-threads.c

CC=gcc
RM=rm
CFLAGS= -g -Wall
LIBS=-lpthread
INCLUDE_DIR="."

all: ${TARGET_1} ${TARGET_2} ${TARGET_SPIN} ${TARGET_MUTEX} ${TARGET_CONDVAR} ${TARGET_SEMA}

${TARGET_1}: queue.h ${SRCS_1}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_1} ${LIBS} -o ${TARGET_1}

${TARGET_2}: queue.h ${SRCS_2}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_2} ${LIBS} -o ${TARGET_2}

${TARGET_SPIN}: queue.h ${SRCS_SPIN}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_SPIN} ${LIBS} -o ${TARGET_SPIN}

${TARGET_MUTEX}: queue.h ${SRCS_MUTEX}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_MUTEX} ${LIBS} -o ${TARGET_MUTEX}

${TARGET_CONDVAR}: queue.h ${SRCS_CONDVAR}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_CONDVAR} ${LIBS} -o ${TARGET_CONDVAR}

${TARGET_SEMA}: queue.h ${SRCS_SEMA}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_SEMA} ${LIBS} -o ${TARGET_SEMA}

clean:
	${RM} -f *.o ${TARGET_1} ${TARGET_2} ${TARGET_SPIN} ${TARGET_MUTEX} ${TARGET_CONDVAR} ${TARGET_SEMA}
