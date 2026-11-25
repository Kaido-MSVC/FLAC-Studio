#pragma once

/*
 * 私有 Windows 執行緒介面。只提供 libFLAC 1.5.0 編碼器使用的子集。
 * 鎖固定為非遞迴獨占模式。呼叫端一律使用預設屬性，不讀取執行緒回傳值。
 */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <errno.h>
#include <process.h>
#include <stdint.h>
#include <stdlib.h>

typedef HANDLE pthread_t;
typedef SRWLOCK pthread_mutex_t;
typedef CONDITION_VARIABLE pthread_cond_t;

struct studio_thread_start {
    void *(*function)(void *);
    void *context;
};

static unsigned __stdcall studio_thread_entry(void *context)
{
    const struct studio_thread_start start = *(struct studio_thread_start *)context;
    free(context);
    (void)start.function(start.context);
    return 0;
}

static inline int pthread_create(pthread_t *thread, const void *attributes,
                                 void *(*function)(void *), void *context)
{
    (void)attributes;
    struct studio_thread_start *start = malloc(sizeof(*start));
    if (!start)
        return ENOMEM;
    start->function = function;
    start->context = context;
    const uintptr_t handle = _beginthreadex(NULL, 0, studio_thread_entry, start, 0, NULL);
    if (!handle) {
        const int code = errno;
        free(start);
        return code ? code : EAGAIN;
    }
    *thread = (HANDLE)handle;
    return 0;
}

static inline int pthread_join(pthread_t thread, void **result)
{
    (void)result;
    if (WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0 || !CloseHandle(thread))
        abort();
    return 0;
}

static inline int pthread_mutex_init(pthread_mutex_t *mutex, const void *attributes)
{
    (void)attributes;
    InitializeSRWLock(mutex);
    return 0;
}

static inline int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    (void)mutex;
    return 0;
}

static inline int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    AcquireSRWLockExclusive(mutex);
    return 0;
}

static inline int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    return TryAcquireSRWLockExclusive(mutex) ? 0 : EBUSY;
}

static inline int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    ReleaseSRWLockExclusive(mutex);
    return 0;
}

static inline int pthread_cond_init(pthread_cond_t *condition, const void *attributes)
{
    (void)attributes;
    InitializeConditionVariable(condition);
    return 0;
}

static inline int pthread_cond_destroy(pthread_cond_t *condition)
{
    (void)condition;
    return 0;
}

static inline int pthread_cond_wait(pthread_cond_t *condition, pthread_mutex_t *mutex)
{
    if (!SleepConditionVariableSRW(condition, mutex, INFINITE, 0))
        abort();
    return 0;
}

static inline int pthread_cond_signal(pthread_cond_t *condition)
{
    WakeConditionVariable(condition);
    return 0;
}

static inline int pthread_cond_broadcast(pthread_cond_t *condition)
{
    WakeAllConditionVariable(condition);
    return 0;
}
