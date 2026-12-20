#ifndef AVL_TREE_STORE_H
#define AVL_TREE_STORE_H

#include "IDataStore.h"

struct AVLNode {
    SalesRecord data;
    AVLNode* left;
    AVLNode* right;
    int height;

    explicit AVLNode(const SalesRecord& rec)
        : data(rec), left(nullptr), right(nullptr), height(1) {}
};

// Self-balancing AVL tree keyed by (totalProfit, orderId).
// Using orderId as tie-breaker safely supports duplicate profit values.
class AVLTreeStore : public IDataStore {
private:
    AVLNode* root_;
    size_t count_;

    // Key comparison: returns -1 if A < B, 0 if equal, +1 if A > B.
    static int compareKey(double profitA, long long idA,
                          double profitB, long long idB);

    // Height & balance helpers.
    static int nodeHeight(const AVLNode* node);
    static void updateHeight(AVLNode* node);
    static int balanceFactor(const AVLNode* node);

    // Single rotations (LL and RR cases).
    static AVLNode* rotateRight(AVLNode* y);
    static AVLNode* rotateLeft(AVLNode* x);
    static AVLNode* rebalance(AVLNode* node);

    // Recursive tree operations.
    AVLNode* insertNode(AVLNode* node, const SalesRecord& rec, bool& inserted);
    AVLNode* removeByKey(AVLNode* node, double profit, long long orderId, bool& removed);
    static AVLNode* findMinNode(AVLNode* node);

    AVLNode* findNodeByOrderId(AVLNode* node, long long orderId) const;
    void rangeCollect(const AVLNode* node, double minProfit, double maxProfit,
                      std::vector<SalesRecord>& results) const;
    void collectTopK(const AVLNode* node, size_t k,
                     std::vector<SalesRecord>& results) const;
    size_t sumStringHeapBytes(const AVLNode* node) const;
    void destroyTree(AVLNode* node);

public:
    AVLTreeStore();
    ~AVLTreeStore() override;

    // Disable copying to prevent double-free of tree nodes.
    AVLTreeStore(const AVLTreeStore&) = delete;
    AVLTreeStore& operator=(const AVLTreeStore&) = delete;

    void insert(const SalesRecord& rec) override;
    const SalesRecord* findByOrderId(long long orderId) const override;
    std::vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit) const override;
    bool updateProfit(long long orderId, double newProfit) override;
    bool removeByOrderId(long long orderId) override;

    // Returns the K highest-profit records in descending order in O(log N + K).
    std::vector<SalesRecord> getTopK(size_t k) const;

    int getTreeHeight() const;
    size_t size() const override;
    size_t getMemoryBytes() const override;
    std::string getName() const override;
};

#endif // AVL_TREE_STORE_H
