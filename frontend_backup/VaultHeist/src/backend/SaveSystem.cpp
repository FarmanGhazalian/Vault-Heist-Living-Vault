#include "backend/SaveSystem.h"
#include "backend/TreeNode.h"
#include "backend/Validator.h"
#include "backend/MaxHeap.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>

thread_local int SaveSystem::s_state[5][7] = {};
thread_local bool SaveSystem::s_loaded = false;
thread_local bool SaveSystem::s_devUnlockedAll = false;
thread_local EndlessSaveData SaveSystem::s_endless;
thread_local std::vector<PlayerAction> SaveSystem::s_resumes[5][7];

thread_local std::filesystem::path SaveSystem::savePath = "savegame.dat";
static const char* SAVE_MAGIC = "VAULT_SAVE_V1";

static void clearStateArrays(int state[5][7], EndlessSaveData& endless, std::vector<PlayerAction> resumes[5][7])
{
    for (int a = 0; a < 5; a++)
    {
        for (int lv = 0; lv < 7; lv++)
        {
            state[a][lv] = -1;
            resumes[a][lv].clear();
        }
    }
    state[1][1] = 0;
    endless = EndlessSaveData();
}

void SaveSystem::load()
{
    if (!s_loaded)
    {
        clearStateArrays(s_state, s_endless, s_resumes);
        s_devUnlockedAll = false;
        s_loaded = true;
        loadFromDisk();
    }
}

bool SaveSystem::hasSaveFile()
{
    std::ifstream in(savePath);
    if (!in.is_open()) return false;
    std::string header;
    if (!std::getline(in, header)) return false;
    while (!header.empty() && (header.back() == '\r' || header.back() == ' ')) header.pop_back();
    return header == SAVE_MAGIC;
}

bool SaveSystem::loadFromDisk()
{
    if (!s_loaded)
    {
        clearStateArrays(s_state, s_endless, s_resumes);
        s_loaded = true;
    }

    std::ifstream in(savePath);
    if (!in.is_open()) return false;

    std::string line;
    if (!std::getline(in, line)) return false;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line != SAVE_MAGIC) return false;

    int tempState[5][7];
    EndlessSaveData tempEndless;
    std::vector<PlayerAction> tempResumes[5][7];
    clearStateArrays(tempState, tempEndless, tempResumes);

    bool sawCampaign = false;
    while (std::getline(in, line))
    {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string tag;
        if (!(iss >> tag)) continue;

        if (tag == "CAMPAIGN")
        {
            if (sawCampaign) return false;
            for (int a = 1; a <= 4; ++a)
            {
                for (int lv = 1; lv <= 5; ++lv)
                {
                    int val = -1;
                    if (!(iss >> val) || val < -1 || val > 3)
                    {
                        return false;
                    }
                    tempState[a][lv] = val;
                }
            }
            if (tempState[1][1] < 0) tempState[1][1] = 0;
            sawCampaign = true;
        }
        else if (tag == "ENDLESS")
        {
            if (!(iss >> tempEndless.wave >> tempEndless.score >> tempEndless.alarm >> tempEndless.alarmCap
                      >> tempEndless.seed >> tempEndless.mode >> tempEndless.targetVal
                      >> tempEndless.kVal >> tempEndless.loVal >> tempEndless.hiVal))
            {
                return false;
            }
            if (tempEndless.wave < 1 || tempEndless.mode < 0 || tempEndless.mode > 2 || tempEndless.alarmCap < 1)
            {
                return false;
            }
            if (tempEndless.mode == 2)
            {
                int count = 0;
                if (!(iss >> tempEndless.heapSize >> count) || count < 0 || count > 100000 || tempEndless.heapSize < 0 || tempEndless.heapSize > count)
                {
                    return false;
                }
                tempEndless.heapArray.resize(static_cast<size_t>(count));
                for (int i = 0; i < count; ++i)
                {
                    if (!(iss >> tempEndless.heapArray[static_cast<size_t>(i)])) return false;
                }
                if (tempEndless.heapSize > 0)
                {
                    MaxHeap activeH(tempEndless.heapArray.data(), tempEndless.heapSize);
                    if (!Validator::isHeap(activeH)) return false;
                }
            }
            else
            {
                std::string rest;
                std::getline(iss, rest);
                size_t first = rest.find_first_not_of(" \t");
                tempEndless.treePreorder = (first == std::string::npos) ? "#" : rest.substr(first);
                TreeNode* probe = nullptr;
                int vMode = (tempEndless.mode == 1) ? 2 : 1;
                if (!deserializeTree(tempEndless.treePreorder, vMode, probe))
                {
                    return false;
                }
                // Free probe
                auto freeTree = [](auto& self, TreeNode* n) -> void {
                    if (!n) return;
                    self(self, n->left);
                    self(self, n->right);
                    delete n;
                };
                freeTree(freeTree, probe);
            }
            tempEndless.valid = true;
        }
        else if (tag == "RESUME" || tag == "RESUME2")
        {
            int act = 0, lvl = 0, count = 0;
            if (!(iss >> act >> lvl >> count) || act < 1 || act > 4 || lvl < 1 || lvl > 5 || count < 0 || count > 2000)
            {
                return false;
            }
            if (!tempResumes[act][lvl].empty()) return false;
            tempResumes[act][lvl].reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i)
            {
                int tp = 0, nA = 0, nB = 0, val = 0;
                if (!(iss >> tp >> nA >> nB >> val)) return false;
                PlayerAction actObj;
                if (tag == "RESUME2")
                {
                    if (!(iss >> actObj.slot >> actObj.direction >> actObj.pathSize) ||
                        actObj.pathSize < 0 || actObj.pathSize > MAX_PATH_SIZE) return false;
                    for (int k = 0; k < actObj.pathSize; ++k)
                        if (!(iss >> actObj.path[k])) return false;
                }
                actObj.type = tp;
                actObj.nodeA = nA;
                actObj.nodeB = nB;
                actObj.value = val;
                tempResumes[act][lvl].push_back(actObj);
            }
        }
    }

    if (in.bad() || !sawCampaign) return false;

    for (int a = 0; a < 5; ++a)
    {
        for (int lv = 0; lv < 7; ++lv)
        {
            s_state[a][lv] = tempState[a][lv];
            s_resumes[a][lv] = std::move(tempResumes[a][lv]);
        }
    }
    s_endless = std::move(tempEndless);
    s_devUnlockedAll = false;
    return true;
}

bool SaveSystem::save()
{
    if (!s_loaded) load();

    auto pending = savePath;
    pending += ".tmp";
    std::ofstream out(pending, std::ios::trunc);
    if (!out.is_open()) return false;

    out << SAVE_MAGIC << "\n";
    out << "CAMPAIGN";
    for (int a = 1; a <= 4; ++a)
    {
        for (int lv = 1; lv <= 5; ++lv)
        {
            out << " " << s_state[a][lv];
        }
    }
    out << "\n";

    if (s_endless.valid)
    {
        out << "ENDLESS " << s_endless.wave << " " << s_endless.score << " " << s_endless.alarm << " "
            << s_endless.alarmCap << " " << s_endless.seed << " " << s_endless.mode << " "
            << s_endless.targetVal << " " << s_endless.kVal << " " << s_endless.loVal << " " << s_endless.hiVal;
        if (s_endless.mode == 2)
        {
            out << " " << s_endless.heapSize << " " << s_endless.heapArray.size();
            for (int v : s_endless.heapArray) out << " " << v;
        }
        else
        {
            out << " " << (s_endless.treePreorder.empty() ? "#" : s_endless.treePreorder);
        }
        out << "\n";
    }

    for (int a = 1; a <= 4; ++a)
    {
        for (int lv = 1; lv <= 5; ++lv)
        {
            if (!s_resumes[a][lv].empty())
            {
                out << "RESUME2 " << a << " " << lv << " " << s_resumes[a][lv].size();
                for (const auto& act : s_resumes[a][lv])
                {
                    out << " " << static_cast<int>(act.type) << " " << act.nodeA << " " << act.nodeB << " " << act.value
                        << " " << act.slot << " " << act.direction << " " << act.pathSize;
                    for (int k = 0; k < act.pathSize; ++k) out << " " << act.path[k];
                }
                out << "\n";
            }
        }
    }

    out.close();
    std::error_code ec;
    if (out) std::filesystem::rename(pending, savePath, ec);
    if (out && !ec) return true;
    std::filesystem::remove(pending, ec);
    return false;
}

void SaveSystem::resetAll()
{
    clearStateArrays(s_state, s_endless, s_resumes);
    s_devUnlockedAll = false;
    s_loaded = true;
    std::error_code ec;
    std::filesystem::remove(savePath, ec);
}

bool SaveSystem::isUnlocked(int act, int level)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return false;
    return s_devUnlockedAll || s_state[act][level] >= 0;
}

int SaveSystem::getStars(int act, int level)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return -1;
    return s_state[act][level];
}

void SaveSystem::setWon(int act, int level, int stars)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return;

    if (stars < 0 || stars > 3) return;
    if (stars > s_state[act][level])
        s_state[act][level] = stars;

    int nextLevel = level + 1;
    int nextAct = act;
    if (nextLevel > 5)
    {
        nextLevel = 1;
        nextAct = act + 1;
    }
    if (nextAct <= 4 && s_state[nextAct][nextLevel] < 0)
    {
        s_state[nextAct][nextLevel] = 0;
    }

    s_resumes[act][level].clear();
    save();
}

bool SaveSystem::toggleUnlockAll()
{
    if (!s_loaded) load();
    s_devUnlockedAll = !s_devUnlockedAll;
    return s_devUnlockedAll;
}

static void serializeHelper(TreeNode* node, std::ostringstream& oss)
{
    if (!node)
    {
        oss << "# ";
        return;
    }
    oss << node->val << " ";
    serializeHelper(node->left, oss);
    serializeHelper(node->right, oss);
}

std::string SaveSystem::serializeTree(TreeNode* root)
{
    std::ostringstream oss;
    serializeHelper(root, oss);
    std::string res = oss.str();
    while (!res.empty() && res.back() == ' ') res.pop_back();
    return res;
}

static bool deserializeHelper(std::istringstream& iss, TreeNode*& outNode, int depth = 0)
{
    if (depth > 512) return false;
    std::string tok;
    if (!(iss >> tok)) return false;
    if (tok == "#")
    {
        outNode = nullptr;
        return true;
    }
    int val = 0;
    try
    {
        size_t pos = 0;
        val = std::stoi(tok, &pos);
        if (pos != tok.size()) return false;
    }
    catch (...)
    {
        return false;
    }

    TreeNode* node = new TreeNode(val, val);
    if (!deserializeHelper(iss, node->left, depth+1) || !deserializeHelper(iss, node->right, depth+1))
    {
        auto freeTree = [](auto& self, TreeNode* n) -> void {
            if (!n) return;
            self(self, n->left);
            self(self, n->right);
            delete n;
        };
        freeTree(freeTree, node);
        return false;
    }
    outNode = node;
    return true;
}

bool SaveSystem::deserializeTree(const std::string& data, int validateMode, TreeNode*& outRoot)
{
    outRoot = nullptr;
    if (validateMode < 0 || validateMode > 2 || data.empty()) return false;

    std::istringstream iss(data);
    TreeNode* root = nullptr;
    if (!deserializeHelper(iss, root)) return false;

    // Reject trailing tokens
    std::string extra;
    if (iss >> extra)
    {
        auto freeTree = [](auto& self, TreeNode* n) -> void {
            if (!n) return;
            self(self, n->left);
            self(self, n->right);
            delete n;
        };
        freeTree(freeTree, root);
        return false;
    }

    // Recompute heights & sizes bottom-up
    auto recomputeAll = [](auto& self, TreeNode* n) -> void {
        if (!n) return;
        self(self, n->left);
        self(self, n->right);
        n->height = 1 + std::max(n->left ? n->left->height : 0, n->right ? n->right->height : 0);
        n->size = 1 + (n->left ? n->left->size : 0) + (n->right ? n->right->size : 0);
    };
    recomputeAll(recomputeAll, root);

    bool valid = true;
    if (validateMode == 0) valid = Validator::isBinaryTreeValid(root);
    else if (validateMode == 1) valid = Validator::isBST(root);
    else if (validateMode == 2) valid = Validator::isAVL(root);

    if (!valid)
    {
        auto freeTree = [](auto& self, TreeNode* n) -> void {
            if (!n) return;
            self(self, n->left);
            self(self, n->right);
            delete n;
        };
        freeTree(freeTree, root);
        return false;
    }

    outRoot = root;
    return true;
}

bool SaveSystem::hasEndlessSave()
{
    if (!s_loaded) load();
    return s_endless.valid;
}

bool SaveSystem::saveEndless(const EndlessSaveData& data)
{
    if (!s_loaded) load();
    s_endless = data;
    s_endless.valid = true;
    return save();
}

bool SaveSystem::loadEndless(EndlessSaveData& outData)
{
    if (!s_loaded) load();
    if (!s_endless.valid) return false;
    outData = s_endless;
    return true;
}

void SaveSystem::clearEndless()
{
    if (!s_loaded) load();
    s_endless = EndlessSaveData();
    save();
}

bool SaveSystem::hasResume(int act, int level)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return false;
    return !s_resumes[act][level].empty();
}

bool SaveSystem::saveResume(int act, int level, const std::vector<PlayerAction>& actions)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return false;
    if (actions.size() > 2000) return false;
    for (const auto& action : actions)
        if (action.pathSize < 0 || action.pathSize > MAX_PATH_SIZE) return false;
    s_resumes[act][level] = actions;
    return save();
}

bool SaveSystem::loadResume(int act, int level, std::vector<PlayerAction>& outActions)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return false;
    if (s_resumes[act][level].empty()) return false;
    outActions = s_resumes[act][level];
    return true;
}

void SaveSystem::clearResume(int act, int level)
{
    if (!s_loaded) load();
    if (act < 1 || act > 4 || level < 1 || level > 5) return;
    if (!s_resumes[act][level].empty())
    {
        s_resumes[act][level].clear();
        save();
    }
}

void SaveSystem::clearAllResumes()
{
    if (!s_loaded) load();
    for (int a = 1; a <= 4; ++a)
    {
        for (int lv = 1; lv <= 5; ++lv)
        {
            s_resumes[a][lv].clear();
        }
    }
    save();
}
