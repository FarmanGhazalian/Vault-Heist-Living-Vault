#include<iostream>
#include"backend/Act1level1.h"
#include"nlohmann/json.hpp"
#include"backend/LevelGenerator.h"


bool Level1DataLoader::getTotalNodes(const string& filePath)
try
{
    ifstream file(filePath);
    if (!file.is_open())
    {
        return false;
    }
    json data;
    file >> data;
    file.close();
    if (data.contains("generator") && !LevelGenerator::processJson(data)) return false;
    totalNodes = data["totalNodes"];
    return true;
}
catch (const nlohmann::json::exception&)
{
    return false;
}

bool Level1DataLoader::loadJSON(const string& filePath)
try
{
    // 1. Disk se file open karein
    ifstream file(filePath);
    if (!file.is_open())
    {
        return false;
    }
    json data;
    file >> data;
    file.close();
    if (data.contains("generator") && !LevelGenerator::processJson(data)) return false;

    // 3. Metadata Extract karein
    rootId = data["rootId"];
    optimalSteps = data.contains("optimalSteps") ? data["optimalSteps"].get<int>() : 0;
    traversalType = data["traversalType"];
    totalNodes = data["totalNodes"];
    if (totalNodes < 1 || totalNodes > 512 || data["nodes"].size() != static_cast<size_t>(totalNodes)) return false;
    rawNodes.resize(totalNodes);
    int i = 0;
    for (size_t idx = 0; idx < (size_t)totalNodes && idx < data["nodes"].size(); idx++) {
        const json& item = data["nodes"][idx];
        if (i < totalNodes)
        {
            rawNodes[i].id = item["id"];
            rawNodes[i].value = item["value"];
            rawNodes[i].leftId = item["left"];
            rawNodes[i].rightId = item["right"];
            i++;
        }
    }
    return true;
}
catch (const nlohmann::json::exception&)
{
    return false;
}


int Act1Level1::FindRawIndex(int currentID)
{
    for (int i = 0;i < data.totalNodes;i++)
    {
        if (data.rawNodes[i].id == currentID)
        {
            return i;
        }
    }
    return -1;
}

TreeNode* Act1Level1::BuildTree(int currentID)
{
    if (currentID == -1) return NULL;
    int idx = FindRawIndex(currentID);
    if (idx == -1)return NULL;

    TreeNode* root = new TreeNode(data.rawNodes[idx].value, data.rawNodes[idx].id);

    root->left = BuildTree(data.rawNodes[idx].leftId);
    root->right = BuildTree(data.rawNodes[idx].rightId);

    return root;
}

Act1Level1::~Act1Level1()
{
    if (expectedSequence != NULL)
    {
        delete[]expectedSequence;
        expectedSequence = NULL;
    }
}

bool Act1Level1::initLevel(const std::string& jsonPath)
{
    // Step 1: Parse disk file into raw flat array
    if (!data.loadJSON(jsonPath)) {
        return false;
    }

    TreeNode* root = BuildTree(data.rootId);
    if (!root) return false;
    currentIndex = 0;
    gameTree.destroyTree();
    gameTree.setRoot(root);
    sequenceSize = data.totalNodes;
    state = LevelState(sequenceSize);
    if (expectedSequence != NULL)
    {
        delete[]expectedSequence;
        expectedSequence = NULL;
    }

    if (data.traversalType == "PREORDER")
    {
        expectedSequence = gameTree.preorderRecursive();
    }
    else if (data.traversalType == "INORDER")
    {
        expectedSequence = gameTree.inorderRecursive();
    }
    else if (data.traversalType == "POSTORDER")
    {
        expectedSequence = gameTree.postorderRecursive();
    }
    else if (data.traversalType == "LEVELORDER")
    {
        expectedSequence = gameTree.levelOrder();
    }
    else return false;
    return true;
}

void Act1Level1::onValidStep()
{
    state.addStep();
}

void Act1Level1::onMistake(int extraAlarm, int penaltyPoints)
{
    state.addpenalty(extraAlarm, penaltyPoints);
}

void Act1Level1::onHintRequested()
{
    state.useHint();
}

ActionResult Act1Level1::processAction(const PlayerAction& action)
{
    ActionResult result;

    if (isFinished() || state.isFull()) {
        result.accepted = false;
        result.correct = false;
        result.message = "Level locked or already finished!";
        return result;
    }

    if (action.type == CLICK_NODE) {
        result.accepted = true;

        if (action.nodeA == expectedSequence[currentIndex]) {
            result.correct = true;
            result.alarmDelta = 1;
            result.penaltyPoints = 0;

            onValidStep();
            currentIndex++;

            if (currentIndex >= sequenceSize) {
                if (!finishLevel(result)) return result;
                result.message = "Traversal Complete! Level Cleared.";
            }
            else {
                result.message = "Correct patrol step! Move to next node.";
            }
        }
        else
        {
            result.correct = false;
            result.alarmDelta = 1;
            result.penaltyPoints = 0;

            onMistake(1, 0);

            if (state.isFull()) {
                state.finished = true;
                state.won = false;
                result.message = "ALARM CAP REACHED! Vault Lockdown Initiated.";
            }
            else {
                result.message = "Wrong sequence step! Alarm Increased (+1).";
            }
        }
    }
    else {
        result.accepted = false;
        result.message = "Unsupported action type!";
    }

    return result;
}