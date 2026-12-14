/*
 * BlockingQueue C 接口测试示例
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include "blocking_queue_c.h"

#define ITEM_COUNT      1000
#define TIMEOUT_MS      100

typedef struct
{
	BlockingQueueC_t *queue;
	int               pushed;
} Producer_t;

typedef struct
{
	BlockingQueueC_t *queue;
	int               popped;
	long              sum;
} Consumer_t;

static void *producer_thread(void *arg)
{
	Producer_t *producer = (Producer_t *)arg;
	int i;

	for(i = 1; i <= ITEM_COUNT; i++)
	{
		if(!blocking_queue_push(producer->queue, (void *)(intptr_t)i))
		{
			break;
		}
		producer->pushed++;
	}

	return NULL;
}

static void *consumer_thread(void *arg)
{
	Consumer_t *consumer = (Consumer_t *)arg;
	void *item = NULL;

	while(blocking_queue_pop(consumer->queue, &item))
	{
		consumer->popped++;
		consumer->sum += (long)(intptr_t)item;
	}

	return NULL;
}

static long elapsed_ms(struct timespec start, struct timespec end)
{
	return (end.tv_sec - start.tv_sec) * 1000L + (end.tv_nsec - start.tv_nsec) / 1000000L;
}

//  生产者/消费者：消费者阻塞取，队列耗尽后 shutdown 唤醒并退出。
static int test_producer_consumer(void)
{
	BlockingQueueC_t *queue = NULL;
	pthread_t producer_tid;
	pthread_t consumer_tid;
	Producer_t producer;
	Consumer_t consumer;
	long expected = (long)ITEM_COUNT * (ITEM_COUNT + 1) / 2;
	int failed = 0;
	int ret;

	queue = blocking_queue_create();
	if(queue == NULL)
	{
		printf("[FAIL] create queue\n");
		return 1;
	}

	producer.queue = queue;
	producer.pushed = 0;
	consumer.queue = queue;
	consumer.popped = 0;
	consumer.sum = 0;

	ret = pthread_create(&consumer_tid, NULL, consumer_thread, &consumer);
	if(ret != 0)
	{
		printf("[FAIL] pthread_create consumer: %d\n", ret);
		blocking_queue_destroy(queue);
		return 1;
	}

	ret = pthread_create(&producer_tid, NULL, producer_thread, &producer);
	if(ret != 0)
	{
		printf("[FAIL] pthread_create producer: %d\n", ret);
		blocking_queue_shutdown(queue);
		pthread_join(consumer_tid, NULL);
		blocking_queue_destroy(queue);
		return 1;
	}

	pthread_join(producer_tid, NULL);
	blocking_queue_shutdown(queue);
	pthread_join(consumer_tid, NULL);

	printf("pushed=%d popped=%d sum=%ld expected=%ld\n", producer.pushed, consumer.popped, consumer.sum, expected);

	if(producer.pushed != ITEM_COUNT || consumer.popped != ITEM_COUNT || consumer.sum != expected)
	{
		printf("[FAIL] producer/consumer result\n");
		failed = 1;
	}

	if(!blocking_queue_is_stopped(queue) || !blocking_queue_empty(queue) || blocking_queue_size(queue) != 0)
	{
		printf("[FAIL] queue state after shutdown\n");
		failed = 1;
	}

	blocking_queue_destroy(queue);

	return failed;
}

//  超时取、非阻塞取与队列状态。
static int test_timeout_and_try_pop(void)
{
	BlockingQueueC_t *queue = NULL;
	struct timespec start;
	struct timespec end;
	void *item = NULL;
	int failed = 0;

	queue = blocking_queue_create();
	if(queue == NULL)
	{
		printf("[FAIL] create queue\n");
		return 1;
	}

	clock_gettime(CLOCK_MONOTONIC, &start);
	if(blocking_queue_pop_for(queue, &item, TIMEOUT_MS))
	{
		printf("[FAIL] pop_for should timeout\n");
		failed = 1;
	}
	clock_gettime(CLOCK_MONOTONIC, &end);
	printf("pop_for timeout elapsed=%ldms\n", elapsed_ms(start, end));

	if(blocking_queue_try_pop(queue, &item))
	{
		printf("[FAIL] try_pop on empty queue\n");
		failed = 1;
	}

	if(!blocking_queue_push(queue, (void *)(intptr_t)42))
	{
		printf("[FAIL] push\n");
		failed = 1;
	}

	if(!blocking_queue_try_pop(queue, &item) || (intptr_t)item != 42)
	{
		printf("[FAIL] try_pop after push\n");
		failed = 1;
	}

	if(!blocking_queue_empty(queue) || blocking_queue_size(queue) != 0 || blocking_queue_is_stopped(queue))
	{
		printf("[FAIL] queue state\n");
		failed = 1;
	}

	blocking_queue_destroy(queue);

	return failed;
}

int main(void)
{
	int failed = 0;

	failed |= test_producer_consumer();
	failed |= test_timeout_and_try_pop();

	if(failed == 0)
	{
		printf("ALL TESTS PASSED\n");
	}
	else
	{
		printf("TEST FAILED\n");
	}

	return failed;
}
