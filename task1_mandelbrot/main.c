#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "timer.h"

#define MAX_ITERATIONS 1000

typedef struct {
   double x;
   double y;
} Point;

int thread_count;
int n_points;
int points_found = 0;

Point* points;
pthread_t* thread_handles;
pthread_mutex_t mutex;

int is_mandelbrot(double cx, double cy);
double random_double(unsigned* seed, double left, double right);
void* routine(void* rank);
void save_points(void);

int main(int argc, char** argv) {
   long i;
   double start, end;

   thread_count = strtol(argv[1], NULL, 10);
   n_points = strtol(argv[2], NULL, 10);

   points = malloc(n_points*sizeof(Point));
   thread_handles = malloc(thread_count*sizeof(pthread_t));
   pthread_mutex_init(&mutex, NULL);

   GET_TIME(start);
   for (i = 0; i < thread_count; i++)
      pthread_create(&thread_handles[i], NULL, routine, (void*) i);

   for (i = 0; i < thread_count; i++)
      pthread_join(thread_handles[i], NULL);
   GET_TIME(end);

   save_points();
   printf("Elapsed time = %e seconds\n", end - start);

   pthread_mutex_destroy(&mutex);
   free(points);
   free(thread_handles);

   return 0;
}

/* Проверяет одну точку c = cx + i*cy. */
int is_mandelbrot(double cx, double cy) {
   double x = 0.0;
   double y = 0.0;

   for (int i = 0; i < MAX_ITERATIONS; i++) {
      double next_x = x*x - y*y + cx;
      double next_y = 2.0*x*y + cy;
      x = next_x;
      y = next_y;

      if (x*x + y*y > 4.0)
         return 0;
   }

   return 1;
}

/* Возвращает случайное число из полуинтервала [left, right). */
double random_double(unsigned* seed, double left, double right) {
   double value = rand_r(seed)/(RAND_MAX + 1.0);
   return left + value*(right - left);
}

void* routine(void* rank) {
   long my_rank = (long) rank;
   unsigned seed = my_rank + 1;

   while (1) {
      pthread_mutex_lock(&mutex);
      int finished = points_found >= n_points;
      pthread_mutex_unlock(&mutex);

      if (finished)
         break;

      double x = random_double(&seed, -2.0, 2.0);
      double y = random_double(&seed, -2.0, 2.0);

      if (!is_mandelbrot(x, y))
         continue;

      pthread_mutex_lock(&mutex);
      if (points_found < n_points) {
         points[points_found].x = x;
         points[points_found].y = y;
         points_found++;
      }
      pthread_mutex_unlock(&mutex);
   }

   return NULL;
}

void save_points(void) {
   FILE* file = fopen("mandelbrot.csv", "w");

   if (file == NULL) {
      perror("mandelbrot.csv");
      exit(1);
   }

   fprintf(file, "x,y\n");
   for (int i = 0; i < n_points; i++)
      fprintf(file, "%.17g,%.17g\n", points[i].x, points[i].y);

   fclose(file);
}
