#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <unordered_map>

#define OR 0
#define AND 1
#define XOR 2
#define ADD 3
#define SUB 4

class Node {

    public:

    Node *parent;
    Node *left;
    Node *right;
    int value;
    int op;

    Node() {}

    Node(Node *parent): parent(parent), left(nullptr), right(nullptr), value(0), op(0) {}

    Node(int worldSize, int depth, Node *parent): Node(parent) {
        if (depth == worldSize + 10) {
            value = rand() % 100;
        }
        else {
            op = rand() % 5;
            left = new Node(worldSize, depth + 1, this);
            right = new Node(worldSize, depth + 1, this);
        }
    }
    ~Node() {
        delete(left);
        delete(right);
    }

    int is_leaf() const {
        if (left == nullptr) {
            return 1;
        }
        return 0;
    }

    int do_op() const {
        if (is_leaf()) {
            return value;
        }

        switch (op)
        {
            case AND:
                return left->do_op() & right->do_op();
            case OR:
                return left->do_op() | right->do_op();
            case XOR:
                return left->do_op() ^ right->do_op();
            case ADD:
                return left->do_op() + right->do_op();
            case SUB:
                return left->do_op() - right->do_op();
            default:
                fprintf(stderr, "Unknown Operation: %d, exit program.\n", op);
                exit(1);
        }
    }


};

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

int main() {
    int rank;
    int world_size;
    MPI_Datatype MPI_Node;
    std::unordered_map<Node *, Node *> addrMapping;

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
    
    int block_lengths[5] = {1, 1, 1, 1, 1};
    MPI_Aint displacement[5];
    Node dummy_node;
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

    MPI_Datatype types[5] = {MPI_AINT, MPI_AINT, MPI_AINT, MPI_INT, MPI_INT};

    err = MPI_Type_create_struct(5, block_lengths, displacement, types, &MPI_Node);
    
    printf("Init: rank %d, world size: %d\n", rank, world_size);

    // Only rank 0 will build and split the tree.
    // (because of the random values which may differ over each processor).
    Node *root;
    if (rank == 0) {
        root = new Node(world_size, 0, nullptr);
    }

    if (rank == 0) {
        delete root;
    }
    MPI_Finalize();

    return (0);
}
