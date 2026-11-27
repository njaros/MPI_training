NAME = integral_calculation

all: build run

build:
	mpicc ${NAME}.c -o ${NAME} -lm

run:
	mpirun --use-hwthread-cpus ${NAME}

clean:
	rm -f ${NAME}
