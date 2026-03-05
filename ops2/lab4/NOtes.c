//THe mutex : 
pthread_mutexattr_t attr;
pthread_mutexattr_init(&attr);
pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED); // basic initialization schema 
pthread_mutex_init(&sharedData->mxSorted, &attr);
// The Cond Variable
pthread_condattr_init(&attr)
pthread_condattr_setpshared(&attr, PTHREAD_PROCESS_SHARED)
pthread_condattr_getpshared(&attr, &pshared) // pshared is the variable
pthread_condattr_destroy(&attr)
// the barrier 
pthread_barrierattr_init(&attr)
pthread_barrierattr_setpshared(&attr, PTHREAD_PROCESS_SHARED)
pthread_barrier_init(&barrier, &attr, NUM_THREADS)
pthread_barrier_init(barrier, &attr, NUM_PROCESSES)
pthread_barrier_wait(barrier);
// the semaphores 
semaphore = sem_open("/mysemaphore", O_CREAT, 0644, 1);
sem_wait(semaphore);
sem_post(semaphore);
// https://github.com/michau-s/OPS2-L3-Consultations/blob/0e04bf01c2c6a88679161037df350892400d2771/sop2-7/src/sop-shop.c