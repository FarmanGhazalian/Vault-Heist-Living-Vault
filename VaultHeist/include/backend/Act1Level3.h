#include <fstream>
#include <vector>
#include <iostream>
#include <string>
#include"nlohmann/json.hpp"
#include"backend/ILevelLogic.h"
#include "backend/PlayerAction.h"
#include"backend/BinaryTree.h"

using namespace std;
using json = nlohmann::json;

class L3_data
{
public:
	double levelID;
	string levelName;
	int totalNodes;
	int optimalSteps;
	std::vector<int> preArr;
	std::vector<int> inArr;
	L3_data()
	{
		levelID = 0;
		levelName = "";
		totalNodes = 0;
		optimalSteps = 0;
	}
	void generate();
};


class Level3DataLoader
{
public:
	L3_data data;
	
	bool loadJSON(const string& filePath);
};


class Act1Level3 : public ILevelLogic
{
private:
	BinaryTree solTree;
	int solvedCount =0;
	int totalNodes;
	int currIndex;
	int leftIndex;
	int rightIndex;
	bool heightsPhaseDone = false;
	int actualDiameter = 0;
	std::vector<int> actualHeight;
	std::vector<int> playerHeight;
	Level3DataLoader loader;

	int findIndex(int nodeVal);
public:

	Act1Level3() : ILevelLogic(0) {}

	void generate();

	TreeNode* GenerateH(TreeNode* root, int index);
	
	void genrateHeight();
	bool initLevel(const string& jsonPath);

	
	void onValidStep();
	void onMistake(int extraAlarm = 1, int penaltyPoints = 0);

	void onHintRequested();

	string getHint();

	ActionResult processAction(const PlayerAction& action);

	const BinaryTree& getTree() const { return solTree; }
	bool isHeightsPhaseDone() const { return heightsPhaseDone; }
};

