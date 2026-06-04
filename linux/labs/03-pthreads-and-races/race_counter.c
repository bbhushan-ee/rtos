#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define THREAD_COUNT 2
#define INCREMENTS_PER_THREAD 100000

/*
 * Deliberately shared mutable state.
 *
 * This example is intentionally wrong: both threads update g_counter without a
 * mutex or atomic operation. ThreadSanitizer should report a data race here
 * when it can run in the environment.
 */
static int g_counter;

static void *counter_thread(void *arg)
{
    const char *name = arg;

    for (int i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        /*
         * g_counter++ looks like one operation in C, but it is a read-modify-
         * write sequence:
         *
         *   load g_counter
         *   add 1
         *   store g_counter
         *
         * If two threads do this at the same time, one update can overwrite
         * the other. That is the data race.
         */
        ++g_counter;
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
        printf("race not visible in this run, but the code is still wrong\n");
    }

    return 0;
}
