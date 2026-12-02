#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#define SOURCE -100.0
#define EPSILON 1e-6
#define MAX_ITERATIONS 100000

int main(int argc, char* argv[]) {
   (void) argc;

   int num_threads = atoi(argv[1]);
   int grid_size = atoi(argv[2]);
   int block_size = atoi(argv[3]);
   int num_blocks = (grid_size - 2 + block_size - 1)/block_size;

   double* temperature = calloc(grid_size*grid_size, sizeof(double));
   double h = 1.0/(grid_size - 1);
   double max_change = 0.0;
   int iteration = 0;
   int finished = 0;

   double start = omp_get_wtime();

#pragma omp parallel num_threads(num_threads) shared(max_change, iteration, finished)
   {
      while (1) {
#pragma omp single
         max_change = 0.0;

         for (int wave = 0; wave < 2*num_blocks - 1; wave++) {
#pragma omp for schedule(static) reduction(max:max_change)
            for (int block_row = 0; block_row < num_blocks; block_row++) {
               int block_column = wave - block_row;
               if (block_column < 0 || block_column >= num_blocks)
                  continue;

               int row_start = 1 + block_row*block_size;
               int column_start = 1 + block_column*block_size;
               int row_end = row_start + block_size;
               int column_end = column_start + block_size;

               if (row_end > grid_size - 1)
                  row_end = grid_size - 1;
               if (column_end > grid_size - 1)
                  column_end = grid_size - 1;

               for (int i = row_start; i < row_end; i++) {
                  for (int j = column_start; j < column_end; j++) {
                     int index = i*grid_size + j;
                     double old_value = temperature[index];
                     double new_value = 0.25*(
                        temperature[index - grid_size] +
                        temperature[index + grid_size] +
                        temperature[index - 1] +
                        temperature[index + 1] - h*h*SOURCE
                     );
                     double change = fabs(new_value - old_value);

                     temperature[index] = new_value;
                     if (change > max_change)
                        max_change = change;
                  }
               }
            }
         }

#pragma omp single
         {
            iteration++;
            finished = max_change < EPSILON || iteration == MAX_ITERATIONS;
         }

         if (finished)
            break;
      }
   }

   double end = omp_get_wtime();

   printf("%d\n", grid_size);
   for (int i = 0; i < grid_size; i++) {
      for (int j = 0; j < grid_size; j++)
         printf("%.8f ", temperature[i*grid_size + j]);
      printf("\n");
   }

   fprintf(stderr, "Iterations = %d\n", iteration);
   fprintf(stderr, "Max change = %e\n", max_change);
   fprintf(stderr, "Elapsed time = %f seconds\n", end - start);

   free(temperature);
   return 0;
}
