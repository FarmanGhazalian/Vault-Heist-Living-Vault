#include "backend/BST.h"
#include <vector>

TreeNode** BST::locate(int key)
{
    events.clear();
    auto link = &getRoot();
    while (*link)
    {
        auto node = *link;
        if (events.enabled) events.add(EV_COMPARE, node->val, -1, key,
            key == node->val ? CMP_EQUAL : key < node->val ? CMP_LESS : CMP_GREATER);
        if (key == node->val) break;
        link = key < node->val ? &node->left : &node->right;
    }
    return link;
}

TreeNode* BST::search(int key)
{
    return *locate(key);
}

TreeNode* BST::kthSmallest(int k)
{
    if (k <= 0) return nullptr;
    std::vector<TreeNode*> path;
    TreeNode* n = getRoot();
    while (n || !path.empty())
    {
        while (n)
        {
            path.push_back(n);
            n = n->left;
        }
        n = path.back();
        path.pop_back();
        if (--k == 0) return n;
        n = n->right;
    }
    return nullptr;
}

bool BST::insert(int key)
{
    auto link = locate(key);
    if (*link) return false;
    *link = new TreeNode(key, key);
    events.add(EV_INSERT, key, -1, key);
    return true;
}

TreeNode* BST::findMin(TreeNode* node) const
{
	if (node == NULL)
	{
		return NULL;
	}
	while (node->left != NULL)
	{
		node = node->left;
	}
	return node;
}

TreeNode* BST::inorderSuccessor(TreeNode* node)
{
	if (node == NULL || node->right == NULL)
	{
		return NULL;
	}
	return findMin(node->right);
}

int BST::deleteCase(int key)
{
	TreeNode* node = search(key);
	if (node == NULL)
	{
		return -1;
	}
	if (node->left == NULL && node->right == NULL)
	{
		return 0;
	}
	if (node->left != NULL && node->right != NULL)
	{
		return 2;
	}
	return 1;
}

bool BST::remove(int key)
{
    auto link = locate(key);
    if (!*link) return false;
    if ((*link)->left && (*link)->right)
    {
        auto target = *link;
        link = &target->right;
        while ((*link)->left) link = &(*link)->left;
        events.add(EV_SWAP_VALUE, key, (*link)->val, -1, -1, -1, -1, key, (*link)->val);
        target->val = (*link)->val;
        target->NodeId = (*link)->NodeId;
    }
    auto removed = *link;
    *link = removed->left ? removed->left : removed->right;
    events.add(EV_UNLINK, removed->val, *link ? (*link)->val : -1, removed->val);
    delete removed;
    return true;
}

int BST::countRangeHelper(TreeNode* node, int lo, int hi) const
{
	if (node == NULL)
	{
		return 0;
	}
	int count = 0;
	if (node->val > lo)
	{
		count += countRangeHelper(node->left, lo, hi);
	}
	if (node->val >= lo && node->val <= hi)
	{
		count++;
	}
	if (node->val < hi)
	{
		count += countRangeHelper(node->right, lo, hi);
	}
	return count;
}

void BST::rangeHelper(TreeNode* node, int lo, int hi, int* arr, int& count) const
{
	if (node == NULL)
	{
		return;
	}
	if (node->val > lo)
	{
		rangeHelper(node->left, lo, hi, arr, count);
	}
	if (node->val >= lo && node->val <= hi)
	{
		arr[count] = node->val;
		count++;
	}
	if (node->val < hi)
	{
		rangeHelper(node->right, lo, hi, arr, count);
	}
}

int* BST::rangeToArray(int lo, int hi, int& count)
{
	int total = countRangeHelper(getRoot(), lo, hi);
	count = 0;
	if (total == 0)
	{
		return NULL;
	}
	int* arr = new int[total];
	rangeHelper(getRoot(), lo, hi, arr, count);
	return arr;
}

int* BST::getInsertPath(int key, int& length)
{
	length = 0;
	TreeNode* curr = getRoot();
	if (curr == NULL)
	{
		return NULL;
	}

	int count = 0;
	while (curr != NULL)
	{
		count++;
		if (key < curr->val)
		{
			if (curr->left == NULL)
			{
				break;
			}
			curr = curr->left;
		}
		else if (key > curr->val)
		{
			if (curr->right == NULL)
			{
				break;
			}
			curr = curr->right;
		}
		else
		{
			break;
		}
	}

	int* path = new int[count];
	curr = getRoot();
	for (int i = 0; i < count; i++)
	{
		path[i] = curr->val;
		if (key < curr->val)
		{
			if (curr->left == NULL)
			{
				break;
			}
			curr = curr->left;
		}
		else if (key > curr->val)
		{
			if (curr->right == NULL)
			{
				break;
			}
			curr = curr->right;
		}
		else
		{
			break;
		}
	}
	length = count;
	return path;
}

bool BST::isVisitedByPrunedRange(int key, int lo, int hi)
{
	TreeNode* curr = getRoot();
	if (curr == NULL) return false;

	while (curr != NULL)
	{
		if (curr->val == key)
		{
			return true;
		}

		if (key < curr->val)
		{
			// Left step allowed only if curr->val > lo
			if (curr->val <= lo)
			{
				return false;
			}
			curr = curr->left;
		}
		else
		{
			// Right step allowed only if curr->val < hi
			if (curr->val >= hi)
			{
				return false;
			}
			curr = curr->right;
		}
	}
	return false;
}
