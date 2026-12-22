#ifndef CORE_KERNEL_SEMAPHORE_H
#define CORE_KERNEL_SEMAPHORE_H

/* What create_semaphore takes. The code here sets max_count and init_count, and some of it option, always to 0. */
typedef struct SemaParam {
    int count;
    int max_count;
    int init_count;
    int wait_threads;
    unsigned int attr;
    unsigned int option;
} SemaParam;

#endif /* CORE_KERNEL_SEMAPHORE_H */
