#ifndef __THPOOL_API_H__
#define __THPOOL_API_H__

#include <pthread.h>


typedef void (*thread_func_t)(void *arg);

/*
 * struct thpool_task - structure representing worker function
 * @func: worker thread function
 * @arg: worker function arguement
 */
struct thpool_task {
	thread_func_t func;
	void *arg;
	struct thpool_task *next;
};

/*
 * struct thpool_t - structure representing the thread pool
 * @lock: Mutex lock
 * @thread: Pthread Id
 * @cond: Pthread conditional variable
 * @work cond: Pthread condition variable for work
 * @task: Worker function queue
 * @head: Head of the queue
 * @tail: Tail of the queue
 * @queue_size: queue size
 * @count: Current work count. It should not exceed the queue_size
 * @thread_count: Current thread count
 * @work_count: Job count
 * @shutdown: Shutdown flag indicating the thread to exit
 */
typedef struct {
	pthread_mutex_t lock;
	pthread_mutex_t work_lock;
	pthread_t *thread;
	pthread_cond_t cond;
	pthread_cond_t work_cond;
	struct thpool_task *task;
	int queue_size;
	int count;
	int thread_count;
	int work_count;
	int shutdown;
}thpool_t;

/**
 * thpool_init() - Intialize the thread pool
 * @queue_size: Maximum number of allowed worker thread
 *
 * Return: On success, returns the thpool pointer.
 * 	   Return NULL on failure
 */
thpool_t *thpool_init(int queue_size);

/**
 * thpool_destroy() - Deinitialize the thread pool
 * @thpool: Pointer to the thread pool
 *
 * Return: None
 */
void thpool_destroy(thpool_t *thpool);

/**
 * thpool_set_work() - Create work for worker thread to process
 * @thpool: Pointer to the thread pool
 * @func: Worker function
 * @arg: Function arguement
 *
 * Return: None
 */
void thpool_set_work(thpool_t *thpool,
		     thread_func_t func, void *arg);

/**
 * thpool_set_work() - Set the work to the work queue
 * @thpool: Pointer to thread pool
 * @func: Job function
 * @arg: Arguemnt to the job function
 *
 * Return: None
 */
void thpool_set_work(thpool_t *thpool, thread_func_t func, void *arg);

/**
 * thpool_wait() - API to wait till all the process is completed.
 * @thpool: Pointer to thread pool
 *
 * Return: None
 */
void thpool_wait(thpool_t *thpool);

/**
 * thpool_get_task() - API to fetch job from the queue
 * @thpool: Pointer to the thread pool
 *
 * Return: On success, returns the Job task in front of the quueu
 */
struct thpool_task *thpool_get_work(thpool_t *thpool);
#endif
