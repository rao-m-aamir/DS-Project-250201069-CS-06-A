#include "AVLTreeStore.h"

static int maxInt(int a, int b) {
    return (a > b) ? a : b;
}

AVLTreeStore::AVLTreeStore() : root_(nullptr), count_(0) {}

AVLTreeStore::~AVLTreeStore() {
    destroyTree(root_);
}

void AVLTreeStore::destroyTree(AVLNode* node) {
    if (!node) {
        return;
    }
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

int AVLTreeStore::compareKey(double profitA, long long idA,
                             double profitB, long long idB) {
    if (profitA < profitB) return -1;
    if (profitA > profitB) return 1;
    if (idA < idB) return -1;
    if (idA > idB) return 1;
    return 0;
}

int AVLTreeStore::nodeHeight(const AVLNode* node) {
    return node ? node->height : 0;
}

void AVLTreeStore::updateHeight(AVLNode* node) {
    if (node) {
        node->height = 1 + maxInt(nodeHeight(node->left), nodeHeight(node->right));
    }
}

int AVLTreeStore::balanceFactor(const AVLNode* node) {
    return node ? (nodeHeight(node->left) - nodeHeight(node->right)) : 0;
}

AVLNode* AVLTreeStore::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* t2 = x->right;

    // Perform rotation.
    x->right = y;
    y->left = t2;

    // Update heights bottom-up.
    updateHeight(y);
    updateHeight(x);

    return x;
}

AVLNode* AVLTreeStore::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* t2 = y->left;

    // Perform rotation.
    y->left = x;
    x->right = t2;

    // Update heights bottom-up.
    updateHeight(x);
    updateHeight(y);

    return y;
}

AVLNode* AVLTreeStore::rebalance(AVLNode* node) {
    updateHeight(node);
    int bf = balanceFactor(node);

    // Left-heavy cases.
    if (bf > 1) {
        if (balanceFactor(node->left) < 0) {
            node->left = rotateLeft(node->left); // LR case
        }
        return rotateRight(node); // LL case
    }

    // Right-heavy cases.
    if (bf < -1) {
        if (balanceFactor(node->right) > 0) {
            node->right = rotateRight(node->right); // RL case
        }
        return rotateLeft(node); // RR case
    }

    return node;
}

AVLNode* AVLTreeStore::insertNode(AVLNode* node, const SalesRecord& rec, bool& inserted) {
    if (!node) {
        inserted = true;
        return new AVLNode(rec);
    }

    int cmp = compareKey(rec.totalProfit, rec.orderId,
                         node->data.totalProfit, node->data.orderId);
    if (cmp < 0) {
        node->left = insertNode(node->left, rec, inserted);
    } else if (cmp > 0) {
        node->right = insertNode(node->right, rec, inserted);
    } else {
        // Exact same (profit, orderId) already present: update payload.
        node->data = rec;
        inserted = false;
        return node;
    }

    return rebalance(node);
}

AVLNode* AVLTreeStore::findMinNode(AVLNode* node) {
    while (node && node->left) {
        node = node->left;
    }
    return node;
}

AVLNode* AVLTreeStore::removeByKey(AVLNode* node, double profit, long long orderId, bool& removed) {
    if (!node) {
        return nullptr;
    }

    int cmp = compareKey(profit, orderId, node->data.totalProfit, node->data.orderId);
    if (cmp < 0) {
        node->left = removeByKey(node->left, profit, orderId, removed);
    } else if (cmp > 0) {
        node->right = removeByKey(node->right, profit, orderId, removed);
    } else {
        removed = true;

        // Case 1: 0 or 1 child.
        if (!node->left || !node->right) {
            AVLNode* child = node->left ? node->left : node->right;
            delete node;
            return child;
        }

        // Case 2: 2 children — copy in-order successor and delete it from right subtree.
        AVLNode* successor = findMinNode(node->right);
        node->data = successor->data;
        bool dummyRemoved = false;
        node->right = removeByKey(node->right,
                                  successor->data.totalProfit,
                                  successor->data.orderId,
                                  dummyRemoved);
    }

    return rebalance(node);
}

AVLNode* AVLTreeStore::findNodeByOrderId(AVLNode* node, long long orderId) const {
    if (!node) {
        return nullptr;
    }
    if (node->data.orderId == orderId) {
        return node;
    }

    AVLNode* foundLeft = findNodeByOrderId(node->left, orderId);
    if (foundLeft) {
        return foundLeft;
    }
    return findNodeByOrderId(node->right, orderId);
}

void AVLTreeStore::rangeCollect(const AVLNode* node, double minProfit, double maxProfit,
                                std::vector<SalesRecord>& results) const {
    if (!node) {
        return;
    }

    // Use >= and <= so duplicate profit values in either subtree are never skipped.
    if (node->data.totalProfit >= minProfit) {
        rangeCollect(node->left, minProfit, maxProfit, results);
    }
    if (node->data.totalProfit >= minProfit && node->data.totalProfit <= maxProfit) {
        results.push_back(node->data);
    }
    if (node->data.totalProfit <= maxProfit) {
        rangeCollect(node->right, minProfit, maxProfit, results);
    }
}

void AVLTreeStore::collectTopK(const AVLNode* node, size_t k,
                               std::vector<SalesRecord>& results) const {
    if (!node || results.size() >= k) {
        return;
    }
    // Reverse in-order traversal: right -> root -> left gives descending profit.
    collectTopK(node->right, k, results);
    if (results.size() < k) {
        results.push_back(node->data);
    }
    collectTopK(node->left, k, results);
}

size_t AVLTreeStore::sumStringHeapBytes(const AVLNode* node) const {
    if (!node) {
        return 0;
    }
    return recordHeapBytes(node->data) +
           sumStringHeapBytes(node->left) +
           sumStringHeapBytes(node->right);
}

void AVLTreeStore::insert(const SalesRecord& rec) {
    bool inserted = false;
    root_ = insertNode(root_, rec, inserted);
    if (inserted) {
        ++count_;
    }
}

const SalesRecord* AVLTreeStore::findByOrderId(long long orderId) const {
    // O(N) scan because the tree is keyed by totalProfit, not orderId.
    AVLNode* node = findNodeByOrderId(root_, orderId);
    return node ? &node->data : nullptr;
}

std::vector<SalesRecord> AVLTreeStore::findByProfitRange(double minProfit, double maxProfit) const {
    std::vector<SalesRecord> results;
    if (minProfit <= maxProfit) {
        rangeCollect(root_, minProfit, maxProfit, results);
    }
    return results;
}

bool AVLTreeStore::updateProfit(long long orderId, double newProfit) {
    // Locate node by orderId (O(N)), then delete and re-insert to preserve BST ordering (O(log N)).
    AVLNode* target = findNodeByOrderId(root_, orderId);
    if (!target) {
        return false;
    }

    SalesRecord updated = target->data;
    double oldProfit = updated.totalProfit;
    if (oldProfit == newProfit) {
        return true;
    }

    bool removed = false;
    root_ = removeByKey(root_, oldProfit, orderId, removed);
    if (removed) {
        --count_;
    }

    updated.totalProfit = newProfit;
    insert(updated);
    return true;
}

bool AVLTreeStore::removeByOrderId(long long orderId) {
    // Locate node by orderId (O(N)), then remove by composite key and rebalance (O(log N)).
    AVLNode* target = findNodeByOrderId(root_, orderId);
    if (!target) {
        return false;
    }

    bool removed = false;
    root_ = removeByKey(root_, target->data.totalProfit, orderId, removed);
    if (removed) {
        --count_;
        return true;
    }
    return false;
}

std::vector<SalesRecord> AVLTreeStore::getTopK(size_t k) const {
    std::vector<SalesRecord> results;
    results.reserve(k);
    collectTopK(root_, k, results);
    return results;
}

int AVLTreeStore::getTreeHeight() const {
    return nodeHeight(root_);
}

size_t AVLTreeStore::size() const {
    return count_;
}

size_t AVLTreeStore::getMemoryBytes() const {
    return (count_ * sizeof(AVLNode)) + sumStringHeapBytes(root_);
}

std::string AVLTreeStore::getName() const {
    return "AVLTree";
}
