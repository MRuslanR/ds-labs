#include "my_rwlock.h"

void my_rwlock_init(My_rwlock* lock) {
   pthread_mutex_init(&lock->mutex, NULL);
   pthread_cond_init(&lock->readers, NULL);
   pthread_cond_init(&lock->writers, NULL);
   lock->active_readers = 0;
   lock->waiting_readers = 0;
   lock->waiting_writers = 0;
   lock->writer_active = 0;
}

void my_rwlock_destroy(My_rwlock* lock) {
   pthread_cond_destroy(&lock->readers);
   pthread_cond_destroy(&lock->writers);
   pthread_mutex_destroy(&lock->mutex);
}

void my_rwlock_rdlock(My_rwlock* lock) {
   pthread_mutex_lock(&lock->mutex);

   lock->waiting_readers++;
   while (lock->writer_active || lock->waiting_writers > 0)
      pthread_cond_wait(&lock->readers, &lock->mutex);
   lock->waiting_readers--;

   lock->active_readers++;
   pthread_mutex_unlock(&lock->mutex);
}

void my_rwlock_wrlock(My_rwlock* lock) {
   pthread_mutex_lock(&lock->mutex);

   lock->waiting_writers++;
   while (lock->writer_active || lock->active_readers > 0)
      pthread_cond_wait(&lock->writers, &lock->mutex);
   lock->waiting_writers--;

   lock->writer_active = 1;
   pthread_mutex_unlock(&lock->mutex);
}

void my_rwlock_unlock(My_rwlock* lock) {
   pthread_mutex_lock(&lock->mutex);

   if (lock->writer_active)
      lock->writer_active = 0;
   else
      lock->active_readers--;

   if (lock->waiting_writers > 0) {
      if (lock->active_readers == 0)
         pthread_cond_signal(&lock->writers);
   } else if (lock->waiting_readers > 0) {
      pthread_cond_broadcast(&lock->readers);
   }

   pthread_mutex_unlock(&lock->mutex);
}
