#pragma once
#include<iostream>
#include <fstream>
#include <vector>
#include<string>
#include"nlohmann/json.hpp"
#include"backend/ILevelLogic.h"
#include "backend/PlayerAction.h"
#include"backend/BinaryTree.h"
#include"backend/ScoreSystem.h"

using json = nlohmann::json;
using namespace std;




struct L2_data
{
	int id;
	string levelName;
    int optimalSteps;
	string traversalType;
	int totalNodes;
	std::vector<int> preArr;
	std::vector<int> inArr;
	L2_data()
    {
        id = 0;
        levelName ="";
        optimalSteps = 0;
        traversalType = "";
        totalNodes = 0;
    }
    void generate();

};





class Level2DataLoader
{
public:
    L2_data data;

    bool loadJSON(const string& filePath);
};




class Act1Level2 : public ILevelLogic
{
public:

    BinaryTree solTree;
    int totalNodes;
    int correctlyPlacementCount;
    std::vector<int> placedValues;
    Level2DataLoader loader;

    bool verifyPlacementNode(int parentVal, int direction, int placedVal);

public:
    Act1Level2() : ILevelLogic(0){}

    bool initLevel(const string& jsonPath);
    void onValidStep();
    void onMistake(int extraAlarm = 1, int penaltyPoints = 0);

    void onHintRequested();
    string getHint();

    ActionResult processAction(const PlayerAction& action);
};