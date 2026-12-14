#include "blocking_queue_c.h"
#include "BlockingQueue.h"

struct BlockingQueueC
{
	BlockingQueue<void*> queue;
};

BlockingQueueC_t *blocking_queue_create(void)
{
	return new BlockingQueueC();
}

void blocking_queue_destroy(BlockingQueueC_t *q)
{
	delete q;
}

bool blocking_queue_push(BlockingQueueC_t *q, void *item)
{
	if(q == NULL)
	{
		return false;
	}

	q->queue.push(item);

	return true;
}

bool blocking_queue_pop(BlockingQueueC_t *q, void **out)
{
	if(q == NULL || out == NULL)
	{
		return false;
	}

	return q->queue.pop(*out);
}

bool blocking_queue_pop_for(BlockingQueueC_t *q, void **out, int timeout_ms)
{
	if(q == NULL || out == NULL)
	{
		return false;
	}

	return q->queue.pop_for(*out, timeout_ms);
}

bool blocking_queue_try_pop(BlockingQueueC_t *q, void **out)
{
	if(q == NULL || out == NULL)
	{
		return false;
	}

	return q->queue.try_pop(*out);
}

void blocking_queue_shutdown(BlockingQueueC_t *q)
{
	if(q == NULL)
	{
		return;
	}

	q->queue.shutdown();
}

bool blocking_queue_is_stopped(BlockingQueueC_t *q)
{
	if(q == NULL)
	{
		return false;
	}

	return q->queue.is_stopped();
}

bool blocking_queue_empty(BlockingQueueC_t *q)
{
	if(q == NULL)
	{
		return false;
	}

	return q->queue.empty();
}

size_t blocking_queue_size(BlockingQueueC_t *q)
{
	if(q == NULL)
	{
		return 0;
	}

	return q->queue.size();
}
