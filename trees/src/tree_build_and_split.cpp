#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <memory>
#include <chrono>
#include "node.hpp"

using namespace std::chrono;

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

double getChronoDuration(steady_clock::time_point &chrono) {
    double ellapsed = duration_cast<duration<double>>(steady_clock::now() - chrono).count();
    return ellapsed;
}

int main() {
    int rank;
    int worldSize;
    
    MPI_Init(NULL, NULL);
    
    int err = MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    if (err != MPI_SUCCESS) {
        return handle_error(err, -1, 0);
    }
    
    err = MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    if (err != MPI_SUCCESS) {
        return handle_error(err, -1, 0);
    }
    
    printf("Init: rank %d, world size: %d\n", rank, worldSize);
    
    // Only rank 0 will build and split the tree.
    // (because of the random values which may differ over each processor).
    std::shared_ptr<Node> root;
    std::shared_ptr<Node> rankJob;
    int depthStart = log2(worldSize);
    int workersSize = powl(2, depthStart);
    int color = rank < workersSize ? 0 : 1;
    MPI_Comm commWorkers;
    err = MPI_Comm_split(MPI_COMM_WORLD, color, 0, &commWorkers);
    if (err != MPI_SUCCESS) {
        return handle_error(err, rank, 0);
    }
    err = MPI_Comm_rank(commWorkers, &rank);
    if (err != MPI_SUCCESS) {
        return handle_error(err, rank, 0);
    }
    
    if (color == 0) {

        int partResult;
        std::vector<int> collectResults(4);

        MPI_Datatype MPI_Node;        
        int block_lengths[5] = {1, 1, 1, 1, 1};
        MPI_Aint displacement[5];
        Node dummy_node;
        MPI_Aint base_address;
        MPI_Datatype types[5] = {MPI_AINT, MPI_AINT, MPI_AINT, MPI_INT, MPI_INT};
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
        err = MPI_Type_create_struct(5, block_lengths, displacement, types, &MPI_Node);
        if (err != MPI_SUCCESS) {
            return handle_error(err, rank, 0);        
        }
        MPI_Type_commit(&MPI_Node);

        steady_clock::time_point chrono;

        if (rank == 0)
        {
            srand(time(NULL));
            int depthMax = depthStart + 18;
            double ellapsed;
            int opRes;
            chrono = steady_clock::now();

            std::cout << "worldSize = " << worldSize << ", depthStart = " << depthStart << ", depthMax = " << depthMax << ", workerSize = " << workersSize << std::endl;
            root = std::make_shared<Node>(Node(depthMax, 0, nullptr));
            std::cout << "tree size: " << root->size() << std::endl;
            opRes = root->do_op();
            ellapsed = getChronoDuration(chrono);
            std::cout << "single proc result = " << opRes << " in a time of " << ellapsed << " seconds." << std::endl;

            chrono = steady_clock::now();
            Node::Collectors cols = root->treesAsVectorFromDepth(depthStart);
            std::vector<int> size_per_rank = root->sizesFromDepth(depthStart, 0);
            // I cannot scatter a vector of vector, because the data of each vector are not
            // contiguous. I can use MPI_Send for each vector.
            rankJob = std::make_shared<Node>(Node(cols[0]));
            
            for (int i = 1; i < workersSize; i++)
            {
                MPI_Send(&size_per_rank[i], 1, MPI_INT, i, 0, commWorkers);
                MPI_Send(cols[i].data(), size_per_rank[i], MPI_Node, i, 0, commWorkers);
            }
            ellapsed = getChronoDuration(chrono);
            std::cout << "divide jobs duration: " << ellapsed << " seconds." << std::endl;

            chrono = steady_clock::now();
            partResult = rankJob->do_op();
        }
        else
        {
            int treeSize;
            MPI_Recv(&treeSize, 1, MPI_INT, 0, 0, commWorkers, MPI_STATUS_IGNORE);
            std::vector<Node> flatTreeBuf(treeSize, Node());
            MPI_Recv(flatTreeBuf.data(), treeSize, MPI_Node, 0, 0, commWorkers, MPI_STATUS_IGNORE);
            rankJob = std::make_shared<Node>(Node(flatTreeBuf));
            partResult = rankJob->do_op();
        }
        std::cout << "rank " << rank << " result: " << partResult << std::endl;
        MPI_Gather(&partResult, 1, MPI_INT, collectResults.data(), 1, MPI_INT, 0, commWorkers);
        if (rank == 0) {
            // cutting branche will call Node destructors and falsify the calculation time,
            // so I collect the shared ptr to call the destructors after the operation.
            std::vector<std::shared_ptr<Node>> garbageCollector;
            root->cutBranches(collectResults, garbageCollector);
            int result = root->do_op();
            double ellapsed = getChronoDuration(chrono);
            std::cout << "result after gathering divided jobs : " << result << " in " << ellapsed << " seconds." << std::endl;
        }
        
        MPI_Type_free(&MPI_Node);
    }
    MPI_Finalize();

    return (0);
}
