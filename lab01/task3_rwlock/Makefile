all: program library

program: main.c my_rwlock.c my_rwlock.h my_rand.c my_rand.h timer.h
	cc -O2 -DUSE_CUSTOM main.c my_rwlock.c my_rand.c -o program -pthread

library: main.c my_rand.c my_rand.h timer.h
	cc -O2 main.c my_rand.c -o library -pthread
