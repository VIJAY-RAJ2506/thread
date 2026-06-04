#ifndef __THPOOL_DEBUG_H__
#define __THPOOL_DEBUG_H__

#define thrd_pool_debug(fmt, ...) \
	printf("%s %s %s:\033[1:32m[DEBUG]\033[0m" fmt "\n", __DATE__, \
		__TIME__, __func__, ##__VA_ARGS__)

#define thrd_pool_info(fmt, ...) \
	printf("%s %s %s:\033[1:33m[INFO]\033[0m" fmt "\n", __DATE__, \
		__TIME__, __func__, ##__VA_ARGS__)

#define thrd_pool_err(fmt, ...) \
	printf("%s %s %s:\033[1:31m[ERROR]: \033[0m" fmt "\n", __DATE__, \
		__TIME__, __func__, ##__VA_ARGS__)

#endif
