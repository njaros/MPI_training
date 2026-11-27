#ifndef MPI_TRAINING_TREES_NODE
#define MPI_TRAINING_TREES_NODE

#include <vector>
#include <stack>
#include <memory>
#include <cmath>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>

#define OR 0
#define AND 1
#define XOR 2
#define ADD 3
#define SUB 4

class Node {

    public:

    typedef std::vector<Node> Collector;
    typedef std::vector<Collector> Collectors;

    private:

    typedef std::stack<Node *> AddrStack;

    void populateVector(std::vector<Node> &v) const;

    void assignVectorIteratorToPopulate(Collectors::iterator &it, int depthMax, int depth) const;

    void cutBranchesRec(std::vector<int>::const_iterator &it, int depth, int depthMax, std::vector<std::shared_ptr<Node>> &garbageCollector);

    public:

    Node *parent;
    std::shared_ptr<Node> left;
    std::shared_ptr<Node> right;
    int value;
    int op;

    Node();

    Node(Node *parent);

    Node(Node *parent, int value, int op);

    Node(const Node &other);

    Node(int depthMax, int depth, Node *parent);

    Node(const std::vector<Node> &flatTree);

    ~Node();

    int size() const;

    void cutBranches(const std::vector<int> &branchOpResults, std::vector<std::shared_ptr<Node>> &garbageCollector);

    std::vector<int> sizesFromDepth(int depthStart, int depth) const;

    // To pass all the node in one send, we can first copy all node in a vector,
    // Then send the vector. Receiver will have to remap all the address to build
    // his own tree. First element of the vector is the root, then left children,
    // then right children.
    std::vector<Node> treeAsVector() const;

    Collectors treesAsVectorFromDepth(int depthMax) const;

    int isLeaf() const;

    int do_op() const;

};

#endif