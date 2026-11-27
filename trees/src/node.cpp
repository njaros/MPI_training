#include "node.hpp"

void Node::populateVector(std::vector<Node> &v) const {
    v.push_back(*this);
    if (left != nullptr) {
        left->populateVector(v);
    }
    if (right != nullptr) {
        right->populateVector(v);
    }
}

void Node::assignVectorIteratorToPopulate(Collectors::iterator &it, int depthMax, int depth) const {
    if (depth < depthMax) {
        left->assignVectorIteratorToPopulate(it, depthMax, depth + 1);
        right->assignVectorIteratorToPopulate(it, depthMax, depth + 1);
    }
    else {
        *it = treeAsVector();
        it++;
    }
}

void Node::cutBranchesRec(std::vector<int>::const_iterator &it, int depth, int depthMax, std::vector<std::shared_ptr<Node>> &garbageCollector) {
    if (depth == depthMax) {
        value = *it;
        garbageCollector.push_back(left);
        garbageCollector.push_back(right);
        right = std::shared_ptr<Node>(nullptr);
        left = std::shared_ptr<Node>(nullptr);
        it++;
    }
    else
    {
        left->cutBranchesRec(it, depth + 1, depthMax, garbageCollector);
        right->cutBranchesRec(it, depth + 1, depthMax, garbageCollector);
    }
}

Node::Node(): parent(nullptr), left(nullptr), right(nullptr) {}

Node::Node(Node *parent): parent(parent), left(nullptr), right(nullptr), value(0), op(0) {}

Node::Node(Node *parent, int value, int op): parent(parent), left(nullptr), right(nullptr), value(value), op(op) {}

Node::Node(const Node &other): parent(other.parent), left(other.left), right(other.right), value(other.value), op(other.op) {}

Node::Node(int depthMax, int depth, Node *parent): Node(parent) {
    if (depth == depthMax) {
        value = rand() % 100;
    }
    else {
        op = rand() % 5;
        left = std::make_shared<Node>(Node(depthMax, depth + 1, this));
        right = std::make_shared<Node>(depthMax, depth + 1, this);
    }
}

Node::Node(const std::vector<Node> &flatTree): Node() {
    AddrStack addrStack;
    AddrStack senderAddrStack;
    addrStack.push(this);
    senderAddrStack.push(nullptr);
    bool isRoot = true;

    for (const Node &n : flatTree) {
        if (isRoot)
        {
            this->value = n.value;
            this->op = n.op;
            isRoot = false;
        }
        else
        {
            std::shared_ptr<Node> current = std::make_shared<Node>(Node(addrStack.top(), n.value, n.op));
            if (senderAddrStack.top() == n.parent)
            {
                addrStack.pop();
                addrStack.top()->right = current;
                addrStack.pop();
                senderAddrStack.pop();                    
            }
            else
            {
                addrStack.top()->left = current;
                senderAddrStack.push(n.parent);
            }
            addrStack.push(current.get());
        }

    }
}

Node::~Node() {}

int Node::size() const {
    if (isLeaf()) {
        return 1;
    }
    return 1 + left->size() + right->size();
}

std::vector<int> Node::sizesFromDepth(int depthStart, int depth) const {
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
std::vector<Node> Node::treeAsVector() const {
    std::vector<Node> collector;
    collector.reserve(size() + 1);
    populateVector(collector);
    return collector;
}

Node::Collectors Node::treesAsVectorFromDepth(int depthMax) const {
    Collectors cols(powl(2, depthMax));
    Collectors::iterator it = cols.begin();
    assignVectorIteratorToPopulate(it, depthMax, 0);
    for (auto &col : cols) {
        // hack to prevent non allocated pointer for receivers.
        col[0].parent = nullptr;
    }
    return cols;
}

int Node::isLeaf() const {
    if (left == nullptr) {
        return 1;
    }
    return 0;
}

/**
 * In this training the operations are really fast (+, 0, |, &, ^), but we can imagine slower operations unstead (like ppcm, n-rt, log...).
 */
int Node::do_op() const {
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

void Node::cutBranches(const std::vector<int> &branchOpResults, std::vector<std::shared_ptr<Node>> &garbageCollector) {
    int depthToCut = 0;
    int res_size = branchOpResults.size();
    if (res_size == 0) {
        throw(std::length_error("branch results cannot be empty.\n"));
    }
    // manual log2 to stay in int type and to filter wrong entries.
    while (res_size > 1) {
        if (res_size % 2 == 1) {
            throw(std::length_error("The number of branch to cut must be a power of 2, but the number of results received is not.\n"));
        }
        res_size /= 2;
        depthToCut += 1;
    }
    std::vector<int>::const_iterator it = branchOpResults.begin();
    cutBranchesRec(it, 0, depthToCut, garbageCollector);
}