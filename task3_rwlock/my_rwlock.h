#ifndef MY_RWLOCK_H
#define MY_RWLOCK_H

#include <pthread.h>

typedef struct {
   pthread_mutex_t mutex;
   pthread_cond_t readers;
   pthread_cond_t writers;
   int active_readers;
   int waiting_readers;
   int waiting_writers;
   int writer_active;
} My_rwlock;

void my_rwlock_init(My_rwlock* lock);
void my_rwlock_destroy(My_rwlock* lock);
void my_rwlock_rdlock(My_rwlock* lock);
void my_rwlock_wrlock(My_rwlock* lock);
void my_rwlock_unlock(My_rwlock* lock);

#endif
