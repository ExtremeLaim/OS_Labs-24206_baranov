TARGET_1 = list-example
SRCS_1 = list-unsync.c list-example.c

TARGET_MUTEX = list-mutex
SRCS_MUTEX = list-mutex.c list-threads.c

TARGET_SPINLOCK = list-spinlock
SRCS_SPINLOCK = list-spinlock.c list-threads.c

TARGET_RWLOCK = list-rwlock
SRCS_RWLOCK = list-rwlock.c list-threads.c

CC=gcc
RM=rm
CFLAGS= -g -Wall
LIBS=-lpthread
INCLUDE_DIR="."

all: ${TARGET_1} ${TARGET_MUTEX} ${TARGET_SPINLOCK} ${TARGET_RWLOCK}

${TARGET_1}: list.h ${SRCS_1}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_1} ${LIBS} -o ${TARGET_1}

${TARGET_MUTEX}: list.h ${SRCS_MUTEX}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_MUTEX} ${LIBS} -o ${TARGET_MUTEX}

${TARGET_SPINLOCK}: list.h ${SRCS_SPINLOCK}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_SPINLOCK} ${LIBS} -o ${TARGET_SPINLOCK}

${TARGET_RWLOCK}: list.h ${SRCS_RWLOCK}
	${CC} ${CFLAGS} -I${INCLUDE_DIR} ${SRCS_RWLOCK} ${LIBS} -o ${TARGET_RWLOCK}

clean:
	${RM} -f *.o ${TARGET_1} ${TARGET_MUTEX} ${TARGET_SPINLOCK} ${TARGET_RWLOCK}
