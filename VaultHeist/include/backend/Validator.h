#pragma once
#include "backend/BinaryTree.h"
#include "backend/BST.h"
#include "backend/AVL.h"
#include "backend/MaxHeap.h"

class Validator
{
public:
    static bool isBinaryTreeValid(TreeNode* root);
    static bool isBST(TreeNode* root, long long minVal = -2147483649LL, long long maxVal = 2147483648LL);
    static bool isAVL(TreeNode* root);
    static bool isHeap(const MaxHeap& heap);
    static int recomputeHeight(TreeNode* node);
    static int recomputeSize(TreeNode* node);
};
