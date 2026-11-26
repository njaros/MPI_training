#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <iostream>
#include <math.h>
#include <vector>
#include <memory>
#include "node.hpp"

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
        return error;
    } else {
        fprintf(stderr, "from rank %d: error %d: '%s'\n", rank, error, str);
        return error;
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

    MPI_Type_commit(&MPI_Node);
    
    printf("Init: rank %d, world size: %d\n", rank, world_size);

    // Only rank 0 will build and split the tree.
    // (because of the random values which may differ over each processor).
    std::shared_ptr<Node> root;
    std::shared_ptr<Node> rankJob;
    int depthStart = log2(world_size);
    int workersSize = powl(2, depthStart);
    if (rank == 0)
    {
        int depthMax = depthStart + 12;
        std::cout << "world_size = " << world_size << ", depthStart = " << depthStart << ", depthMax = " << depthMax << ", workerSize = " << workersSize << std::endl;
        root = std::make_shared<Node>(Node(depthMax, 0, nullptr));
        std::cout << "tree size: " << root->size() << std::endl;
        std::cout << "do op = " << root->do_op() << std::endl;

        Node::Collectors cols = root->treesAsVectorFromDepth(depthStart);
        std::vector<int> size_per_rank = root->sizesFromDepth(depthStart, 0);
        // I cannot scatter a vector of vector, because the data of each vector are not
        // contiguous. I can use MPI_Send for each vector.
        rankJob = std::make_shared<Node>(Node(cols[0]));

        for (int i = 1; i < workersSize; i++)
        {
            MPI_Send(&size_per_rank[i], 1, MPI_INT, i, 0, MPI_COMM_WORLD);
            MPI_Send(cols[i].data(), size_per_rank[i], MPI_Node, i, 0, MPI_COMM_WORLD);
        }
    }
    else if (rank < workersSize)
    {
        int treeSize;
        int result;
        MPI_Recv(&treeSize, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, nullptr);
        std::vector<Node> flatTreeBuf(treeSize, Node());
        MPI_Recv(flatTreeBuf.data(), treeSize, MPI_Node, 0, 0, MPI_COMM_WORLD, nullptr);
        rankJob = std::make_shared<Node>(Node(flatTreeBuf));
        result = rankJob->do_op();
        std::cout << "rank " << rank << " result: " << result << std::endl;
        // MPI_Send(&result, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }

    MPI_Type_free(&MPI_Node);
    MPI_Finalize();

    return (0);
}
