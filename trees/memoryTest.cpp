#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <unordered_map>
#include <iostream>
#include <math.h>
#include <vector>
#include <memory>

#define OR 0
#define AND 1
#define XOR 2
#define ADD 3
#define SUB 4


class Node {

    public:

    typedef std::vector<std::vector<Node>> Collectors;

    private:

    void populateVector(std::vector<Node> &v) const {
        v.push_back(*this);
        if (left != nullptr) {
            left->populateVector(v);
        }
        if (right != nullptr) {
            right->populateVector(v);
        }
    }

    void assignVectorIteratorToPopulate(Collectors::iterator &it, int depthMax, int depth) {
        if (depth < depthMax) {
            left->assignVectorIteratorToPopulate(it, depthMax, depth + 1);
            right->assignVectorIteratorToPopulate(it, depthMax, depth + 1);
        }
        else {
            *it = treeAsVector();
            it++;
        }
    }

    public:

    Node *parent;
    std::shared_ptr<Node> left;
    std::shared_ptr<Node> right;
    int value;
    int op;

    Node(): parent(nullptr), left(nullptr), right(nullptr) {}

    Node(Node *parent): parent(parent), left(nullptr), right(nullptr), value(0), op(0) {}

    Node(const Node &other): parent(other.parent), left(other.left), right(other.right), value(other.value), op(other.op) {}

    Node(int depthMax, int depth, Node *parent): Node(parent) {
        if (depth == depthMax) {
            value = rand() % 100;
        }
        else {
            op = rand() % 5;
            left = std::make_shared<Node>(Node(depthMax, depth + 1, this));
            right = std::make_shared<Node>(depthMax, depth + 1, this);
        }
    }
    ~Node() {}

    int size() const {
        if (isLeaf()) {
            return 1;
        }
        return 1 + left->size() + right->size();
    }

    std::vector<int> sizesFromDepth(int depthStart, int depth) const {
        if (depth < depthStart) {
            std::vector<int> leftRes(left->sizesFromDepth(depthStart, depth + 1));
            std::vector<int> rightRes(right->sizesFromDepth(depthStart, depth + 1));
            leftRes.insert(leftRes.end(), rightRes.begin(), rightRes.end());
            return leftRes;
        }
        return std::vector<int>(1, size());
    }

    // To pass all the node in one send, we can first copy all node in a vector,
    // Then send the vector. Receiver will have to remap all the address to build
    // his own tree. First element of the vector is the root, then left children,
    // then right children.
    std::vector<Node> treeAsVector() const {
        std::vector<Node> collector;
        collector.reserve(size() + 1);
        populateVector(collector);
        return collector;
    }

    Collectors treesAsVectorFromDepth(int depthMax, int depth) {
        Collectors cols(powl(2, depthMax));
        Collectors::iterator it = cols.begin();
        assignVectorIteratorToPopulate(it, depthMax, depth);
        return cols;
    }

    int isLeaf() const {
        if (left == nullptr) {
            return 1;
        }
        return 0;
    }

    int do_op() const {
        if (isLeaf()) {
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

int main() {

    srand(time(NULL));

    // Only rank 0 will build and split the tree.
    // (because of the random values which may differ over each processor).
    Node *root;
    int depthStart = log2(6);
    int depthMax = depthStart + 12;
    int workersSize = powl(2, depthStart);
    std::cout << "world_size = " << 6 << ", depthStart = " << depthStart << ", depthMax = " << depthMax << ", workerSize = " << workersSize << std::endl;
    root = new Node(depthMax, 0, nullptr);
    std::cout << "tree size: " << root->size() << std::endl;
    std::cout << "do op = " << root->do_op() << std::endl;

    // std::vector<Node> pouet = root->treeAsVector();
    Node::Collectors cols = root->treesAsVectorFromDepth(depthStart, 0);

    delete root;

    return (0);
}
