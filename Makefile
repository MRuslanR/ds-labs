.PHONY: all task1 task2 task3

all: task1 task2 task3

task1:
	$(MAKE) -C task1_mandelbrot

task2:
	$(MAKE) -C task2_nbody

task3:
	$(MAKE) -C task3_rwlock
