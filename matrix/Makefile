all: build run

build:
	mpic++ matrix.cpp -o matrix

run:
	mpirun --use-hwthread-cpus -np 8 matrix

clean:
	rm -f matrix
