#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define QUEUE_CAPACITY 4
#define ITEM_COUNT 16

/*
 * One shared bounded queue object.
 *
 * Producer and consumer threads both receive a pointer to this same object.
 * That means the fields below are shared mutable state and must be protected.
 */
struct bounded_queue {
    /*
     * Fixed-size ring buffer storage.
     *
     * This is like the storage inside a FreeRTOS queue, except here we manage
     * the indexes and synchronization ourselves.
     */
    int items[QUEUE_CAPACITY];

    /*
     * head:
     *   index where the consumer reads the next item.
     *
     * tail:
     *   index where the producer writes the next item.
     *
     * count:
     *   number of valid items currently stored in the queue.
     */
    size_t head;
    size_t tail;
    size_t count;

    /*
     * Shutdown flag.
     *
     * done == 0:
     *   producer may still add more items.
     *
     * done != 0:
     *   producer has finished. Consumer should exit after draining all queued
     *   items.
     */
    bool done;

    /*
     * mutex protects all queue state above:
     *   items, head, tail, count, done.
     *
     * A condition variable does not protect data. It only gives a thread a
     * place to sleep until some state may have changed.
     */
    pthread_mutex_t mutex;

    /*
     * not_empty:
     *   consumer waits here when count == 0 and producer is not done.
     *
     * not_full:
     *   producer waits here when count == QUEUE_CAPACITY.
     */
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
};

static void queue_init(struct bounded_queue *queue)
{
    /*
     * Initial ring-buffer state:
     *
     * head == tail == 0 and count == 0 means the queue is empty.
     */
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    queue->done = false;

    /*
     * Initialize pthread synchronization objects before any thread can use
     * them.
     */
    pthread_mutex_init(&queue->mutex, NULL);
    pthread_cond_init(&queue->not_empty, NULL);
    pthread_cond_init(&queue->not_full, NULL);
}

static void queue_destroy(struct bounded_queue *queue)
{
    /*
     * Destroy synchronization objects after all producer/consumer threads have
     * stopped using the queue.
     */
    pthread_cond_destroy(&queue->not_full);
    pthread_cond_destroy(&queue->not_empty);
    pthread_mutex_destroy(&queue->mutex);
}

static void queue_push(struct bounded_queue *queue, int item)
{
    /*
     * Lock before checking or modifying shared queue state.
     */
    pthread_mutex_lock(&queue->mutex);

    /*
     * Wait while the queue is full.
     *
     * pthread_cond_wait() temporarily unlocks the mutex while sleeping. When it
     * returns, the mutex is locked again.
     *
     * Use while, not if, because waking means "the condition may have changed",
     * not "space is definitely available".
     */
    while (queue->count == QUEUE_CAPACITY) {
        pthread_cond_wait(&queue->not_full, &queue->mutex);
    }

    /*
     * There is at least one free slot.
     *
     * Store the item at tail, move tail forward with wraparound, then update
     * count while still holding the mutex.
     */
    queue->items[queue->tail] = item;
    queue->tail = (queue->tail + 1U) % QUEUE_CAPACITY;
    ++queue->count;

    /*
     * The queue is now not empty, so wake one waiting consumer if there is one.
     * signal wakes one waiter; that is enough because one item was added.
     */
    pthread_cond_signal(&queue->not_empty);

    /*
     * Release the queue state so another thread can inspect or modify it.
     */
    pthread_mutex_unlock(&queue->mutex);
}

static int queue_pop(struct bounded_queue *queue, int *item)
{
    /*
     * Lock before checking count/done or removing an item.
     */
    pthread_mutex_lock(&queue->mutex);

    /*
     * Wait while there is no item to consume and the producer is not finished.
     *
     * If done becomes true, the consumer must wake up even if the queue is
     * empty so it can exit cleanly.
     */
    while ((queue->count == 0U) && !queue->done) {
        pthread_cond_wait(&queue->not_empty, &queue->mutex);
    }

    /*
     * Empty and done means no more items will ever arrive.
     *
     * Return 0 so the consumer thread can stop its loop.
     */
    if ((queue->count == 0U) && queue->done) {
        pthread_mutex_unlock(&queue->mutex);
        return 0;
    }

    /*
     * There is at least one item.
     *
     * Read from head, move head forward with wraparound, then decrement count.
     */
    *item = queue->items[queue->head];
    queue->head = (queue->head + 1U) % QUEUE_CAPACITY;
    --queue->count;

    /*
     * The queue is now not full, so wake one waiting producer if there is one.
     * signal wakes one waiter; that is enough because one slot was freed.
     */
    pthread_cond_signal(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
    return 1;
}

static void queue_mark_done(struct bounded_queue *queue)
{
    /*
     * Marking done changes shared state, so it is protected by the mutex.
     */
    pthread_mutex_lock(&queue->mutex);
    queue->done = true;

    /*
     * done is a global shutdown state. If there were multiple consumers, every
     * consumer waiting on not_empty would need to wake, re-check done, and exit
     * if no items remain. That is why broadcast is used instead of signal here.
     */
    pthread_cond_broadcast(&queue->not_empty);
    pthread_mutex_unlock(&queue->mutex);
}

static void *producer_thread(void *arg)
{
    /*
     * pthread_create() passes one void * argument to the thread function.
     * main() passes &queue, so cast it back to the queue type.
     */
    struct bounded_queue *queue = arg;

    /*
     * Produce a known sequence so the consumer can verify the final sum.
     */
    for (int i = 1; i <= ITEM_COUNT; ++i) {
        queue_push(queue, i);
        printf("produced %d\n", i);
    }

    /*
     * Tell the consumer that no more items will be produced.
     */
    queue_mark_done(queue);
    return NULL;
}

static void *consumer_thread(void *arg)
{
    /*
     * The consumer receives the same shared queue pointer as the producer.
     */
    struct bounded_queue *queue = arg;
    int item;
    int sum = 0;

    /*
     * queue_pop() returns:
     *   1 -> an item was popped
     *   0 -> queue is empty and producer is done
     */
    while (queue_pop(queue, &item) != 0) {
        sum += item;
        printf("consumed %d, sum=%d\n", item, sum);
    }

    /*
     * For items 1 through 16, expected sum is 136.
     */
    printf("consumer done, final sum=%d\n", sum);
    return NULL;
}

static int join_thread(pthread_t thread, const char *name)
{
    /*
     * pthread_join() waits until a thread function returns.
     *
     * main() must join producer and consumer before destroying the queue,
     * because those threads borrow a pointer to queue storage owned by main().
     */
    int rc = pthread_join(thread, NULL);

    if (rc != 0) {
        fprintf(stderr, "pthread_join(%s) failed: %s\n", name, strerror(rc));
        return -1;
    }

    return 0;
}

int main(void)
{
    /*
     * queue lives on main's stack. Producer and consumer receive pointers to
     * it, so main must keep it alive until both threads have stopped.
     */
    struct bounded_queue queue;
    pthread_t producer;
    pthread_t consumer;
    int rc;

    queue_init(&queue);

    rc = pthread_create(&producer, NULL, producer_thread, &queue);
    if (rc != 0) {
        fprintf(stderr, "pthread_create(producer) failed: %s\n", strerror(rc));
        queue_destroy(&queue);
        return 1;
    }

    /*
     * Start the consumer after the producer. Scheduling is still up to Linux:
     * either thread may actually run first after creation.
     */
    rc = pthread_create(&consumer, NULL, consumer_thread, &queue);
    if (rc != 0) {
        fprintf(stderr, "pthread_create(consumer) failed: %s\n", strerror(rc));
        /*
         * If consumer creation fails, still let the producer finish cleanly.
         */
        queue_mark_done(&queue);
        join_thread(producer, "producer");
        queue_destroy(&queue);
        return 1;
    }

    /*
     * Wait for producer to finish. If this fails, request shutdown and still
     * try to join the consumer so queue cleanup is not racing live threads.
     */
    if (join_thread(producer, "producer") == -1) {
        queue_mark_done(&queue);
        join_thread(consumer, "consumer");
        queue_destroy(&queue);
        return 1;
    }

    /*
     * Wait for consumer to drain remaining items and exit after done.
     */
    if (join_thread(consumer, "consumer") == -1) {
        queue_destroy(&queue);
        return 1;
    }

    /*
     * No thread is using the queue anymore, so synchronization objects can be
     * destroyed safely.
     */
    queue_destroy(&queue);
    return 0;
}
