#include "backend/LevelGenerator.h"
#include "backend/AVL.h"
#include "backend/MaxHeap.h"
#include <iostream>
#include <algorithm>

bool LevelGenerator::processJson(nlohmann::json& j)
{
    if (!hasGenerator(j))
    {
        return false;
    }

    uint32_t seed = 42;
    if (j.contains("seed"))
    {
        seed = j["seed"].get<uint32_t>();
    }
    else if (j["generator"].contains("seed"))
    {
        seed = j["generator"]["seed"].get<uint32_t>();
    }

    const auto& gen = j.at("generator");
    const int count = gen.value("count", 7);
    const int low = gen.value("minValue", 1);
    const int high = gen.value("maxValue", 90);
    const int initial = gen.value("initialCount", 7);
    const int inserts = gen.value("insertCount", 3);
    const int deletes = gen.value("deleteCount", 3);
    if (count < 1 || count > 512 || initial < 1 || initial > 512 ||
        inserts < 0 || inserts > 512 || deletes < 0 ||
        (gen.contains("deleteCount") && deletes > initial) ||
        high < low || 1LL + high - low > 1000000) return false;
    std::string type = gen.value("type", "");

    if (type == "act1_tree")
    {
        return generateAct1Tree(j, seed, gen);
    }
    else if (type == "act2_bst")
    {
        return generateAct2Bst(j, seed, gen);
    }
    else if (type == "act3_avl")
    {
        return generateAct3Avl(j, seed, gen);
    }
    else if (type == "act4_heap")
    {
        return generateAct4Heap(j, seed, gen);
    }

    return false;
}

// ---------------------------------------------------------
// ACT 1: Binary Tree Generator
// ---------------------------------------------------------
struct SimpleGenNode
{
    int id;
    int value;
    int leftId = -1;
    int rightId = -1;
};

static void collectPreIn(int currId, const std::vector<SimpleGenNode>& nodes, std::vector<int>& pre, std::vector<int>& in)
{
    if (currId == -1) return;
    const SimpleGenNode* n = nullptr;
    for (const auto& item : nodes)
    {
        if (item.id == currId)
        {
            n = &item;
            break;
        }
    }
    if (!n) return;

    pre.push_back(n->value);
    collectPreIn(n->leftId, nodes, pre, in);
    in.push_back(n->value);
    collectPreIn(n->rightId, nodes, pre, in);
}

bool LevelGenerator::generateAct1Tree(nlohmann::json& j, uint32_t seed, const nlohmann::json& gen)
{
    std::mt19937 rng(seed);
    int count = std::clamp(gen.value("count", 7), 6, 15);
    int minVal = gen.value("minValue", 1);
    int maxVal = gen.value("maxValue", 99);
    bool distinct = gen.value("distinct", true);

    std::vector<int> values;
    if (distinct)
        values = generateUniqueValues(count, minVal, maxVal, rng);
    else
        values = generateValues(count, minVal, maxVal, rng);

    if (values.size() < static_cast<size_t>(count)) return false;

    std::vector<SimpleGenNode> nodes(count);
    for (int i = 0; i < count; ++i)
    {
        nodes[i].id = 101 + i;
        nodes[i].value = values[i];
    }

    // Connect into a tree structure
    std::string shape = gen.value("shape", "balanced");
    if (shape == "left_skewed")
    {
        for (int i = 0; i < count - 1; ++i)
            nodes[i].leftId = nodes[i + 1].id;
    }
    else if (shape == "right_skewed")
    {
        for (int i = 0; i < count - 1; ++i)
            nodes[i].rightId = nodes[i + 1].id;
    }
    else if (shape == "random")
    {
        // Build random binary tree topology using rng
        struct Slot { int parentIdx; bool isLeft; };
        std::vector<Slot> slots;
        slots.push_back({ 0, true });
        slots.push_back({ 0, false });
        for (int i = 1; i < count; ++i)
        {
            std::uniform_int_distribution<size_t> sDist(0, slots.size() - 1);
            size_t pick = sDist(rng);
            Slot chosen = slots[pick];
            slots[pick] = slots.back();
            slots.pop_back();

            if (chosen.isLeft) nodes[chosen.parentIdx].leftId = nodes[i].id;
            else               nodes[chosen.parentIdx].rightId = nodes[i].id;

            slots.push_back({ i, true });
            slots.push_back({ i, false });
        }
    }
    else
    {
        // Balanced / binary heap shape
        for (int i = 0; i < count; ++i)
        {
            int leftIdx = 2 * i + 1;
            int rightIdx = 2 * i + 2;
            if (leftIdx < count) nodes[i].leftId = nodes[leftIdx].id;
            if (rightIdx < count) nodes[i].rightId = nodes[rightIdx].id;
        }
    }

    // Populate Level 1.1 "nodes" array format
    nlohmann::json nodeArr = nlohmann::json::array();
    for (const auto& n : nodes)
    {
        nlohmann::json item;
        item["id"] = n.id;
        item["value"] = n.value;
        item["left"] = n.leftId;
        item["right"] = n.rightId;
        nodeArr.push_back(item);
    }
    j["nodes"] = nodeArr;
    j["rootId"] = nodes[0].id;
    j["totalNodes"] = count;

    // Also populate preorderSequence & inorderSequence (used by 1.2, 1.3, 1.4, 1.5)
    std::vector<int> pre, in;
    collectPreIn(nodes[0].id, nodes, pre, in);
    j["preorderSequence"] = pre;
    j["inorderSequence"] = in;

    // Level 1.4 requires roomA and roomB
    if (j.contains("roomA") || gen.contains("roomA") || j.value("levelId", "") == "1.4")
    {
        // Pick two distinct non-root nodes deterministically from rng
        if (count >= 4)
        {
            std::uniform_int_distribution<int> nDist(1, count - 1);
            int idxA = nDist(rng);
            int idxB = nDist(rng);
            while (idxB == idxA)
            {
                idxB = nDist(rng);
            }
            j["roomA"] = values[idxA];
            j["roomB"] = values[idxB];
        }
    }

    return true;
}

// ---------------------------------------------------------
// ACT 2: BST Generator
// ---------------------------------------------------------
bool LevelGenerator::generateAct2Bst(nlohmann::json& j, uint32_t seed, const nlohmann::json& gen)
{
    std::mt19937 rng(seed);
    int count = gen.value("count", 7);
    int minVal = gen.value("minValue", 10);
    int maxVal = gen.value("maxValue", 90);
    std::string shape = gen.value("shape", "random");

    std::vector<int> keys;
    if (shape == "skewed")
    {
        // Sorted ascending or descending for skewed tree
        keys = generateUniqueValues(count, minVal, maxVal, rng);
        std::sort(keys.begin(), keys.end());
    }
    else
    {
        keys = generateUniqueValues(count, minVal, maxVal, rng);
    }

    if (keys.size() < static_cast<size_t>(count)) return false;

    // Check specific Level needs:
    // Level 2.1: keys + target
    if (j.contains("target") || gen.contains("hasTarget"))
    {
        j["keys"] = keys;
        // Compute BST depth of each key (root = 1) so target is never a trivial direct child of root when deeper nodes exist
        struct BstDepthNode { int val; int left = -1; int right = -1; int depth = 1; };
        std::vector<BstDepthNode> sim;
        sim.reserve(keys.size());
        int maxDepth = 1;
        for (int k : keys)
        {
            if (sim.empty())
            {
                sim.push_back({k, -1, -1, 1});
                continue;
            }
            int cur = 0;
            int d = 1;
            while (true)
            {
                d++;
                if (k < sim[cur].val)
                {
                    if (sim[cur].left == -1)
                    {
                        sim[cur].left = static_cast<int>(sim.size());
                        sim.push_back({k, -1, -1, d});
                        break;
                    }
                    cur = sim[cur].left;
                }
                else
                {
                    if (sim[cur].right == -1)
                    {
                        sim[cur].right = static_cast<int>(sim.size());
                        sim.push_back({k, -1, -1, d});
                        break;
                    }
                    cur = sim[cur].right;
                }
            }
            if (d > maxDepth) maxDepth = d;
        }

        std::vector<int> candidates;
        for (const auto& node : sim)
        {
            if (node.depth >= 3)
            {
                candidates.push_back(node.val);
            }
        }
        if (candidates.empty())
        {
            for (const auto& node : sim)
            {
                if (node.depth == maxDepth)
                {
                    candidates.push_back(node.val);
                }
            }
        }

        std::uniform_int_distribution<size_t> tDist(0, candidates.size() - 1);
        j["target"] = candidates[tDist(rng)];
    }
    // Level 2.2: initialKeys + insertKeys
    else if ((j.contains("initialKeys") && j.contains("insertKeys")) || gen.contains("insertCount"))
    {
        int initialCount = gen.value("initialCount", 5);
        int insertCount = gen.value("insertCount", 3);
        int totalNeeded = initialCount + insertCount;
        std::vector<int> allKeys = generateUniqueValues(totalNeeded, minVal, maxVal, rng);
        if (allKeys.size() != static_cast<size_t>(totalNeeded)) return false;
        std::vector<int> initK(allKeys.begin(), allKeys.begin() + initialCount);
        std::vector<int> insK(allKeys.begin() + initialCount, allKeys.end());
        j["initialKeys"] = initK;
        j["insertKeys"] = insK;
    }
    // Level 2.3: initialKeys + deleteKeys
    else if ((j.contains("initialKeys") && j.contains("deleteKeys")) || gen.contains("deleteCount"))
    {
        int initialCount = gen.value("initialCount", 7);
        int deleteCount = gen.value("deleteCount", 3);
        keys = generateUniqueValues(initialCount, minVal, maxVal, rng);
        if (deleteCount > static_cast<int>(keys.size()) || initialCount != static_cast<int>(keys.size())) return false;
        j["initialKeys"] = keys;
        std::vector<int> delCandidates = keys;
        deterministicShuffle(delCandidates, rng);
        delCandidates.resize(deleteCount);
        // Exercise all three cases in sequence when a full deletion challenge is requested.
        if (deleteCount == 3 && initialCount >= 5)
        {
            for (int attempt = 0; attempt < 100; ++attempt)
            {
                BST probe;
                for (int key : keys) probe.insert(key);
                std::vector<int> chosen;
                for (int kind : {0, 1, 2})
                {
                    for (int key : keys)
                    {
                        if (probe.deleteCase(key) != kind) continue;
                        chosen.push_back(key);
                        probe.remove(key);
                        break;
                    }
                }
                if (chosen.size() == 3)
                {
                    j["initialKeys"] = keys;
                    delCandidates = chosen;
                    break;
                }
                deterministicShuffle(keys, rng);
            }
        }
        j["deleteKeys"] = delCandidates;
    }
    // Level 2.4: Range Raid: keys, lo, hi
    else if (j.contains("lo") && j.contains("hi"))
    {
        j["keys"] = keys;
        std::vector<int> sortedK = keys;
        std::sort(sortedK.begin(), sortedK.end());
        int loIdx = count / 4;
        int hiIdx = (count * 3) / 4;
        if (loIdx >= hiIdx) hiIdx = loIdx + 1;
        if (hiIdx >= count) hiIdx = count - 1;
        j["lo"] = sortedK[loIdx];
        j["hi"] = sortedK[hiIdx];
    }
    // Level 2.5: The Lazy Architect: skewed keys + targets
    else if (gen.contains("targetCount") || j.contains("targets"))
    {
        j["keys"] = keys;
        int tCount = gen.value("targetCount", 2);
        if (tCount < 1 || tCount > count) return false;
        std::vector<int> targets;
        std::vector<int> cand = keys;
        deterministicShuffle(cand, rng);
        for (int i = 0; i < tCount && i < static_cast<int>(cand.size()); ++i)
        {
            targets.push_back(cand[i]);
        }
        j["targets"] = targets;
    }
    else
    {
        j["keys"] = keys;
    }

    return true;
}

// ---------------------------------------------------------
// ACT 3: AVL Tree Generator (with retry loop for required cases)
// ---------------------------------------------------------
bool LevelGenerator::generateAct3Avl(nlohmann::json& j, uint32_t baseSeed, const nlohmann::json& gen)
{
    std::string targetCase = gen.value("targetCase", "any"); // "LL", "RR", "LR", "RL", "badges", "kth"
    int count = gen.value("count", 5);
    int minVal = gen.value("minValue", 10);
    int maxVal = gen.value("maxValue", 80);

    // Level 3.3 is the double-rotation challenge. Keep explicit LR/RL choices.
    if (j.contains("levelId") && j["levelId"] == "3.3" && (targetCase == "LL" || targetCase == "RR"))
        targetCase = (baseSeed % 2 == 0) ? "LR" : "RL";
    if (targetCase != "insert_predict" && 1LL + maxVal - minVal < count) return false;
    for (uint32_t attempt = 0; attempt < 50; ++attempt)
    {
        uint32_t curSeed = baseSeed + attempt;
        std::mt19937 rng(curSeed);

        if (targetCase == "badges")
        {
            // Level 3.1: Needs at least one unbalanced node in unrotated BST/AVL
            std::vector<int> keys = generateUniqueValues(count, minVal, maxVal, rng);
            AVL avl;
            for (int k : keys) avl.BST::insert(k);
            avl.updateHeights();
            int unbCount = 0;
            int* unbArr = avl.getUnbalancedNodes(unbCount);
            if (unbArr) delete[] unbArr;

            if (unbCount >= 1)
            {
                j["keys"] = keys;
                return true;
            }
        }
        else if (targetCase == "LL" || targetCase == "RR" || targetCase == "LR" || targetCase == "RL")
        {
            // Levels 3.2, 3.3: Insertion sequence that creates exactly this rotation case
            int expectedProb = (targetCase == "LL") ? 0 : (targetCase == "RR") ? 1 : (targetCase == "LR") ? 2 : 3;

            std::vector<int> keys = generateUniqueValues(count, minVal, maxVal, rng);
            AVL avl;
            for (int k : keys) avl.BST::insert(k);
            avl.updateHeights();

            TreeNode* unb = avl.findUnbalancedNode();
            if (unb != nullptr)
            {
                int p = avl.getProblem(unb);
                if (p == expectedProb)
                {
                    j["keys"] = keys;
                    return true;
                }
            }
        }
        else if (targetCase == "insert_predict")
        {
            // Level 3.4: Initial keys + insert keys
            int initCount = gen.value("initialCount", 5);
            int insCount = gen.value("insertCount", 3);
            std::vector<int> allKeys = generateUniqueValues(initCount + insCount, minVal, maxVal, rng);
            if (allKeys.size() != static_cast<size_t>(initCount + insCount)) return false;
            std::vector<int> initK(allKeys.begin(), allKeys.begin() + initCount);
            std::vector<int> insK(allKeys.begin() + initCount, allKeys.end());
            j["keys"] = initK;
            j["insertKeys"] = insK;
            return true;
        }
        else if (targetCase == "kth")
        {
            // Level 3.5: Keys + k
            std::vector<int> keys = generateUniqueValues(count, minVal, maxVal, rng);
            int k = gen.value("k", 3);
            if (k > count) k = count;
            j["keys"] = keys;
            j["k"] = k;
            return true;
        }
        else
        {
            std::vector<int> keys = generateUniqueValues(count, minVal, maxVal, rng);
            j["keys"] = keys;
            return true;
        }
    }

    return false; // None of 50 seeds produced required AVL case
}

// ---------------------------------------------------------
// ACT 4: Heap Generator
// ---------------------------------------------------------
bool LevelGenerator::generateAct4Heap(nlohmann::json& j, uint32_t seed, const nlohmann::json& gen)
{
    std::mt19937 rng(seed);
    int count = gen.value("count", 7);
    int minVal = gen.value("minValue", 10);
    int maxVal = gen.value("maxValue", 99);
    std::string condition = gen.value("condition", "random"); // "random", "reverse_sorted", "already_heap", "duplicate_heavy"

    if (maxVal < minVal || (condition != "duplicate_heavy" && 1LL + maxVal - minVal < count)) return false;
    std::vector<int> values;
    if (condition == "duplicate_heavy")
    {
        // Smaller range to force duplicates
        values = generateValues(count, minVal, static_cast<int>(std::min<long long>(maxVal, 1LL * minVal + count / 2)), rng);
    }
    else if (condition == "reverse_sorted")
    {
        values = generateUniqueValues(count, minVal, maxVal, rng);
        std::sort(values.begin(), values.end()); // ascending order is worst-case for max-heap build
    }
    else if (condition == "already_heap")
    {
        values = generateUniqueValues(count, minVal, maxVal, rng);
        MaxHeap mh(values.data(), static_cast<int>(values.size()));
        mh.buildMaxHeap();
        for (int i = 0; i < count; ++i)
        {
            values[i] = mh.getAt(i);
        }
    }
    else
    {
        // Standard random non-heap array
        values = generateUniqueValues(count, minVal, maxVal, rng);
    }

    // Ensure it's not accidentally already a max-heap unless requested
    if (condition != "already_heap" && count >= 3)
    {
        MaxHeap testHeap(values.data(), static_cast<int>(values.size()));
        if (testHeap.isMaxHeap())
        {
            // Swap root with smaller element to break max-heap property
            std::swap(values[0], values[count - 1]);
        }
    }

    j["values"] = values;
    return true;
}
