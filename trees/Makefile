NAME = tree_build_and_split

all: build run

build:
	mpic++ ${NAME}.cpp -o ${NAME}.exe

run:
	mpirun ${NAME}.exe

clean:
	rm -f ${NAME}.exe
