#include "backend/MaxHeap.h"

MaxHeap::MaxHeap()
{
    events.enabled = false;
	data = NULL;
	count = 0;
	heapSize = 0;
}

MaxHeap::MaxHeap(int* values, int n)
{
	events.enabled = false;
    if (!values || n < 0) n = 0;
    count = n;
	heapSize = n;
	if (n > 0 && values != NULL)
	{
		data = new int[n];
		for (int i = 0; i < n; i++)
		{
			data[i] = values[i];
		}
	}
	else
	{
		data = NULL;
	}
}

MaxHeap::MaxHeap(const MaxHeap& other) : comparisons(other.comparisons), swaps(other.swaps), events(other.events)
{
	count = other.count;
	heapSize = other.heapSize;
	if (count > 0 && other.data != NULL)
	{
		data = new int[count];
		for (int i = 0; i < count; i++)
		{
			data[i] = other.data[i];
		}
	}
	else
	{
		data = NULL;
	}
}

MaxHeap& MaxHeap::operator=(const MaxHeap& other)
{
	if (this != &other)
	{
        comparisons = other.comparisons;
        swaps = other.swaps;
        events = other.events;
		if (data != NULL)
		{
			delete[] data;
			data = NULL;
		}

		count = other.count;
		heapSize = other.heapSize;
		if (count > 0 && other.data != NULL)
		{
			data = new int[count];
			for (int i = 0; i < count; i++)
			{
				data[i] = other.data[i];
			}
		}
		else
		{
			data = NULL;
		}
	}
	return *this;
}

MaxHeap::~MaxHeap()
{
	if (data != NULL)
	{
		delete[] data;
		data = NULL;
	}
}

int MaxHeap::getAt(int i) const
{
	if (i >= 0 && i < count && data != NULL)
	{
		return data[i];
	}
	return -1;
}

int MaxHeap::getCount() const
{
	return count;
}

int MaxHeap::getHeapSize() const
{
	return heapSize;
}

void MaxHeap::swapValues(int i, int j)
{
	if (data == NULL || i < 0 || i >= count || j < 0 || j >= count)
	{
		return;
	}
	++swaps;
    events.add(EV_HEAP_SWAP, i, j, -1, -1, -1, -1, data[i], data[j]);
    int temp = data[i];
	data[i] = data[j];
	data[j] = temp;
}

void MaxHeap::siftDown(int i, int size)
{
	if (!data || i < 0 || i >= size || size > count) return;
    events.add(EV_HEAPIFY_START, i, size);
    while (i < size / 2)
	{
		int largest = i;
		int left = 2 * i + 1;
		int right = 2 * i + 2;

		comparisons += 1 + (right < size);
		if (left < size && data[left] > data[largest])
		{
			largest = left;
		}
		if (right < size && data[right] > data[largest])
		{
			largest = right;
		}

		if (largest != i)
		{
			swapValues(i, largest);
			i = largest;
		}
		else
		{
			break;
		}
	}
    events.add(EV_HEAPIFY_DONE, i, size);
}

void MaxHeap::siftUp(int i)
{
	if (!data || i < 0 || i >= heapSize)
	{
		return;
	}

	while (i > 0)
	{
		int parent = (i - 1) / 2;
		if (data[i] > data[parent])
		{
			swapValues(i, parent);
			i = parent;
		}
		else
		{
			break;
		}
	}
}

void MaxHeap::buildMaxHeap()
{
    events.clear();
    events.add(EV_HEAP_BUILD, count);
    heapSize = count;
	if (data == NULL || count <= 1)
	{
		return;
	}
	for (int i = count / 2 - 1; i >= 0; i--)
	{
		siftDown(i, count);
	}
	heapSize = count;
}

int MaxHeap::extractMax()
{
	if (data == NULL || heapSize <= 0)
	{
		return -1;
	}

	events.clear();
    int maxVal = data[0];
    events.add(EV_EXTRACT_MAX, 0, heapSize - 1, maxVal);
	swapValues(0, heapSize - 1);
	heapSize--;
	siftDown(0, heapSize);

	return maxVal;
}

void MaxHeap::heapSort()
{
    comparisons = swaps = 0;

	buildMaxHeap();

	for (int i = count - 1; i > 0; i--)
	{
		swapValues(0, i);
        events.add(EV_MARK_SORTED, i);
        events.add(EV_HEAP_SIZE_CHANGE, i);
		siftDown(0, i);
	}
	heapSize = 0;
    events.add(EV_HEAP_SORT_COMPLETE);
}

bool MaxHeap::isMaxHeap() const
{
	if (data == NULL || heapSize <= 1)
	{
		return true;
	}

	for (int i = 0; i < heapSize / 2; i++)
	{
		int left = 2 * i + 1;
		int right = 2 * i + 2;

		if (left < heapSize && data[left] > data[i])
		{
			return false;
		}
		if (right < heapSize && data[right] > data[i])
		{
			return false;
		}
	}
	return true;
}

bool MaxHeap::isValidSwap(int i, int j) const
{
	if (data == NULL || i < 0 || i >= heapSize || j < 0 || j >= heapSize || i == j)
	{
		return false;
	}

	int p = -1;
	int c = -1;

	if ((i - 1) / 2 == j)
	{
		p = j;
		c = i;
	}
	else if ((j - 1) / 2 == i)
	{
		p = i;
		c = j;
	}
	else
	{
		return false;
	}

	if (data[c] <= data[p])
	{
		return false;
	}

	int left = 2 * p + 1;
	int right = 2 * p + 2;
	int sibling = (c == left) ? right : left;

	if (sibling < heapSize && data[sibling] > data[c])
	{
		return false;
	}

	return true;
}

bool MaxHeap::isExtractSwap(int i, int j) const
{
	if (heapSize < 2)
	{
		return false;
	}
	return (i == 0 && j == heapSize - 1) || (i == heapSize - 1 && j == 0);
}

void MaxHeap::extractSwap()
{
	if (heapSize >= 2)
	{
		swapValues(0, heapSize - 1);
		heapSize--;
	}
}

bool MaxHeap::isSorted() const
{
	if (data == NULL || count <= 1)
	{
		return true;
	}
	for (int i = 0; i < count - 1; i++)
	{
		if (data[i] > data[i + 1])
		{
			return false;
		}
	}
	return true;
}

int MaxHeap::countBuildSwaps() const
{
	if (data == NULL || count <= 1)
	{
		return 0;
	}

	MaxHeap copy(*this);
	int swaps = 0;
	for (int i = copy.count / 2 - 1; i >= 0; i--)
	{
		int curr = i;
		while (true)
		{
			int largest = curr;
			int left = 2 * curr + 1;
			int right = 2 * curr + 2;

			if (left < copy.count && copy.data[left] > copy.data[largest])
			{
				largest = left;
			}
			if (right < copy.count && copy.data[right] > copy.data[largest])
			{
				largest = right;
			}

			if (largest != curr)
			{
				copy.swapValues(curr, largest);
				swaps++;
				curr = largest;
			}
			else
			{
				break;
			}
		}
	}
	return swaps;
}

int MaxHeap::countSortSwaps() const
{
	if (data == NULL || count <= 1)
	{
		return 0;
	}

	MaxHeap copy(*this);
	if (!copy.isMaxHeap())
	{
		copy.buildMaxHeap();
	}

	int swaps = 0;
	int sz = copy.count;
	while (sz > 1)
	{
		copy.swapValues(0, sz - 1);
		swaps++;
		sz--;

		int curr = 0;
		while (true)
		{
			int largest = curr;
			int left = 2 * curr + 1;
			int right = 2 * curr + 2;

			if (left < sz && copy.data[left] > copy.data[largest])
			{
				largest = left;
			}
			if (right < sz && copy.data[right] > copy.data[largest])
			{
				largest = right;
			}

			if (largest != curr)
			{
				copy.swapValues(curr, largest);
				swaps++;
				curr = largest;
			}
			else
			{
				break;
			}
		}
	}
	return swaps;
}
