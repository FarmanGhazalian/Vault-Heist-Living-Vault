#include "backend/Act3Level4.h"
#include "backend/LevelGenerator.h"

bool Level3_4DataLoader::loadJSON(const string& filePath)
{
	ifstream file(filePath);
	if (!file.is_open())
	{
		string fallback = "VaultHeist/" + filePath;
		file.open(fallback);
		if (!file.is_open())
		{
			return false;
		}
	}

	json j;
	file >> j;
	file.close();
	LevelGenerator::processJson(j);

	if (j["levelId"].is_string())
	{
		data.levelId = 34;
	}
	else
	{
		data.levelId = j["levelId"];
	}

	data.levelName    = j["levelName"];
	data.optimalSteps = j["optimalSteps"];

	const json& baseArr      = j["keys"];
	data.totalBaseKeys = (int)baseArr.size();

	if (data.baseKeys != NULL)
	{
		delete[] data.baseKeys;
		data.baseKeys = NULL;
	}

	data.baseKeys = new int[data.totalBaseKeys];
	for (int i = 0; i < data.totalBaseKeys; i++)
	{
		data.baseKeys[i] = baseArr[i];
	}

	const json& insArr         = j["insertKeys"];
	data.totalInsertKeys = (int)insArr.size();

	if (data.insertKeys != NULL)
	{
		delete[] data.insertKeys;
		data.insertKeys = NULL;
	}

	data.insertKeys = new int[data.totalInsertKeys];
	for (int i = 0; i < data.totalInsertKeys; i++)
	{
		data.insertKeys[i] = insArr[i];
	}

	return true;
}

Act3Level4::Act3Level4() : ILevelLogic(0)
{
	currentRound = 0;
	storedAnswer = 4;
	lastActualCase = 4;
	lastInsertedKey = -1;
}

static TreeNode* cloneSubtree(TreeNode* n)
{
	if (!n) return NULL;
	TreeNode* c = new TreeNode(n->val);
	c->height = n->height;
	c->size = n->size;
	c->left = cloneSubtree(n->left);
	c->right = cloneSubtree(n->right);
	return c;
}

void Act3Level4::computeExpectedAnswer()
{
	storedAnswer = 4; // NONE
	if (currentRound >= loader.data.totalInsertKeys) return;

	AVL probe;
	probe.getRoot() = cloneSubtree(avl.getRoot());
	probe.insert(loader.data.insertKeys[currentRound]);
	probe.updateHeights();

	TreeNode* unbalanced = probe.findUnbalancedNode();
	if (unbalanced != NULL)
	{
		storedAnswer = probe.getProblem(unbalanced);
	}
}

void Act3Level4::performRealAvlInsertAndBalance(int key)
{
	avl.insert(key);
	avl.updateHeights();

	TreeNode* unbalanced = avl.findUnbalancedNode();
	if (unbalanced != NULL)
	{
		int prob = avl.getProblem(unbalanced);
		if (prob == 0) // LL
		{
			avl.applyRotation(unbalanced->val, 1);
		}
		else if (prob == 1) // RR
		{
			avl.applyRotation(unbalanced->val, 0);
		}
		else if (prob == 2) // LR
		{
			if (unbalanced->left) avl.applyRotation(unbalanced->left->val, 0);
			avl.applyRotation(unbalanced->val, 1);
		}
		else if (prob == 3) // RL
		{
			if (unbalanced->right) avl.applyRotation(unbalanced->right->val, 1);
			avl.applyRotation(unbalanced->val, 0);
		}
	}

	avl.updateHeights();
	avl.updateSizes();
}

bool Act3Level4::initLevel(const string& jsonPath)
{
	if (!loader.loadJSON(jsonPath))
	{
		return false;
	}

	avl.destroyTree();
	for (int i = 0; i < loader.data.totalBaseKeys; i++)
	{
		avl.insert(loader.data.baseKeys[i]);
	}
	avl.updateHeights();
	avl.updateSizes();

	currentRound = 0;
	lastActualCase = 4;
	lastInsertedKey = -1;
	computeExpectedAnswer();

	int dynSteps = (loader.data.totalInsertKeys > 0) ? loader.data.totalInsertKeys : loader.data.optimalSteps;
	state = LevelState(dynSteps);

	return true;
}

void Act3Level4::onValidStep()
{
	state.addStep();
}

void Act3Level4::onMistake(int extraAlarm, int penaltyPoints)
{
	state.addpenalty(extraAlarm, penaltyPoints);
}

void Act3Level4::onHintRequested()
{
	state.useHint();
}

ActionResult Act3Level4::processAction(const PlayerAction& action)
{
	ActionResult result;

	if (isFinished() || state.isFull())
	{
		result.accepted = false;
		result.correct  = false;
		result.message  = "Level locked or already finished!";
		return result;
	}

	if (action.type == CLICK_HINT)
	{
		result.accepted = true;

		if (state.hintUsed)
		{
			result.correct       = false;
			result.alarmDelta = 2;
			result.penaltyPoints = 0;
			onMistake(2, 0);

			if (state.isFull())
			{
				state.finished = true;
				state.won      = false;
				result.message = "Hint already used. ALARM CAP REACHED!";
			}
			else
			{
				result.message = "Hint already used.";
			}
			return result;
		}

		result.correct = true;
		onHintRequested();

		string cases[5] = {"LL", "RR", "LR", "RL", "NONE"};
		result.message = "Hint: If we insert " + to_string(loader.data.insertKeys[currentRound]) +
			", rotation required is " + cases[storedAnswer] + ".";
		return result;
	}

	if (action.type == CHOOSE_CASE)
	{
		result.accepted = true;
		int keyToInsert = loader.data.insertKeys[currentRound];
		int actualCase = storedAnswer;
		lastActualCase = actualCase;
		lastInsertedKey = keyToInsert;

		bool isRight = (action.value == actualCase);
		if (isRight)
		{
			result.correct       = true;
			result.alarmDelta    = 1;
			result.penaltyPoints = 0;
			onValidStep();
		}
		else
		{
			result.correct       = false;
			result.alarmDelta    = 2;
			result.penaltyPoints = 50;
			onMistake(2, 50);
		}

		// Perform real AVL insert and rebalancing regardless so the tree evolves across rounds
		performRealAvlInsertAndBalance(keyToInsert);
		currentRound++;

		if (state.isFull())
		{
			state.finished = true;
			state.won      = false;
			result.message = "ALARM CAP REACHED! Vault Lockdown Initiated.";
		}
		else if (currentRound >= loader.data.totalInsertKeys)
		{
			state.finished = true;
			state.won      = true;
			result.message = isRight ? "All predictions complete! Level Cleared." : "Final round complete. Level Cleared.";
		}
		else
		{
			computeExpectedAnswer();
			result.message = isRight ? "Prediction correct! Tree updated for next key." : "Incorrect prediction, but vault repaired itself.";
		}
		return result;
	}

	result.accepted = false;
	result.message  = "Unsupported action type!";
	return result;
}

TreeNode* Act3Level4::getTree()
{
	return avl.getRoot();
}

int Act3Level4::getCurrentRound()
{
	return currentRound;
}

int Act3Level4::getTotalRounds()
{
	return loader.data.totalInsertKeys;
}

int Act3Level4::getCurrentInsertKey()
{
	if (currentRound < loader.data.totalInsertKeys)
	{
		return loader.data.insertKeys[currentRound];
	}
	return -1;
}