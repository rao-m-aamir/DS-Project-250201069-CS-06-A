#ifndef AVL_TREE_STORE_H
#define AVL_TREE_STORE_H

#include "DataStore.h"

struct AVLNode {
    SalesRecord data;
    AVLNode* left;
    AVLNode* right;
    int height;
};

// Self-balancing binary search tree sorted by totalProfit.
// Many orders can have the same profit, so when two profits are equal
// the orderId decides which one comes first.
class AVLTreeStore : public DataStore {
    AVLNode* root;
    int size;

    // Is (profitA, idA) smaller than (profitB, idB)?
    bool isLess(double profitA, long long idA, double profitB, long long idB);

    int height(AVLNode* node);
    void updateHeight(AVLNode* node);
    int getBalance(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* balance(AVLNode* node);

    AVLNode* insertNode(AVLNode* node, const SalesRecord& rec);
    AVLNode* removeNode(AVLNode* node, double profit, long long orderId);
    AVLNode* findMin(AVLNode* node);
    AVLNode* searchById(AVLNode* node, long long orderId);
    void collectRange(AVLNode* node, double minProfit, double maxProfit, vector<SalesRecord>& results);
    void collectTopK(AVLNode* node, int k, vector<SalesRecord>& results);
    int countStringBytes(AVLNode* node);
    void deleteTree(AVLNode* node);

public:
    AVLTreeStore();
    ~AVLTreeStore();

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    // The k records with the highest profit, highest first.
    vector<SalesRecord> getTopK(int k);
    int getTreeHeight();

    int getSize();
    int getMemoryBytes();
    string getName();
};

#endif
