#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "timer.h"

const double G = 6.67430e-11;
const double DT = 3600.0;
const double DAY = 86400.0;

typedef struct {
   double mass;
   double x;
   double y;
   double vx;
   double vy;
} Body;

typedef struct {
   int first;
   int second;
} Pair;

typedef struct {
   pthread_mutex_t mutex;
   pthread_cond_t cond;
   int count;
   int size;
   int generation;
} Barrier;

int thread_count;
int n_bodies;
int n_pairs;
int n_steps;
double t_end;

Body* bodies;
Pair* pairs;
double* local_fx;
double* local_fy;
double* trajectory;
pthread_t* thread_handles;
Barrier barrier;

void read_bodies(char* file_name);
void build_pairs(void);
void save_state(int step);
void save_csv(void);
void barrier_init(Barrier* barrier_p, int size);
void barrier_wait(Barrier* barrier_p);
void barrier_destroy(Barrier* barrier_p);
void* routine(void* rank);

int main(int argc, char** argv) {
   long i;
   double start, end;

   thread_count = strtol(argv[1], NULL, 10);
   t_end = strtod(argv[2], NULL)*DAY;
   read_bodies(argv[3]);

   n_steps = ceil(t_end/DT);
   n_pairs = n_bodies*(n_bodies - 1)/2;

   pairs = malloc(n_pairs*sizeof(Pair));
   local_fx = malloc(thread_count*n_bodies*sizeof(double));
   local_fy = malloc(thread_count*n_bodies*sizeof(double));
   trajectory = malloc((n_steps + 1)*n_bodies*2*sizeof(double));
   thread_handles = malloc(thread_count*sizeof(pthread_t));

   build_pairs();
   barrier_init(&barrier, thread_count);
   save_state(0);

   GET_TIME(start);
   for (i = 0; i < thread_count; i++)
      pthread_create(&thread_handles[i], NULL, routine, (void*) i);

   for (i = 0; i < thread_count; i++)
      pthread_join(thread_handles[i], NULL);
   GET_TIME(end);

   save_csv();
   printf("Elapsed time = %e seconds\n", end - start);

   barrier_destroy(&barrier);
   free(thread_handles);
   free(trajectory);
   free(local_fy);
   free(local_fx);
   free(pairs);
   free(bodies);

   return 0;
}

void read_bodies(char* file_name) {
   FILE* file = fopen(file_name, "r");

   if (file == NULL) {
      perror(file_name);
      exit(1);
   }

   fscanf(file, "%d", &n_bodies);
   bodies = malloc(n_bodies*sizeof(Body));

   for (int i = 0; i < n_bodies; i++) {
      fscanf(file, "%lf %lf %lf %lf %lf",
         &bodies[i].mass,
         &bodies[i].x,
         &bodies[i].y,
         &bodies[i].vx,
         &bodies[i].vy);
   }

   fclose(file);
}

void build_pairs(void) {
   int pair = 0;

   for (int first = 0; first < n_bodies; first++) {
      for (int second = first + 1; second < n_bodies; second++) {
         pairs[pair].first = first;
         pairs[pair].second = second;
         pair++;
      }
   }
}

void* routine(void* rank) {
   long my_rank = (long) rank;
   double* my_fx = &local_fx[my_rank*n_bodies];
   double* my_fy = &local_fy[my_rank*n_bodies];
   long first_pair = (long)n_pairs*my_rank/thread_count;
   long last_pair = (long)n_pairs*(my_rank + 1)/thread_count;

   for (int step = 0; step < n_steps; step++) {
      for (int body = 0; body < n_bodies; body++) {
         my_fx[body] = 0.0;
         my_fy[body] = 0.0;
      }

      for (long pair = first_pair; pair < last_pair; pair++) {
         int first = pairs[pair].first;
         int second = pairs[pair].second;

         double dx = bodies[second].x - bodies[first].x;
         double dy = bodies[second].y - bodies[first].y;
         double distance_squared = dx*dx + dy*dy;

         if (distance_squared == 0.0)
            continue;

         double distance = sqrt(distance_squared);
         double factor = G*bodies[first].mass*bodies[second].mass/
            (distance_squared*distance);
         double fx = factor*dx;
         double fy = factor*dy;

         my_fx[first] += fx;
         my_fy[first] += fy;
         my_fx[second] -= fx;
         my_fy[second] -= fy;
      }

      barrier_wait(&barrier);

      double time = step*DT;
      double dt = time + DT <= t_end ? DT : t_end - time;

      for (int body = my_rank; body < n_bodies; body += thread_count) {
         double fx = 0.0;
         double fy = 0.0;

         for (int thread = 0; thread < thread_count; thread++) {
            fx += local_fx[thread*n_bodies + body];
            fy += local_fy[thread*n_bodies + body];
         }

         bodies[body].x += bodies[body].vx*dt;
         bodies[body].y += bodies[body].vy*dt;
         bodies[body].vx += fx/bodies[body].mass*dt;
         bodies[body].vy += fy/bodies[body].mass*dt;
      }

      barrier_wait(&barrier);

      if (my_rank == 0)
         save_state(step + 1);
   }

   return NULL;
}

void save_state(int step) {
   for (int body = 0; body < n_bodies; body++) {
      int index = (step*n_bodies + body)*2;
      trajectory[index] = bodies[body].x;
      trajectory[index + 1] = bodies[body].y;
   }
}

void save_csv(void) {
   FILE* file = fopen("trajectories.csv", "w");

   if (file == NULL) {
      perror("trajectories.csv");
      exit(1);
   }

   fprintf(file, "t");
   for (int body = 0; body < n_bodies; body++)
      fprintf(file, ",x%d,y%d", body + 1, body + 1);
   fprintf(file, "\n");

   for (int step = 0; step <= n_steps; step++) {
      double time = step == n_steps ? t_end/DAY : step*DT/DAY;
      fprintf(file, "%.6f", time);

      for (int body = 0; body < n_bodies; body++) {
         int index = (step*n_bodies + body)*2;
         fprintf(file, ",%.6f,%.6f",
            trajectory[index], trajectory[index + 1]);
      }
      fprintf(file, "\n");
   }

   fclose(file);
}

void barrier_init(Barrier* barrier_p, int size) {
   pthread_mutex_init(&barrier_p->mutex, NULL);
   pthread_cond_init(&barrier_p->cond, NULL);
   barrier_p->count = 0;
   barrier_p->size = size;
   barrier_p->generation = 0;
}

void barrier_wait(Barrier* barrier_p) {
   pthread_mutex_lock(&barrier_p->mutex);

   int generation = barrier_p->generation;
   barrier_p->count++;

   if (barrier_p->count == barrier_p->size) {
      barrier_p->count = 0;
      barrier_p->generation++;
      pthread_cond_broadcast(&barrier_p->cond);
   } else {
      while (generation == barrier_p->generation)
         pthread_cond_wait(&barrier_p->cond, &barrier_p->mutex);
   }

   pthread_mutex_unlock(&barrier_p->mutex);
}

void barrier_destroy(Barrier* barrier_p) {
   pthread_cond_destroy(&barrier_p->cond);
   pthread_mutex_destroy(&barrier_p->mutex);
}
