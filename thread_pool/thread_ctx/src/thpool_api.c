#include "thpool_api.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "thpool_debug.h"

/**
 * thpool_create_wor() - API to create work object
 * @func - Job API
 * @arg: Job argument
 *
 * Return: struct thpool_task object on success
 */
static struct thpool_task *thpool_create_work(thread_func_t func, void *arg)
{
	struct thpool_task *work;

	work = (struct thpool_task*)malloc(sizeof(struct thpool_task));
	if (!work) {
		thrd_pool_err("Enable to allocate work variable");
		return NULL;
	}

	work->func = func;
	work->arg = arg;
	work->next = NULL;



	return work;
}

void thpool_set_work(thpool_t *thpool, thread_func_t func, void *arg)
{
	struct thpool_task *work, *thwork;

	work = thpool_create_work(func, arg);
	if (!work) {
		thrd_pool_err("Unable to create work");
		return;
	}

	pthread_mutex_lock(&thpool->lock);
	/*
	 * if the work queue is empty, add the work at
	 * the begining of the queue
	 */
	if (!thpool->task) {
		thpool->task = work;
	} else {
		thwork = thpool->task;
		/* 
		 * if queue is not empty, add the work at
		 * the end of the queue
		 */
		while (thwork->next)
			thwork = thwork->next;
	
		thwork->next = work;
	}

	pthread_cond_signal(&thpool->cond);
	pthread_mutex_unlock(&thpool->lock);
}

/**
 * thpool_destroy_work() - API to destroy the work object
 * @task: Pointer to the work object
 *
 * Return: None
 */
static void thpool_destroy_work(struct thpool_task *task)
{
	if (!task)
		return;

	free(task);
}

/**
 * thpool_destroy_work_queue() - API to flush the job queue
 * @thpool: Pointer to thread pool
 *
 * Return: None
 */
static void thpool_destroy_work_queue(thpool_t *thpool)
{
	struct thpool_task *task, *next_task;

	task = thpool->task;

	if (!task) {
	//	thrd_pool_info("Job queue empty. No further operation required");
		return;
	}

	while(task) {
		next_task = task->next;
		thpool_destroy_work(task);
		task = next_task;
	}
}

struct thpool_task *thpool_get_work(thpool_t *thpool)
{
	struct thpool_task *work;

	if (!thpool->task)
		return NULL;

	work = thpool->task;
	thpool->task = work->next;

	return work;
}

/**
 * thpool_worker() - Worker thread API
 * @arg: Worker thread argument
 *
 * Return: void pointer
 */
static void *thpool_worker(void *arg)
{
	thpool_t *thpool = arg;
	struct thpool_task *task;
	
	while (1) {
		pthread_mutex_lock(&thpool->lock);
		/*
		 * check whether worker queue is empty 
		 * and shutdown flag is enabled
		 */
		while (thpool->task == NULL && !thpool->shutdown)
			pthread_cond_wait(&thpool->cond, &thpool->lock);

		/*
		 * Enabling the shutdown flag results in
		 * termination of worker thread
		 */
		if (thpool->shutdown) {
			thpool->thread_count--;
			pthread_cond_signal(&thpool->cond);
			pthread_mutex_unlock(&thpool->lock);
			break;
		}

		task = thpool_get_work(thpool);
		if (task)
			thpool->count++;

		pthread_mutex_unlock(&thpool->lock);

		if (task) {
			task->func(task->arg);
			thpool_destroy_work(task);
		}

		pthread_mutex_lock(&thpool->lock);
		if (task)
			thpool->count--;

		
		/**
		 * check the below condition to signal a thread
		 * 1. is the shuitdown flag enabled
		 * 2. check whether the thread count is zero
		 * 3. check whether the task queue is empty
		 */
		if (!thpool->shutdown &&
		    thpool->count == 0 &&
		    thpool->task == NULL)
			pthread_cond_broadcast(&thpool->cond);
		pthread_mutex_unlock(&thpool->lock);

	}
	return NULL;
}

thpool_t *thpool_init(int queue_size)
{
	thpool_t *thpool;
	pthread_t thread;

	thpool = (thpool_t *)malloc(sizeof(thpool_t));
	if (!thpool)
		return NULL;

	/*  Initializing the thread mutex and conditions */
	pthread_mutex_init(&thpool->lock, NULL);
	pthread_cond_init(&thpool->cond, NULL);

	thpool->queue_size = queue_size;

	for (int i = 0; i < queue_size; i++) {
		if (pthread_create(&thread, NULL, thpool_worker,
				   (void*)thpool) != 0) {
			thrd_pool_err("worker thread creatrion failed");
			return NULL;
		}
		thrd_pool_info("Thread: %lu created", thread);
		pthread_detach(thread);
		thpool->thread_count++;
	}

	thpool->shutdown = 0;

	return thpool;
}

void thpool_wait(thpool_t *thpool)
{
	if (!thpool)
		return;

	pthread_mutex_lock(&thpool->lock);

	while (thpool->task != NULL || thpool->count > 0) {
	/**
	 * wait till:
	 * 1. task present in the job queue
	 * 2. shutdown is triggered and worker thread are present
	 * 3. shutdown is not triggered and jobs are present. 
	 */
		pthread_cond_wait(&thpool->cond, &thpool->lock);
	}

	pthread_mutex_unlock(&thpool->lock);
}

void thpool_destroy(thpool_t *thpool)
{
	int retry_count, err;

	if (!thpool)
		return;


	pthread_mutex_lock(&thpool->lock);

	/**
	 * Empty the job queue before terminating
	 * the worker thread
	 */
	thpool_destroy_work_queue(thpool);
	thpool->task = NULL;

	/**
	 * Signal worker thread to shutdown
	 */
	thpool->shutdown = true;	
	pthread_cond_broadcast(&thpool->cond);

	while (thpool->thread_count > 0)
		pthread_cond_wait(&thpool->cond, &thpool->lock);
	
	pthread_mutex_unlock(&thpool->lock);

	while(thpool->thread_count > 0)
		pthread_cond_wait(&thpool->cond, &thpool->lock);

	err = pthread_cond_destroy(&thpool->cond);
		if ((err != 0))
			thrd_pool_err("Unable to destroy the thpool cond, err: %d", err);

	err = pthread_mutex_destroy(&thpool->lock);
	if (err != 0)
		thrd_pool_err("Unable to destroy the thpool mutex, err: %d", err);

	free(thpool);
}

