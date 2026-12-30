#pragma once
#include"backend/ScoreSystem.h"
#include"backend/PlayerAction.h"

class ILevelLogic
{
protected:
    bool finishLevel(ActionResult& result)
    {
        state.finished = true;
        state.won = !state.isFull();
        if (!state.won) result.message = "Alarm full! Vault lockdown.";
        return state.won;
    }

public:
	LevelState state;

	ILevelLogic(int optimalSteps) : state(optimalSteps) {}
	virtual ~ILevelLogic() = default;


	virtual void onValidStep() = 0;
	virtual void onMistake(int extraAlarm = 1, int penaltyPoints = 0) = 0;
	virtual void onHintRequested() = 0;

	virtual ActionResult processAction(const PlayerAction& action) = 0;

	const LevelState& getState() const 
	{
		return state; 
	}
	bool isFinished() const 
	{
		return state.finished;
	}
	bool isWon() const 
	{
		return state.won;
	}
	int getRemainingAlarm() const 
	{
		return state.remaining();
	}

	bool checkAlarmGameOver()
	{
		return state.checkGameOver();
	}


	int getCalculatedScore() const
	{
		return ScoreSystem::score(state);
	}

	int getCalculatedStars() const
	{
		return ScoreSystem::stars(state);
	}

    // Undo/Replay/Reset hooks (optional implementations)
    virtual void undoLastAction() {}
    virtual void replayActions() {}
    virtual void resetLevel() {}
};