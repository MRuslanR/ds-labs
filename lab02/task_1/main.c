#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
   (void) argc;

   int num_threads = atoi(argv[1]);
   long long num_points = atoll(argv[2]);
   long long points_inside = 0;

   double start = omp_get_wtime();

#pragma omp parallel num_threads(num_threads) reduction(+:points_inside)
   {
      unsigned seed = 42 + omp_get_thread_num();

#pragma omp for
      for (long long i = 0; i < num_points; i++) {
         double x = 2.0*rand_r(&seed)/(RAND_MAX + 1.0) - 1.0;
         double y = 2.0*rand_r(&seed)/(RAND_MAX + 1.0) - 1.0;

         if (x*x + y*y <= 1.0)
            points_inside++;
      }
   }

   double end = omp_get_wtime();
   double pi = 4.0*points_inside/num_points;

   printf("Pi = %.12f\n", pi);
   printf("Elapsed time = %f seconds\n", end - start);

   return 0;
}
