#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#define TASK_SIZE 10000

typedef struct {
   double x;
   double y;
} Point;

typedef struct {
   Point* points;
   int size;
} Hull;

double cross(Point a, Point b, Point c);
int compare_points(const void* first, const void* second);
Hull sequential_hull(Point* points, int size);
Hull simple_merge(Hull left, Hull right);
Hull merge_hulls(Hull left, Hull right);
Hull preparata_hong(Point* points, int size);

int main(int argc, char* argv[]) {
   (void) argc;

   int num_threads = atoi(argv[1]);
   int num_points;
   scanf("%d", &num_points);

   Point* points = malloc(num_points*sizeof(Point));
   for (int i = 0; i < num_points; i++)
      scanf("%lf %lf", &points[i].x, &points[i].y);

   double sort_start = omp_get_wtime();

   qsort(points, num_points, sizeof(Point), compare_points);

   double sort_end = omp_get_wtime();
   double hull_start = omp_get_wtime();

   Hull hull;
#pragma omp parallel num_threads(num_threads)
   {
#pragma omp single
      hull = preparata_hong(points, num_points);
   }

   double hull_end = omp_get_wtime();

   printf("%d\n", hull.size);
   for (int i = 0; i < hull.size; i++)
      printf("%.17g %.17g\n", hull.points[i].x, hull.points[i].y);

   fprintf(stderr, "Sort time = %f seconds\n", sort_end - sort_start);
   fprintf(stderr, "Hull time = %f seconds\n", hull_end - hull_start);

   free(hull.points);
   free(points);
   return 0;
}

double cross(Point a, Point b, Point c) {
   return (b.x - a.x)*(c.y - a.y) - (b.y - a.y)*(c.x - a.x);
}

int compare_points(const void* first, const void* second) {
   Point a = *(const Point*) first;
   Point b = *(const Point*) second;

   if (a.x < b.x)
      return -1;
   if (a.x > b.x)
      return 1;
   return (a.y > b.y) - (a.y < b.y);
}

Hull sequential_hull(Point* points, int size) {
   Point* result = malloc(2*size*sizeof(Point));
   int count = 0;

   if (size == 1) {
      result[0] = points[0];
      return (Hull) {result, 1};
   }

   for (int i = 0; i < size; i++) {
      while (count >= 2 && cross(result[count - 2], result[count - 1], points[i]) <= 0)
         count--;
      result[count++] = points[i];
   }

   int lower_size = count + 1;
   for (int i = size - 2; i >= 0; i--) {
      while (count >= lower_size &&
             cross(result[count - 2], result[count - 1], points[i]) <= 0)
         count--;
      result[count++] = points[i];
   }

   return (Hull) {result, count - 1};
}

Hull simple_merge(Hull left, Hull right) {
   int size = left.size + right.size;
   Point* points = malloc(size*sizeof(Point));

   for (int i = 0; i < left.size; i++)
      points[i] = left.points[i];
   for (int i = 0; i < right.size; i++)
      points[left.size + i] = right.points[i];

   qsort(points, size, sizeof(Point), compare_points);
   Hull result = sequential_hull(points, size);
   free(points);
   return result;
}

Hull merge_hulls(Hull left, Hull right) {
   if (left.size < 3 || right.size < 3)
      return simple_merge(left, right);

   int left_point = 0;
   int right_point = 0;

   for (int i = 1; i < left.size; i++)
      if (left.points[i].x > left.points[left_point].x)
         left_point = i;

   for (int i = 1; i < right.size; i++)
      if (right.points[i].x < right.points[right_point].x)
         right_point = i;

   if (left.points[left_point].x >= right.points[right_point].x)
      return simple_merge(left, right);

   int upper_left = left_point;
   int upper_right = right_point;
   int changed = 1;

   while (changed) {
      changed = 0;

      while (cross(right.points[upper_right], left.points[upper_left], left.points[(upper_left + 1)%left.size]) <= 0)
         upper_left = (upper_left + 1)%left.size;

      while (cross(left.points[upper_left], right.points[upper_right], right.points[(upper_right - 1 + right.size)%right.size]) >= 0) {
         upper_right = (upper_right - 1 + right.size)%right.size;
         changed = 1;
      }
   }

   int lower_left = left_point;
   int lower_right = right_point;
   changed = 1;

   while (changed) {
      changed = 0;

      while (cross(left.points[lower_left], right.points[lower_right], right.points[(lower_right + 1)%right.size]) <= 0)
         lower_right = (lower_right + 1)%right.size;

      while (cross(right.points[lower_right], left.points[lower_left], left.points[(lower_left - 1 + left.size)%left.size]) >= 0) {
         lower_left = (lower_left - 1 + left.size)%left.size;
         changed = 1;
      }
   }

   Point* points = malloc((left.size + right.size)*sizeof(Point));
   int size = 0;
   int index = upper_left;

   points[size++] = left.points[index];
   while (index != lower_left) {
      index = (index + 1)%left.size;
      points[size++] = left.points[index];
   }

   index = lower_right;
   points[size++] = right.points[index];
   while (index != upper_right) {
      index = (index + 1)%right.size;
      points[size++] = right.points[index];
   }

   return (Hull) {points, size};
}

Hull preparata_hong(Point* points, int size) {
   if (size <= 32)
      return sequential_hull(points, size);

   int middle = size/2;
   Hull left;
   Hull right;

#pragma omp task shared(left) if(size > TASK_SIZE)
   left = preparata_hong(points, middle);

#pragma omp task shared(right) if(size > TASK_SIZE)
   right = preparata_hong(points + middle, size - middle);

#pragma omp taskwait

   Hull result = merge_hulls(left, right);
   free(left.points);
   free(right.points);
   return result;
}
