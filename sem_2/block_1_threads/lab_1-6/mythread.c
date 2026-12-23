#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "mythread.h"

#include <errno.h>
#include <sched.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdint.h>
#include <stdatomic.h>

#ifndef FUTEX_WAIT
#define FUTEX_WAIT 0
#endif
#ifndef FUTEX_WAKE
#define FUTEX_WAKE 1
#endif

#ifndef MYTHREAD_STACK_SIZE
#define MYTHREAD_STACK_SIZE (8 * 1024 * 1024) // 8 MiB for thread stack by default
#endif

enum
{
    MYTHREAD_STATE_CREATED = 1,
    MYTHREAD_STATE_JOINABLE = 2,
    MYTHREAD_STATE_EXITED = 3
};

struct mythread
{
    atomic_int tid;
    atomic_char state;
    atomic_char released;

    void *stack_base;
    void *mmap_base;
    void *tcb_base;
    size_t stack_size;
    size_t mmap_size;
    size_t tcb_size;

    void *(*start_routine)(void *);
    void *arg;
    void *retval;

    struct mythread *next;
};

static size_t page_size = -1; // Cache for page size

/* ---------------- system wraps ---------------- */

static long futex_wait(atomic_int *addr, int val)
{
    return syscall(SYS_futex, (int *)addr, FUTEX_WAIT, val, NULL, NULL, 0);
}

/* ---------------- spinlock ---------------- */

// Весь этот блок со спин локом подробно объяснил в README.md
typedef struct spinlock
{
    atomic_int v;
} spinlock_t;

static void spin_lock(spinlock_t *l)
{
    for (;;)
    {
        if (!atomic_exchange_explicit(&l->v, 1, memory_order_acquire))
            return;
        while (atomic_load_explicit(&l->v, memory_order_relaxed))
            sched_yield();
    }
}

static void spin_unlock(spinlock_t *l)
{
    atomic_store_explicit(&l->v, 0, memory_order_release);
}

/* ---------------- threads list controls ---------------- */

static spinlock_t threads_lock;
static struct mythread *threads_alive; // list of alive threads

static void thread_add(struct mythread *th)
{
    spin_lock(&threads_lock);
    th->next = threads_alive;
    threads_alive = th;
    spin_unlock(&threads_lock);
}

static void thread_remove(struct mythread *th)
{
    spin_lock(&threads_lock);
    for (struct mythread **th_p = &threads_alive; *th_p != NULL; th_p = &(*th_p)->next)
    {
        if (*th_p == th)
        {
            *th_p = th->next;
            break;
        }
    }
    spin_unlock(&threads_lock);
}

static struct mythread *thread_find(pid_t tid)
{
    spin_lock(&threads_lock);
    for (struct mythread *th = threads_alive; th != NULL; th = th->next)
    {
        // Атомарная операция тут категорически нужна. Ибо th->tid может изменять не только моя программа,
        // но и ядро линуха при создании и завершении потока
        // (так как я использую флаги CLONE_PARENT_SETTID и CLONE_CHILD_CLEARTID при создании потока).
        // А спин лочка на работу ядра никак не влияет.
        if ((atomic_load_explicit(&th->tid, memory_order_relaxed) == (int)tid))
        {
            spin_unlock(&threads_lock);
            return th;
        }
    }
    spin_unlock(&threads_lock);

    return NULL;
}

/* ---------------- resourse release ---------------- */

static void stack_release(struct mythread *th)
{
    // Надобно, что бы одновременные join не устраивали гонок.
    if (atomic_exchange(&th->released, 1))
        return;

    munmap(th->mmap_base, th->mmap_size - th->tcb_size);
}

// А вот эта функция вообще лишняя. Всю ее логику можно в stack_release()
// засунуть. Раньше логика в таком разделении была, но потом
// код поменял, а это не поменял.
static void tcb_release(struct mythread *th)
{
    thread_remove(th);

    munmap(th->tcb_base, th->tcb_size);
}

/* ---------------- func wrapper ---------------- */

static int thread_start_wrapper(void *p)
{
    struct mythread *th = p;

    void *retval = th->start_routine(th->arg);

    mythread_exit(retval);

    syscall(SYS_exit, 0); // dead code
}

/* ---------------- public interface ---------------- */

// [guard|stack|TCB] = 4 KiB + 8 MiB. TCB included in stack (older 4 KiB addresses)
int mythread_create(mythread_t *restrict thread, void *(*start_routine)(void *), void *restrict arg)
{
    if (thread == NULL || start_routine == NULL)
        return MYTHREAD_EINVAL;

    // Здесь гонка. Не критично, но по хорошему нужен атомик.
    if (page_size == (size_t)(-1))
        page_size = (size_t)sysconf(_SC_PAGE_SIZE);

    if (page_size == (size_t)(-1))
        return MYTHREAD_EINVAL;
    if (MYTHREAD_STACK_SIZE <= 2 * page_size)
        return MYTHREAD_EINVAL;

    size_t tcb_size = page_size;       // tcb_size must be multiple of page_size
    size_t prot_page_size = page_size; // prot_page_size must be multiple of page_size
    size_t stack_size = ((MYTHREAD_STACK_SIZE + page_size - 1) & ~(page_size - 1)) - tcb_size;
    size_t total_map_size = stack_size + tcb_size + prot_page_size;

    void *mmap_base = mmap(NULL, total_map_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (mmap_base == MAP_FAILED)
        return errno == ENOMEM ? MYTHREAD_ENOMEM : MYTHREAD_EAGAIN;

    void *usable_base = (char *)mmap_base + prot_page_size;
    if (mprotect(usable_base, stack_size + tcb_size, PROT_READ | PROT_WRITE) != 0)
    {
        int code = errno == ENOMEM ? MYTHREAD_ENOMEM : MYTHREAD_EINVAL;
        munmap(mmap_base, total_map_size);
        return code;
    }

    void *tcb_base = (char *)usable_base + stack_size;
    struct mythread *new_thread = (struct mythread *)tcb_base;
    // Здесь и везде до thread_add(new_thread); атомарность не нужна,
    // ибо создаваемый поток пока не доступен для работы остальным потокам.
    // Можно было бы воткнуть atomic_init() вместо atomic_store().
    atomic_store(&new_thread->state, MYTHREAD_STATE_CREATED);
    new_thread->stack_base = usable_base;
    new_thread->stack_size = stack_size;
    new_thread->mmap_base = mmap_base;
    new_thread->mmap_size = total_map_size;
    new_thread->tcb_base = tcb_base;
    new_thread->tcb_size = tcb_size;
    new_thread->arg = arg;
    new_thread->start_routine = start_routine;
    atomic_store(&new_thread->released, 0);

    atomic_store(&new_thread->tid, 0);
    thread_add(new_thread);
    unsigned clone_thread_flags = CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM | CLONE_PARENT_SETTID | CLONE_CHILD_CLEARTID;

    atomic_store(&new_thread->state, MYTHREAD_STATE_JOINABLE);

    pid_t tid = clone(thread_start_wrapper, tcb_base, clone_thread_flags, new_thread, &new_thread->tid, NULL, &new_thread->tid);
    if (tid < 0)
    {
        atomic_store(&new_thread->tid, 0);
        thread_remove(new_thread);
        munmap(mmap_base, total_map_size);
        switch (errno)
        {
        case ENOMEM:
            return MYTHREAD_ENOMEM;
        case EINVAL:
            return MYTHREAD_EINVAL;
        default:
            return MYTHREAD_EAGAIN;
        }
    }

    *thread = new_thread;
    return MYTHREAD_SUCCESS;
}

_Noreturn void mythread_exit(void *retval)
{
    mythread_t th = mythread_self();
    if (th == NULL) // main thread created by pthread lib
        syscall(SYS_exit_group, 0);

    th->retval = retval;
    // Здесь можно было бы memory_order_release юзнуть
    atomic_store(&th->state, MYTHREAD_STATE_EXITED);

    for (;;)
        syscall(SYS_exit, 0);
}

int mythread_join(mythread_t thread, void **retval)
{
    if (thread == NULL)
        return MYTHREAD_EINVAL;
    if (thread == mythread_self())
        return MYTHREAD_EDEADLK;

    // Цикл нужен для перепроверки, ибо как упоминал в README.md у нас футекс имеет
    // ложные пробуждения по стандарту линукса (и гонки захватов, хотя конкретно здесь
    // они не актуальны, ядро только 1 будит)
    for (;;)
    {
        // Здесь acquire, что бы проверка if (tid == 0) не вылезла до атомарной загрузки этого
        // самого tid и не сработала на ложных данных
        int tid = atomic_load_explicit(&thread->tid, memory_order_acquire);
        if (tid == 0) // Ядро ставит потоку tid==0 при уничтожении
            break;
        // futex_wake в моей программе нет, так как пробуждением занимается само ядро
        // ибо я же передал флаг CLONE_CHILD_CLEARTID при создании потока.
        // Но есть косяк - ядро делает FUTEX_WAKE только для одного ждущего потока...
        // Подробнее в README.md объяснил.
        futex_wait(&thread->tid, tid);
    }

    // acquire по той же причине, что и 10-ю строками выше.
    // Чтоб проверка не вылазила за load атомарный.
    int state = atomic_load_explicit(&thread->state, memory_order_acquire);

    int rc = MYTHREAD_SUCCESS;
    if (state != MYTHREAD_STATE_EXITED)
    {
        rc = MYTHREAD_ESRCH; // thread was killed by a signal => no retval avail.
    }
    else if (retval != NULL)
    {
        *retval = thread->retval;
    }

    stack_release(thread); // guard + stack
    tcb_release(thread);   // TCB page
    return rc;
}

mythread_t mythread_self(void)
{
    return thread_find(syscall(SYS_gettid));
}

const char *mythread_strerror(int code)
{
    switch (code)
    {
    case MYTHREAD_SUCCESS:
        return "success call";
    case MYTHREAD_ENOMEM:
        return "can not allocate memory (memory overflow?)";
    case MYTHREAD_EINVAL:
        return "incorrect arguments";
    case MYTHREAD_EAGAIN:
        return "clone can not create thread (resource limit?)";
    case MYTHREAD_EDEADLK:
        return "deadlock: attempt to join the calling thread itself";
    case MYTHREAD_ESRCH:
        return "thread terminated by a signal (no retval)";
    default:
        return "unknown error";
    }
}