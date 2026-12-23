#include "AVLTreeStore.h"

AVLTreeStore::AVLTreeStore() {
    root = NULL;
    size = 0;
}

AVLTreeStore::~AVLTreeStore() {
    deleteTree(root);
}

void AVLTreeStore::deleteTree(AVLNode* node) {
    if (node == NULL) {
        return;
    }
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

bool AVLTreeStore::isLess(double profitA, long long idA, double profitB, long long idB) {
    if (profitA != profitB) {
        return profitA < profitB;
    }
    return idA < idB;
}

// ---------- Height and balance ----------

int AVLTreeStore::height(AVLNode* node) {
    if (node == NULL) {
        return 0;
    }
    return node->height;
}

void AVLTreeStore::updateHeight(AVLNode* node) {
    int leftHeight = height(node->left);
    int rightHeight = height(node->right);
    if (leftHeight > rightHeight) {
        node->height = leftHeight + 1;
    } else {
        node->height = rightHeight + 1;
    }
}

// Positive = left side is taller, negative = right side is taller.
int AVLTreeStore::getBalance(AVLNode* node) {
    if (node == NULL) {
        return 0;
    }
    return height(node->left) - height(node->right);
}

// The left child moves up and becomes the new root of this part of the tree.
// Its old right child (middle) becomes the left child of node.
AVLNode* AVLTreeStore::rotateRight(AVLNode* node) {
    AVLNode* newRoot = node->left;
    AVLNode* middle = newRoot->right;

    newRoot->right = node;
    node->left = middle;

    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

// The right child moves up and becomes the new root of this part of the tree.
// Its old left child (middle) becomes the right child of node.
AVLNode* AVLTreeStore::rotateLeft(AVLNode* node) {
    AVLNode* newRoot = node->right;
    AVLNode* middle = newRoot->left;

    newRoot->left = node;
    node->right = middle;

    updateHeight(node);
    updateHeight(newRoot);
    return newRoot;
}

// Fixes the node if one side is more than 1 level taller than the other.
AVLNode* AVLTreeStore::balance(AVLNode* node) {
    updateHeight(node);
    int bal = getBalance(node);

    // Left side too tall.
    if (bal > 1) {
        if (getBalance(node->left) < 0) {
            node->left = rotateLeft(node->left);   // LR case
        }
        return rotateRight(node);                  // LL case
    }

    // Right side too tall.
    if (bal < -1) {
        if (getBalance(node->right) > 0) {
            node->right = rotateRight(node->right); // RL case
        }
        return rotateLeft(node);                    // RR case
    }

    return node;
}

// ---------- Insert and remove ----------

AVLNode* AVLTreeStore::insertNode(AVLNode* node, const SalesRecord& rec) {
    if (node == NULL) {
        AVLNode* newNode = new AVLNode;
        newNode->data = rec;
        newNode->left = NULL;
        newNode->right = NULL;
        newNode->height = 1;
        size++;
        return newNode;
    }

    if (isLess(rec.totalProfit, rec.orderId, node->data.totalProfit, node->data.orderId)) {
        node->left = insertNode(node->left, rec);
    } else if (isLess(node->data.totalProfit, node->data.orderId, rec.totalProfit, rec.orderId)) {
        node->right = insertNode(node->right, rec);
    } else {
        // Same profit and same orderId: just replace the data.
        node->data = rec;
        return node;
    }

    return balance(node);
}

AVLNode* AVLTreeStore::findMin(AVLNode* node) {
    while (node->left != NULL) {
        node = node->left;
    }
    return node;
}

AVLNode* AVLTreeStore::removeNode(AVLNode* node, double profit, long long orderId) {
    if (node == NULL) {
        return NULL;
    }

    if (isLess(profit, orderId, node->data.totalProfit, node->data.orderId)) {
        node->left = removeNode(node->left, profit, orderId);
    } else if (isLess(node->data.totalProfit, node->data.orderId, profit, orderId)) {
        node->right = removeNode(node->right, profit, orderId);
    } else {
        // Found it. Case 1: zero or one child, replace the node with its child.
        if (node->left == NULL || node->right == NULL) {
            AVLNode* child = node->left;
            if (child == NULL) {
                child = node->right;
            }
            delete node;
            size--;
            return child;
        }

        // Case 2: two children. Copy the smallest record of the right side
        // into this node, then remove that record from the right side.
        AVLNode* next = findMin(node->right);
        node->data = next->data;
        node->right = removeNode(node->right, next->data.totalProfit, next->data.orderId);
    }

    return balance(node);
}

// ---------- Searching ----------

// The tree is sorted by profit, not by orderId, so we must visit every node: O(N).
AVLNode* AVLTreeStore::searchById(AVLNode* node, long long orderId) {
    if (node == NULL) {
        return NULL;
    }
    if (node->data.orderId == orderId) {
        return node;
    }

    AVLNode* found = searchById(node->left, orderId);
    if (found != NULL) {
        return found;
    }
    return searchById(node->right, orderId);
}

// Only goes into a side of the tree if it can contain profits in the range.
// count is passed by reference (int&) so every recursive call adds to the same counter.
void AVLTreeStore::collectRange(AVLNode* node, double minProfit, double maxProfit, SalesRecord* results, int& count) {
    if (node == NULL) {
        return;
    }

    // >= and <= (not > and <) so equal profits on either side are not missed.
    if (node->data.totalProfit >= minProfit) {
        collectRange(node->left, minProfit, maxProfit, results, count);
    }
    if (node->data.totalProfit >= minProfit && node->data.totalProfit <= maxProfit) {
        results[count] = node->data;
        count++;
    }
    if (node->data.totalProfit <= maxProfit) {
        collectRange(node->right, minProfit, maxProfit, results, count);
    }
}

// Visits right -> node -> left, which gives profits from highest to lowest.
void AVLTreeStore::collectTopK(AVLNode* node, int k, SalesRecord* results, int& count) {
    if (node == NULL || count >= k) {
        return;
    }
    collectTopK(node->right, k, results, count);
    if (count < k) {
        results[count] = node->data;
        count++;
    }
    collectTopK(node->left, k, results, count);
}

int AVLTreeStore::countStringBytes(AVLNode* node) {
    if (node == NULL) {
        return 0;
    }
    return node->data.extraBytes() + countStringBytes(node->left) + countStringBytes(node->right);
}

// ---------- Public functions ----------

void AVLTreeStore::insert(const SalesRecord& rec) {
    root = insertNode(root, rec);
}

SalesRecord* AVLTreeStore::findByOrderId(long long orderId) {
    AVLNode* node = searchById(root, orderId);
    if (node == NULL) {
        return NULL;
    }
    return &node->data;
}

int AVLTreeStore::findByProfitRange(double minProfit, double maxProfit, SalesRecord* results) {
    int count = 0;
    if (minProfit <= maxProfit) {
        collectRange(root, minProfit, maxProfit, results, count);
    }
    return count;
}

// Profit is the sort key, so changing it in place would break the tree order.
// Instead: remove the old record, change the profit, insert it again.
bool AVLTreeStore::updateProfit(long long orderId, double newProfit) {
    AVLNode* node = searchById(root, orderId);
    if (node == NULL) {
        return false;
    }
    if (node->data.totalProfit == newProfit) {
        return true;
    }

    SalesRecord updated = node->data;
    root = removeNode(root, updated.totalProfit, orderId);
    updated.totalProfit = newProfit;
    root = insertNode(root, updated);
    return true;
}

bool AVLTreeStore::removeByOrderId(long long orderId) {
    AVLNode* node = searchById(root, orderId);
    if (node == NULL) {
        return false;
    }
    root = removeNode(root, node->data.totalProfit, orderId);
    return true;
}

int AVLTreeStore::getTopK(int k, SalesRecord* results) {
    int count = 0;
    collectTopK(root, k, results, count);
    return count;
}

AVLNode* AVLTreeStore::getRoot() {
    return root;
}

int AVLTreeStore::getTreeHeight() {
    return height(root);
}

int AVLTreeStore::getSize() {
    return size;
}

int AVLTreeStore::getMemoryBytes() {
    return size * (int)sizeof(AVLNode) + countStringBytes(root);
}

string AVLTreeStore::getName() {
    return "AVLTree";
}
