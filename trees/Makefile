NAME = tree_build_and_split

all: build run

build:
	mpicc ${NAME}.c -o ${NAME}.exe

run:
	mpirun ${NAME}.exe

clean:
	rm -f ${NAME}.exe
