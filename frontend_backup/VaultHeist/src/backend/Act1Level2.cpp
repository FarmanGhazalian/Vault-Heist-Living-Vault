#include<iostream>
#include"backend/Act1Level2.h"
#include"backend/LevelGenerator.h"
using namespace std;

void L2_data::generate()
{
    preArr.resize(totalNodes);
    inArr.resize(totalNodes);
    return;
}
bool Level2DataLoader::loadJSON(const string& filePath)
try
{
    ifstream file(filePath);
    if (!file.is_open())
    {
        return false;
    }

    json j;
    file >> j;
    if (j.contains("generator") && !LevelGenerator::processJson(j)) return false;

    // Metadata Parse
    if (j.contains("levelId"))
    {
        if (j["levelId"].is_number())
            data.id = j["levelId"].get<int>();
        else if (j["levelId"].is_string())
        {
            const auto id = j["levelId"].get<std::string>();
            try { data.id = std::stoi(id.substr(id.find_last_of('.') + 1)); }
            catch (const std::exception&) { return false; }
        }
    }
    data.levelName = j["levelName"];
    data.optimalSteps = j.contains("optimalSteps") ? j["optimalSteps"].get<int>() : 0;
    data.traversalType = j["traversalType"];
    data.totalNodes = j["totalNodes"];
    if (data.totalNodes < 1 || data.totalNodes > 512 ||
        j["inorderSequence"].size() != static_cast<size_t>(data.totalNodes) ||
        j["preorderSequence"].size() != static_cast<size_t>(data.totalNodes)) return false;
    data.generate();
    for (size_t i = 0; i < data.totalNodes; i++)
    {
        data.inArr[i] = j["inorderSequence"][i].get<int>();
    }

    for (size_t i = 0; i < data.totalNodes; i++)
    {
        data.preArr[i] = j["preorderSequence"][i].get<int>();
    }

    file.close();
    return true;
}
catch (const nlohmann::json::exception&)
{
    return false;
}


bool Act1Level2::verifyPlacementNode(int parentVal, int direction, int placedVal)
{
    if (parentVal == -1)
    {
        return solTree.getRoot() != NULL && solTree.getRoot()->val == placedVal;
    }
    TreeNode* parentNode = solTree.findNode(parentVal);
    if (parentNode == NULL)
    {
        return false;
    }
    if (direction == 0 && parentNode->left != NULL)
    {
        return (parentNode->left->val == placedVal);
    }
    if (direction == 1 && parentNode->right != NULL)
    {
        return (parentNode->right->val == placedVal);
    }
    return false;
}



bool Act1Level2::initLevel(const string& jsonPath)
{
    if (!loader.loadJSON(jsonPath))
    {
        return false;
    }
    totalNodes = loader.data.totalNodes;
    correctlyPlacementCount = 0;
    placedValues.clear();
    state = LevelState(totalNodes);

    solTree.buildFromPreIn(loader.data.preArr.data(), loader.data.inArr.data(), totalNodes);
    return true;
}
void Act1Level2::onValidStep()
{
    state.addStep();
}

void Act1Level2::onMistake(int extraAlarm, int penaltyPoints)
{
    state.addpenalty(extraAlarm, penaltyPoints);
}

void Act1Level2::onHintRequested()
{
    state.useHint();
}

string Act1Level2::getHint()
{
    return "The first node in Preorder is always the Root. Use Inorder to see which nodes go to its Left and Right!";
}

ActionResult Act1Level2::processAction(const PlayerAction& action)
{
    ActionResult res;
    if (state.finished) return res;

    if (action.type == CLICK_HINT)
    {
        if (state.hintUsed)
        {
            res.correct = false;
            res.accepted = false;
            res.message = "Hint already Used!";
            onMistake(2, 50);
            res.penaltyPoints = 50;
            res.alarmDelta = 2;
        }
        else
        {
            res.correct = true;
            res.accepted = false;
            res.message = getHint();
            onHintRequested();
        }

        if (!state.won && state.alarm >= state.alarmCap) {
            state.finished = true;
            state.won = false;
            res.message = "Alarm Triggered! Vault Lockdown!";
        }
        return res;
    }
    if(action.type == PLACE_TOKEN)
    {

        if (std::find(placedValues.begin(), placedValues.end(), action.nodeB) != placedValues.end())
            return res;
        res.accepted = true;
        bool isCorrect = verifyPlacementNode(action.nodeA, action.direction, action.nodeB);

        if (isCorrect) {
            onValidStep();
            placedValues.push_back(action.nodeB);
            correctlyPlacementCount++;
            res.correct = true;
            res.message = "Blueprint Node Verified!";
            if (correctlyPlacementCount == totalNodes) {
                if (!finishLevel(res)) return res;
                res.message = "Blueprint Decoded Successfully!";
            }
        }
        else {
            onMistake(2, 50);
            res.penaltyPoints = 50;
            res.alarmDelta = 2;
            res.correct = false;
            res.message = "Wrong Slot! Security Alert!";
        }

        if (!state.won && state.alarm >= state.alarmCap) {
            state.finished = true;
            state.won = false;
            res.message = "Alarm Triggered! Vault Lockdown!";
        }
    }

    return res;
}