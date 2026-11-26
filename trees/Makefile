NAME =					tree_build_and_split
TEST_NAME =				test

CC =					g++
MPICC =					mpic++

PATH_SRCS =				src/
PATH_OBJS =				obj/
PATH_OBJS_TESTS =		obj_tests/
PATH_TESTS =			tests/
PATH_INCLUDES =			includes/

LST_INCLUDES =			node.hpp
LST_SRCS =				tree_build_and_split.cpp \
						node.cpp
LST_TESTS =				node_tests.cpp \
						tests.cpp
LST_TESTS_SRCS =		node.cpp

LST_OBJS =				${LST_SRCS:.cpp=.o}
LST_OBJS_TESTS =		${LST_TESTS:.cpp=.o}
LST_OBJS_TESTS_SRCS =	${LST_TESTS_SRCS:.cpp=.o}

SRCS =					$(addprefix ${PATH_SRC},${LST_SRCS})
TESTS =					$(addprefix ${PATH_TESTS},${LST_TESTS})
TESTS_SRCS =			$(addprefix ${PATH_SRCS},${LST_TESTS_SRCS})
TESTS_ALL =				${TESTS} ${TESTS_SRCS}
OBJS =					$(addprefix ${PATH_OBJS},${LST_OBJS})
OBJS_TESTS =			$(addprefix ${PATH_OBJS_TESTS},$(notdir ${TESTS_ALL:.cpp=.o}))
INCLUDES =				$(addprefix ${PATH_INCLUDES},${LST_INCLUDES})

## Compilation rules

all: ${NAME} Makefile

${NAME}:					${OBJS}
							${MPICC} ${OBJS} -o $@

${TEST_NAME}:				${OBJS_TESTS}
							${CC} ${OBJS_TESTS} -o $@

${PATH_OBJS}%.o:			${PATH_SRCS}%.cpp ${INCLUDES} Makefile
							${MPICC} -c $< -o $@ -I ${PATH_INCLUDES}

vpath %.cpp $(sort $(dir ${TESTS_ALL}))

${PATH_OBJS_TESTS}%.o:		%.cpp ${INCLUDES} Makefile
							${CC} -c $< -o $@ -I ${PATH_INCLUDES}


## Path management

${OBJS}:					| ${PATH_OBJS}

${PATH_OBJS}:
							mkdir $@

${OBJS_TESTS}:				| ${PATH_OBJS_TESTS}

${PATH_OBJS_TESTS}:
							mkdir $@

clean:
		rm -rf ${PATH_OBJS}
		rm -rf ${PATH_OBJS_TESTS}

fclean: clean
		rm -f ${NAME}
		rm -f ${TEST_NAME}

re: fclean all