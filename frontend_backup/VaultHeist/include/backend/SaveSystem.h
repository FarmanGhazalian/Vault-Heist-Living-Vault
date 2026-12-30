#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include "backend/PlayerAction.h"

class TreeNode;

struct EndlessSaveData
{
    bool valid = false;
    int wave = 1;
    int score = 0;
    int alarm = 0;
    int alarmCap = 10;
    unsigned int seed = 42;
    int mode = 0; // 0 = BST, 1 = AVL, 2 = Heap
    int targetVal = 0;
    int kVal = 1;
    int loVal = 0;
    int hiVal = 0;
    std::string treePreorder;
    int heapSize = 0;
    std::vector<int> heapArray;
};

// SaveSystem: Persists campaign progress, endless mode state, and level resume actions to savegame.dat.
class SaveSystem
{
public:
    static void load();
    static bool loadFromDisk();
    static bool save();
    static bool hasSaveFile();
    static void resetAll();

    // Campaign accessors
    static bool isUnlocked(int act, int level);
    static int getStars(int act, int level);
    static void setWon(int act, int level, int stars);

    // Dev shortcut
    static bool toggleUnlockAll();
    static thread_local bool s_devUnlockedAll;
    static thread_local bool s_loaded;

    // Tree serialization (preorder with '#' null markers) & validated deserialization
    // validateMode: 0 = BinaryTree, 1 = BST, 2 = AVL
    static std::string serializeTree(TreeNode* root);
    static bool deserializeTree(const std::string& data, int validateMode, TreeNode*& outRoot);

    // Endless Mode save / load
    static bool hasEndlessSave();
    static bool saveEndless(const EndlessSaveData& data);
    static bool loadEndless(EndlessSaveData& outData);
    static void clearEndless();

    // Level Resume (ordered PlayerAction list per level)
    static bool hasResume(int act, int level);
    static bool saveResume(int act, int level, const std::vector<PlayerAction>& actions);
    static bool loadResume(int act, int level, std::vector<PlayerAction>& outActions);
    static void clearResume(int act, int level);
    static void clearAllResumes();

private:
    friend class TestSuite;
    static thread_local std::filesystem::path savePath;
    static thread_local int s_state[5][7]; // [1..4][1..5], index 0 unused
    static thread_local EndlessSaveData s_endless;
    static thread_local std::vector<PlayerAction> s_resumes[5][7];
};
