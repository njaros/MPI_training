#include <mpi.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#define OR 0
#define AND 1
#define XOR 2
#define ADD 3
#define SUB 4

typedef struct node {
    struct node *parent;
    struct node *left;
    struct node *right;
    int value;
    int op;
} node;

int is_leaf(node *n) {
    if (n->left == NULL) {
        return 1;
    }
    return 0;
}

int do_op(node *n) {
    if (is_leaf(n)) {
        return n->value;
    }

    switch (n->op)
    {
    case AND:
        return do_op(n->left) & do_op(n->right);
    case OR:
        return do_op(n->left) | do_op(n->right);
    case XOR:
        return do_op(n->left) ^ do_op(n->right);
    case ADD:
        return do_op(n->left) + do_op(n->right);
    case SUB:
        return do_op(n->left) - do_op(n->right);
    default:
        fprintf("Unknown Operation: %d, exit program.\n", n->op);
        exit(1);
    }
}

int handle_error(int error, int rank, int from_handle_error) {
    char str[1000];
    int str_len;
    int err_in_err;

    err_in_err = MPI_Error_string(error, str, &str_len);
    if (err_in_err != MPI_SUCCESS) {
        if (from_handle_error != 0) {
            fprintf(stderr, "from rank %d, recursive call of handle_error with error code: %d\n", rank, err_in_err);
            return err_in_err;
        }
        return handle_error(err_in_err, rank, error);
    }
    if (from_handle_error != 0) {
        fprintf(
            stderr,
            "from rank %d: error from MPI_Error_string: %d: '%s' while handling error code %d\n",
            rank, error, str, from_handle_error
        );
    } else {
        fprintf(stderr, "from rank %d: error %d: '%s'\n", rank, error, str);
        return error;
    }
}

void build(node **n, node *parent, int depth, int world_size) {
    node *newNode = malloc(sizeof(node));
    *newNode = (node) {.parent = parent, .left = NULL, .right = NULL};
    *n = newNode;

    if (depth == world_size + 10) {
        newNode->value = rand() % 100;
    }
    else {
        newNode->op = rand() % 5;
        build(&newNode->left, newNode, depth + 1, world_size);
        build(&newNode->right, newNode, depth + 1, world_size);
    }
}

void free_node(node *n) {
    if (n != NULL) {
        free_node(n->left);
        free_node(n->right);
        free(n);
    }
}

int main() {
    int rank;
    int world_size;
    MPI_Datatype MPI_Node;
    srand(time(NULL));

    
    MPI_Init(NULL, NULL);
    
    int err = MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    if (err != MPI_SUCCESS) {
        return handle_error(err, -1, 0);
    }
    
    err = MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (err != MPI_SUCCESS) {
        return handle_error(err, -1, 0);
    }
    
    int block_length[5] = {1, 1, 1, 1, 1};
    MPI_Aint displacement[5];
    node dummy_node;
    MPI_Aint base_address;
    MPI_Get_address(&dummy_node, &base_address);
    MPI_Get_address(&dummy_node.parent, &displacement[0]);
    MPI_Get_address(&dummy_node.left, &displacement[1]);
    MPI_Get_address(&dummy_node.right, &displacement[2]);
    MPI_Get_address(&dummy_node.value, &displacement[3]);
    MPI_Get_address(&dummy_node.op, &displacement[4]);
    displacement[0] = MPI_Aint_diff(displacement[0], base_address);
    displacement[1] = MPI_Aint_diff(displacement[1], base_address);
    displacement[2] = MPI_Aint_diff(displacement[2], base_address);
    displacement[3] = MPI_Aint_diff(displacement[3], base_address);
    displacement[4] = MPI_Aint_diff(displacement[4], base_address);

    err = MPI_Type_create_struct(5, block_length, );
    
    printf("Init: rank %d, world size: %d\n", rank, world_size);

    // Only rank 0 will build and split the tree.
    // (because of the random values which may differ over each processor).
    if (rank == 0) {
        node *root = NULL;
        build(&root, NULL, 0, world_size);
    }

    MPI_Finalize();

    return (0);
}
