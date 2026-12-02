#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "my_rand.h"
#include "timer.h"

#ifdef USE_CUSTOM
#include "my_rwlock.h"
typedef My_rwlock Rwlock;
#define RWLOCK_INIT(lock) my_rwlock_init(lock)
#define RWLOCK_DESTROY(lock) my_rwlock_destroy(lock)
#define RWLOCK_RDLOCK(lock) my_rwlock_rdlock(lock)
#define RWLOCK_WRLOCK(lock) my_rwlock_wrlock(lock)
#define RWLOCK_UNLOCK(lock) my_rwlock_unlock(lock)
#else
typedef pthread_rwlock_t Rwlock;
#define RWLOCK_INIT(lock) pthread_rwlock_init(lock, NULL)
#define RWLOCK_DESTROY(lock) pthread_rwlock_destroy(lock)
#define RWLOCK_RDLOCK(lock) pthread_rwlock_rdlock(lock)
#define RWLOCK_WRLOCK(lock) pthread_rwlock_wrlock(lock)
#define RWLOCK_UNLOCK(lock) pthread_rwlock_unlock(lock)
#endif

const int MAX_KEY = 100000000;

struct list_node_s {
   int data;
   struct list_node_s* next;
};

struct list_node_s* head = NULL;
int thread_count;
int total_ops;
double search_percent;
double insert_percent;
Rwlock rwlock;
pthread_mutex_t count_mutex;
int member_count = 0;
int insert_count = 0;
int delete_count = 0;
int found_count = 0;

void Get_input(int* initial_size);
void* Thread_work(void* rank);
int Insert(int value);
int Member(int value);
int Delete(int value);
void Free_list(void);

int main(int argc, char* argv[]) {
   if (argc != 2) {
      printf("Usage: %s thread_count\n", argv[0]);
      return 1;
   }

   thread_count = strtol(argv[1], NULL, 10);

   int initial_size;
   Get_input(&initial_size);

   unsigned seed = 1;
   int inserted = 0;
   int attempts = 0;

   while (inserted < initial_size && attempts < 2*initial_size) {
      int value = my_rand(&seed) % MAX_KEY;
      inserted += Insert(value);
      attempts++;
   }

   printf("Inserted %d keys in empty list\n", inserted);

   pthread_t* thread_handles = malloc(thread_count*sizeof(pthread_t));
   pthread_mutex_init(&count_mutex, NULL);
   RWLOCK_INIT(&rwlock);

   double start, end;
   GET_TIME(start);

   long i;
   for (i = 0; i < thread_count; i++)
      pthread_create(&thread_handles[i], NULL, Thread_work, (void*) i);

   for (i = 0; i < thread_count; i++)
      pthread_join(thread_handles[i], NULL);

   GET_TIME(end);

   printf("Elapsed time = %e seconds\n", end - start);
   printf("Total ops = %d\n", member_count + insert_count + delete_count);
   printf("Member ops = %d\n", member_count);
   printf("Insert ops = %d\n", insert_count);
   printf("Delete ops = %d\n", delete_count);
   printf("Successful searches = %d\n", found_count);

   Free_list();
   RWLOCK_DESTROY(&rwlock);
   pthread_mutex_destroy(&count_mutex);
   free(thread_handles);

   return 0;
}

void Get_input(int* initial_size) {
   printf("How many keys should be inserted in the main thread?\n");
   scanf("%d", initial_size);
   printf("How many ops total should be executed?\n");
   scanf("%d", &total_ops);
   printf("Percent of ops that should be searches? (between 0 and 1)\n");
   scanf("%lf", &search_percent);
   printf("Percent of ops that should be inserts? (between 0 and 1)\n");
   scanf("%lf", &insert_percent);
}

int Insert(int value) {
   struct list_node_s* current = head;
   struct list_node_s* previous = NULL;

   while (current != NULL && current->data < value) {
      previous = current;
      current = current->next;
   }

   if (current != NULL && current->data == value)
      return 0;

   struct list_node_s* node = malloc(sizeof(struct list_node_s));
   node->data = value;
   node->next = current;

   if (previous == NULL)
      head = node;
   else
      previous->next = node;

   return 1;
}

int Member(int value) {
   struct list_node_s* current = head;

   while (current != NULL && current->data < value)
      current = current->next;

   return current != NULL && current->data == value;
}

int Delete(int value) {
   struct list_node_s* current = head;
   struct list_node_s* previous = NULL;

   while (current != NULL && current->data < value) {
      previous = current;
      current = current->next;
   }

   if (current == NULL || current->data != value)
      return 0;

   if (previous == NULL)
      head = current->next;
   else
      previous->next = current->next;

   free(current);
   return 1;
}

void Free_list(void) {
   while (head != NULL) {
      struct list_node_s* node = head;
      head = head->next;
      free(node);
   }
}

void* Thread_work(void* rank) {
   long my_rank = (long) rank;
   unsigned seed = my_rank + 1;
   int ops_per_thread = total_ops/thread_count;
   int my_member_count = 0;
   int my_insert_count = 0;
   int my_delete_count = 0;
   int my_found_count = 0;

   for (int i = 0; i < ops_per_thread; i++) {
      double operation = my_drand(&seed);
      int value = my_rand(&seed) % MAX_KEY;

      if (operation < search_percent) {
         RWLOCK_RDLOCK(&rwlock);
         my_found_count += Member(value);
         RWLOCK_UNLOCK(&rwlock);
         my_member_count++;
      } else if (operation < search_percent + insert_percent) {
         RWLOCK_WRLOCK(&rwlock);
         Insert(value);
         RWLOCK_UNLOCK(&rwlock);
         my_insert_count++;
      } else {
         RWLOCK_WRLOCK(&rwlock);
         Delete(value);
         RWLOCK_UNLOCK(&rwlock);
         my_delete_count++;
      }
   }

   pthread_mutex_lock(&count_mutex);
   member_count += my_member_count;
   insert_count += my_insert_count;
   delete_count += my_delete_count;
   found_count += my_found_count;
   pthread_mutex_unlock(&count_mutex);

   return NULL;
}
