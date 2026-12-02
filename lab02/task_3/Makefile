all: program

program: main.c
	clang -O2 -Xpreprocessor -fopenmp \
		-I/opt/homebrew/opt/libomp/include \
		main.c -o program \
		-L/opt/homebrew/opt/libomp/lib \
		-Wl,-rpath,/opt/homebrew/opt/libomp/lib \
		-lomp -lm

clean:
	rm -f program

.PHONY: all clean
