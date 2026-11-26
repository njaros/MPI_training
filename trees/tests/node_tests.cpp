#include "node.hpp"
#include <assert.h>

int testNodes() {

    // Do_op checks
    std::shared_ptr<Node> t1 = std::make_shared<Node>(Node(nullptr, 0, ADD));
    t1->left = std::make_shared<Node>(Node(t1.get(), 7, 0));
    t1->right = std::make_shared<Node>(Node(t1.get(), 30, 0));
    assert(t1->do_op() == 37);

    std::shared_ptr<Node> t2 = std::make_shared<Node>(Node(nullptr, 0, SUB));
    t2->left = std::make_shared<Node>(Node(t2.get(), 10, 0));
    t2->right = std::make_shared<Node>(Node(t2.get(), 40, 0));
    assert(t2->do_op() == -30);

    std::shared_ptr<Node> t3 = std::make_shared<Node>(Node(nullptr, 0, OR));
    t3->left = std::make_shared<Node>(Node(t3.get(), 7, 0));
    t3->right = std::make_shared<Node>(Node(t3.get(), 11, 0));
    assert(t3->do_op() == 15);

    std::shared_ptr<Node> t4 = std::make_shared<Node>(Node(nullptr, 0, AND));
    t4->left = std::make_shared<Node>(Node(t4.get(), 15, 0));
    t4->right = std::make_shared<Node>(Node(t4.get(), 8, 0));
    assert(t4->do_op() == 8);

    std::shared_ptr<Node> t5 = std::make_shared<Node>(Node(nullptr, 0, SUB));
    t5->left = t3;
    t5->right = t4;
    assert(t5->do_op() == 7);

    // From flat to tree checks.
    for (auto i : {1, 2, 3}) {

        // Construct random tree with depth of 15.
        Node tree(15, 0, nullptr);
        
        // Build a flat tree from it.
        Node::Collector flatTree = tree.treeAsVector();
        
        // Construct another tree from the flat tree.
        Node treeFromFlat(flatTree);
        
        // Check tree equality
        assert(tree.size() == treeFromFlat.size());
        assert(tree.do_op() == treeFromFlat.do_op());
        
        // Build 2^3 flat trees from depth 3 branches.
        Node::Collectors flatTrees = tree.treesAsVectorFromDepth(3);

        // Construct all trees from flat trees.
        Node::Collector trees;
        for (auto ft: flatTrees) {
            trees.push_back(Node(ft));
        }

        std::vector<int> sizes;
        std::vector<int> op_results;

        // Check sizes of each tree.
        for (auto t: trees) {
            sizes.push_back(t.size());
            op_results.push_back(t.do_op());
        }
        assert(tree.sizesFromDepth(3, 0) == sizes);

        // Missing do_op checks for each tree.
    }

    return 0;
}