/*
 * BlockingQueue 的 C 接口：内部由 C++ 实现（BlockingQueue<void*>），
 * C 与 C++ 均可包含本头文件调用。
 */

#ifndef BLOCKING_QUEUE_C_H
#define BLOCKING_QUEUE_C_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BlockingQueueC BlockingQueueC_t;

//  创建队列，失败返回 NULL。
BlockingQueueC_t *blocking_queue_create(void);

//  销毁队列；调用前必须已停止并 join 所有使用该队列的线程。
void blocking_queue_destroy(BlockingQueueC_t *q);

//  入队，元素所有权归调用方，队列不负责释放。成功返回 true。
bool blocking_queue_push(BlockingQueueC_t *q, void *item);

//  阻塞取：有数据返回 true；已停止且空返回 false。
bool blocking_queue_pop(BlockingQueueC_t *q, void **out);

//  超时取：取到返回 true；超时或已停止且空返回 false。
bool blocking_queue_pop_for(BlockingQueueC_t *q, void **out, int timeout_ms);

//  非阻塞取：有数据返回 true；空返回 false。
bool blocking_queue_try_pop(BlockingQueueC_t *q, void **out);

//  停止队列：唤醒所有等待者，之后取数据在队列耗尽后返回 false。
void blocking_queue_shutdown(BlockingQueueC_t *q);

bool blocking_queue_is_stopped(BlockingQueueC_t *q);
bool blocking_queue_empty(BlockingQueueC_t *q);
size_t blocking_queue_size(BlockingQueueC_t *q);

#ifdef __cplusplus
}
#endif

#endif
