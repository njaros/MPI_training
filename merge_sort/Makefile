all: build run

build:
	mpicc merge_sort.c -o merge_sort

run:
	mpirun --use-hwthread-cpus -np 6 merge_sort

clean:
	rm -f merge_sort
