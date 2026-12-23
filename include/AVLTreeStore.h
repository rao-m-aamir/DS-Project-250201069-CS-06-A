#pragma once

#include "SalesRecord.h"

struct AVLNode {
    SalesRecord data;
    AVLNode* left;
    AVLNode* right;
    int height;
};

// Self-balancing binary search tree sorted by totalProfit.
// Many orders can have the same profit, so when two profits are equal
// the orderId decides which one comes first.
class AVLTreeStore {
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
    void collectRange(AVLNode* node, double minProfit, double maxProfit, SalesRecord* results, int& count);
    void collectTopK(AVLNode* node, int k, SalesRecord* results, int& count);
    int countStringBytes(AVLNode* node);
    void deleteTree(AVLNode* node);

public:
    AVLTreeStore();
    ~AVLTreeStore();

    // A store must not be copied: both copies would point to the same memory
    // and both destructors would delete it. These lines make copying a compile error.
    AVLTreeStore(const AVLTreeStore&) = delete;
    AVLTreeStore& operator=(const AVLTreeStore&) = delete;

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    // Copies every record with minProfit <= profit <= maxProfit into results,
    // sorted by profit. results must have room for getSize() records.
    // Returns how many were copied.
    int findByProfitRange(double minProfit, double maxProfit, SalesRecord* results);

    // Copies the k records with the highest profit into results, highest first.
    // results must have room for k records. Returns how many were copied.
    int getTopK(int k, SalesRecord* results);

    // The top node of the tree (used by the dashboard to draw the tree).
    AVLNode* getRoot();
    int getTreeHeight();
    int getSize();
    int getMemoryBytes();
    string getName();
};
