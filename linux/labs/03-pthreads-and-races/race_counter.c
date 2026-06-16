#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define THREAD_COUNT 2
#define INCREMENTS_PER_THREAD 100000

static int g_counter;
static pthread_mutex_t g_count_mutex = PTHREAD_MUTEX_INITIALIZER;

static void *counter_thread(void *arg)
{
    const char *name = arg;
    unsigned int local_count = 0;

    for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        /*
         * local_count is private to this thread's stack. No other thread has
         * access to it, so this increment does not need a mutex.
         */
        ++local_count;
    }

    /*
     * Publish this thread's local result to the shared counter.
     *
     * g_counter += local_count is still a read-modify-write sequence on shared
     * state, so the mutex is required here.
     */
    pthread_mutex_lock(&g_count_mutex);
    g_counter += local_count;
    pthread_mutex_unlock(&g_count_mutex);

    printf("%s finished\n", name);
    return NULL;
}

static int create_thread(pthread_t *thread, const char *name)
{
    int rc = pthread_create(thread, NULL, counter_thread, (void *)name);

    if (rc != 0) {
        fprintf(stderr, "pthread_create(%s) failed: %s\n", name, strerror(rc));
        return -1;
    }

    return 0;
}

static int join_thread(pthread_t thread, const char *name)
{
    int rc = pthread_join(thread, NULL);

    if (rc != 0) {
        fprintf(stderr, "pthread_join(%s) failed: %s\n", name, strerror(rc));
        return -1;
    }

    return 0;
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];
    const int expected = THREAD_COUNT * INCREMENTS_PER_THREAD;

    if (create_thread(&threads[0], "counter-a") == -1) {
        return 1;
    }

    if (create_thread(&threads[1], "counter-b") == -1) {
        join_thread(threads[0], "counter-a");
        return 1;
    }

    if (join_thread(threads[0], "counter-a") == -1) {
        join_thread(threads[1], "counter-b");
        return 1;
    }

    if (join_thread(threads[1], "counter-b") == -1) {
        return 1;
    }

    printf("expected counter=%d\n", expected);
    printf("actual counter=%d\n", g_counter);

    if (g_counter != expected) {
        printf("lost updates observed\n");
    } else {
        printf("Counter is now protected by the mutex.\n");
    }

    return 0;
}
