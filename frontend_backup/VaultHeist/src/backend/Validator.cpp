#include "backend/Validator.h"
#include <cmath>
#include <algorithm>

#include <unordered_set>
#include <vector>

bool Validator::isBinaryTreeValid(TreeNode* root)
{
    std::unordered_set<TreeNode*> seen;
    std::vector<TreeNode*> pending{root};
    while (!pending.empty())
    {
        auto n = pending.back();
        pending.pop_back();
        if (!n) continue;
        if (!seen.insert(n).second) return false;
        pending.push_back(n->left);
        pending.push_back(n->right);
    }
    return true;
}

bool Validator::isBST(TreeNode* root, long long minVal, long long maxVal)
{
    if (!isBinaryTreeValid(root)) return false;
    std::vector<TreeNode*> path;
    while (root || !path.empty())
    {
        while (root)
        {
            path.push_back(root);
            root = root->left;
        }
        root = path.back();
        path.pop_back();
        if (root->val <= minVal || root->val >= maxVal) return false;
        minVal = root->val;
        root = root->right;
    }
    return true;
}

int Validator::recomputeHeight(TreeNode* node)
{
    int height = 0;
    std::vector<std::pair<TreeNode*, int>> stack{{node, 1}};
    while (!stack.empty())
    {
        auto [n, depth] = stack.back();
        stack.pop_back();
        if (!n) continue;
        height = std::max(height, depth);
        if (n->left) stack.emplace_back(n->left, depth+1);
        if (n->right) stack.emplace_back(n->right, depth+1);
    }
    return height;
}

int Validator::recomputeSize(TreeNode* node)
{
    if (!node) return 0;
    return 1 + recomputeSize(node->left) + recomputeSize(node->right);
}

bool Validator::isAVL(TreeNode* root)
{
    if (!isBST(root)) return false;
    auto check = [](auto& self, TreeNode* n) -> bool {
        if (!n) return true;
        if (!self(self,n->left) || !self(self,n->right)) return false;
        int l = n->left ? n->left->height : 0;
        int r = n->right ? n->right->height : 0;
        int size = 1 + (n->left ? n->left->size : 0) + (n->right ? n->right->size : 0);
        return std::abs(l-r) <= 1 && n->height == 1 + std::max(l,r) && n->size == size;
    };
    return check(check,root);
}

bool Validator::isHeap(const MaxHeap& heap)
{
    return heap.isMaxHeap();
}
