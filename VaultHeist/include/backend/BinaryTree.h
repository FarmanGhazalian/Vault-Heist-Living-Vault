#pragma once
#include<iostream>
#include "backend/EventLog.h"
#include"backend/TreeNode.h"
using namespace std;

class BinaryTree
{
private:

	TreeNode* root;
	int countNodes(TreeNode* root);
	void destroytreeHelper(TreeNode* root);
	void preorderHelper(TreeNode* node, int * arr, int& index);
	void inorderHelper(TreeNode* node, int* arr, int& index);
	void postorderHelper(TreeNode* node, int* arr, int& index);
	void levelOrderHelper(TreeNode* root, int* arr, int& index);
	TreeNode* buildFromPreInHelper(int pre[], int in[], int& preIndex, int start, int end);
	TreeNode* buildFromPosInHelper(int pos[], int in[], int& posIndex, int start, int end);
	int heightHelper(TreeNode* root);
	int diameterHelper(TreeNode* root, int& dia);
	bool PathToHelper(TreeNode* root, int target, int* arr, int& pathSize);
	TreeNode* lcaHelper(TreeNode* root, int a, int b);
	
	bool isSameTreeHelper(TreeNode* a, TreeNode* b);
	bool isSymmetricHelper(TreeNode* a, TreeNode* b);
	TreeNode* cloneHelper(TreeNode* root);
	TreeNode* findNodeHelper(TreeNode* root,int val);

public:
	EventLog events; // Latest operation, disabled by default.
	void MirrorHelper(TreeNode* root);
	BinaryTree();
	BinaryTree(const BinaryTree& other);
	BinaryTree& operator=(const BinaryTree& other);
	virtual ~BinaryTree();

	TreeNode*& getRoot();

	void setRoot(TreeNode* newRoot);
	int *preorderRecursive();
	int *inorderRecursive();
	int *postorderRecursive();
	int *levelOrder();

	int* preorderIterative();
	int* inorderIterative();
	int* postorderIterative();
	void insert(int val);
	void buildFromPreIn(int pre[], int in[], int size);
	void buildFromPosIn(int pos[], int in[], int size);
	int TreeHeight(TreeNode* root);
	int height();
	int diameter();
	int* pathTo(int target);
	TreeNode* lca(int a, int b);
	void Mirror();
	bool isSame(BinaryTree& other);
	bool isSymmetric();
	BinaryTree clone();
	void destroyTree();
	TreeNode* generateRandomtree(int n);
	TreeNode* findNode(int value);


	bool fillPath(TreeNode* curr, int target, int arr[], int& idx) const;

	int* getPath(TreeNode* lca, int nodeA, int nodeB, int& length) const;
};
