#pragma once
#include "gui/Screen.h"
#include "gui/UIKit.h"
#include "gui/TreeRenderer.h"
#include "backend/PlayerAction.h"
#include "backend/ILevelLogic.h"
#include <string>
#include <vector>
#include <functional>

class GameEngine;

// Log entry types (no enum)
constexpr int LOG_INFO    = 0;
constexpr int LOG_CORRECT = 1;
constexpr int LOG_WRONG   = 2;
constexpr int LOG_HINT    = 3;

struct LogEntry
{
    int type = LOG_INFO;
    std::string message;
    int step = 0;
    float slideTimer = 0.0f;
};

// LevelScreenBase: Standardized Canvas + Redesigned Right Sidebar + Action Bar layout.
// Handles HUD, Auto-Fit, Shared Hover Tooltip, 5-Card Sidebar, Pan/Zoom, Undo/Replay, and Result Modal.
class LevelScreenBase : public Screen
{
    bool m_pendingScreenChange = false;
    std::function<void()> m_pendingCallback;

public:
    LevelScreenBase(GameEngine& engine, const std::string& actTitle, const std::string& levelTitle);
    virtual ~LevelScreenBase() = default;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;
    void onResize(unsigned int width, unsigned int height) override;

    // Level state mutators
    void setAlarm(int currentAlarm, int alarmCapacity);
    void setScore(int score);
    void setSteps(int currentSteps, int optimalSteps);
    void setPenalty(int penaltyPoints);
    void setInstruction(const std::string& text);
    void setMissionChips(const std::vector<std::string>& chips);
    void setProgress(int current, int total, const std::string& label);
    void addToLog(const std::string& entry, int type = LOG_INFO, int step = -1);
    void triggerMistakeFlash();

    // Shared auto-fit of tree into canvas rectangle (never zooms above 1.0 for small trees)
    void autoFitTree();

    // Resume level silently from SaveSystem action list (called by CampaignScreen on Continue)
    void resumeFromSaved();

    // Helper returning (act, level) parsed from titles
    std::pair<int, int> getActAndLevel() const;

    // Shows end-of-level Victory/Defeat dialog with Stars and buttons
    void showResultModal(bool victory, int starCount, int stepCount, int optSteps, int penaltyPoints, int totalScore,
                         std::function<void()> nextCallback, std::function<void()> retryCallback, std::function<void()> backCallback);

protected:
    GameEngine& m_engine;
    std::string m_actTitle;
    std::string m_levelTitle;
    std::string m_instructionText;
    std::vector<std::string> m_missionChips;

    int   m_currentAlarm;
    int   m_alarmCap;
    int   m_score;
    int   m_currentSteps;
    int   m_optimalSteps;
    int   m_penaltyPoints;

    // Animated telemetry display values (200 ms tick)
    float m_dispScore;
    float m_dispSteps;
    float m_dispPenalty;
    float m_mistakeFlashTimer;

    // Progress bar state (optional per level)
    int         m_progressCurrent;
    int         m_progressTotal;
    std::string m_progressLabel;

    // Viewport & Layout
    sf::FloatRect m_canvasBounds;
    sf::FloatRect m_sidePanelBounds;
    sf::FloatRect m_actionBarBounds;
    sf::FloatRect m_logCardBounds;

    // Canvas pan/zoom & auto-fit
    sf::View     m_canvasView;
    bool         m_isPanning;
    sf::Vector2i m_panStartPixel;
    sf::Vector2f m_panOriginCenter;
    bool         m_spaceHeld;
    float        m_zoomLevel;
    bool         m_pendingAutoFit;
    Button       m_fitBtn;

    // Shared Hover Tooltip state (120 ms delay, window-space)
    TreeNode*    m_sharedHoverNode;
    float        m_hoverDelayTimer;
    sf::Vector2i m_lastMousePixel;

    // Top & Bottom Controls
    Button m_backBtn;
    Button m_hintBtn;
    Button m_undoBtn;
    Button m_replayBtn;
    Button m_resetBtn;
    Button m_speedBtn;
    bool   m_replayPaused = false;

    void stepReplayForward();
    void stepReplayBackward();

    // Scrollable Operation Log (newest on top, max 200 entries)
    std::vector<LogEntry> m_logEntries;
    float m_logScrollOffset;
    float m_logMaxScroll;

    LevelResultModal m_resultModal;

    TreeRenderer m_treeRenderer;
    TreeNode*    m_rootNode;

    sf::Vector2f canvasToWorld(sf::Vector2i pixelPos) const;

    // Shared State & Action History for Undo/Replay
    std::vector<PlayerAction> m_sharedActionHistory;
    bool m_hintUsed = false;
    bool m_isReplaying = false;
    float m_replayTimer = 0.0f;
    size_t m_replayActionIndex = 0;

    bool m_eventConsumed = false;
    Button* m_pressedBtn = nullptr;

    // Backend & state hooks
    virtual ILevelLogic* getLevelLogic() { return nullptr; }
    virtual void resetLevel() {}
    virtual void syncWithState() {}
    virtual float getCanvasBottomReserve() const { return 0.0f; }
    virtual NodeTooltipData getNodeTooltipData(TreeNode* node) const;

    // Virtual hooks for derived levels to customize
    virtual void onBackClicked();
    virtual void onFitClicked();
    virtual void onHintClicked();
    virtual void onResetClicked();
    virtual void onUndoClicked();
    virtual void onReplayClicked();
    virtual void onNodeClicked(TreeNode* node);
    virtual void onCustomDraw(sf::RenderTarget& target) {}
    virtual void onDrawSidePanel(sf::RenderTarget& target, const sf::FloatRect& panelBounds);

    // Level-specific hooks called by shared base handlers
    virtual std::string getLevelSpecificHint() { return "Observe node structure and telemetry indicators."; }
    virtual void reapplyActionSilently(const PlayerAction& action) {}
    virtual void reapplyActionAnimated(const PlayerAction& action) { reapplyActionSilently(action); }

    void recordSharedAction(const PlayerAction& action);
    void relayout(unsigned int width, unsigned int height);

    static void layoutButtonBar(const std::vector<Button*>& buttons, const sf::FloatRect& containerBounds, float btnW = 88.0f, float btnH = 34.0f, float spacing = 10.0f);
};
