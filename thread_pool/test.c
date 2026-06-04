#include "thpool_api.h"
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>

#define NUM_THREADS 3
#define NUM_ITEMS 100

void worker(void *arg)
{
    int *val = arg;
    int  prev = *val;

    *val += 100;
    printf("worker tid=%ld, old=%d, val=%d\n", pthread_self(), prev, *val);

}

int main(void) {

	thpool_t *thpool;
	int *items;

	items = (int*)calloc(NUM_ITEMS, sizeof(*items));
	if (!items) {
		perror("Unable to allocate memory for items");
		return -1;
	}

	thpool = thpool_init(NUM_THREADS);
	if (!thpool) {
		perror("Unable to allocate thread pool");
		return -1;
	}

	for (int i = 0 ; i < NUM_ITEMS; i++) {
		items[i] = i;
		thpool_set_work(thpool, worker, items+i);
		printf("Item: %d work set \n", items[i]);
	}


	for (int i = 0; i < NUM_ITEMS; i++) {
		printf("item value: %d \n", items[i]);
	}

	thpool_wait(thpool);

	thpool_destroy(thpool);
	free(items);

	return 0;
}
