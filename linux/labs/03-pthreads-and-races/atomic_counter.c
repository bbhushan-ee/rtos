#define _POSIX_C_SOURCE 200809L

#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define THREAD_COUNT 2
#define INCREMENTS_PER_THREAD 100000

static atomic_int g_counter;

static void *counter_thread(void *arg)
{
    const char *name = arg;

    for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        /*
         * This is one atomic read-modify-write operation.
         *
         * No mutex is needed for this simple counter because the atomic object
         * itself provides the synchronization needed to avoid lost updates.
         */
        atomic_fetch_add_explicit(&g_counter, 1, memory_order_relaxed);
    }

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
    int actual;

    atomic_init(&g_counter, 0);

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

    actual = atomic_load_explicit(&g_counter, memory_order_relaxed);

    printf("expected counter=%d\n", expected);
    printf("actual counter=%d\n", actual);

    if (actual != expected) {
        printf("unexpected atomic counter mismatch\n");
        return 1;
    }

    printf("counter protected by C11 atomic read-modify-write\n");
    return 0;
}
