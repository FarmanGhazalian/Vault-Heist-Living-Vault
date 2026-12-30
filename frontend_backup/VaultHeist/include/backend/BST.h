#pragma once
#include "backend/BinaryTree.h"

class BST : public BinaryTree
{
private:
    TreeNode** locate(int key);
	void rangeHelper(TreeNode* node, int lo, int hi, int* arr, int& count) const;
	int countRangeHelper(TreeNode* node, int lo, int hi) const;
	TreeNode* findMin(TreeNode* node) const;

public:
	BST() : BinaryTree() {}
	~BST() {}

	TreeNode* search(int key);
    virtual TreeNode* kthSmallest(int k);
    virtual bool insert(int key);
	virtual bool remove(int key);
	int deleteCase(int key);
	TreeNode* inorderSuccessor(TreeNode* node);
	int* rangeToArray(int lo, int hi, int& count);
	int* getInsertPath(int key, int& length);
	bool isVisitedByPrunedRange(int key, int lo, int hi);
};
