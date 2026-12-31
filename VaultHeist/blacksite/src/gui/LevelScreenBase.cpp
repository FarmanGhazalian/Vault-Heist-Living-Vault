#include "gui/LevelScreenBase.h"
#include "gui/GameEngine.h"
#include "gui/CampaignScreen.h"
#include "backend/SaveSystem.h"
#include "backend/LeaderboardManager.h"
#include "backend/SettingsManager.h"
#include "gui/AnimationController.h"
#include <algorithm>
#include <cmath>

LevelScreenBase::LevelScreenBase(GameEngine& engine, const std::string& actTitle, const std::string& levelTitle)
    : m_engine(engine)
    , m_actTitle(actTitle)
    , m_levelTitle(levelTitle)
    , m_instructionText("Infiltrate the room structures. Avoid triggering security locks.")
    , m_currentAlarm(0)
    , m_alarmCap(10)
    , m_score(1000)
    , m_currentSteps(0)
    , m_optimalSteps(0)
    , m_penaltyPoints(0)
    , m_dispScore(1000.0f)
    , m_dispSteps(0.0f)
    , m_dispPenalty(0.0f)
    , m_mistakeFlashTimer(0.0f)
    , m_progressCurrent(0)
    , m_progressTotal(0)
    , m_progressLabel("")
    , m_isPanning(false)
    , m_panStartPixel(0, 0)
    , m_panOriginCenter(0.0f, 0.0f)
    , m_spaceHeld(false)
    , m_zoomLevel(1.0f)
    , m_pendingAutoFit(false)
    , m_fitBtn("FIT", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(44.0f, 24.0f)), BTN_SECONDARY)
    , m_sharedHoverNode(nullptr)
    , m_hoverDelayTimer(0.0f)
    , m_lastMousePixel(0, 0)
    , m_backBtn("< BACK", sf::FloatRect(sf::Vector2f(20.0f, 12.0f), sf::Vector2f(95.0f, 32.0f)), BTN_BACK)
    , m_hintBtn("HINT", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(80.0f, 34.0f)), BTN_SECONDARY)
    , m_undoBtn("UNDO", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(80.0f, 34.0f)), BTN_SECONDARY)
    , m_replayBtn("REPLAY", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(80.0f, 34.0f)), BTN_SECONDARY)
    , m_resetBtn("RESET", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(80.0f, 34.0f)), BTN_SECONDARY)
    , m_speedBtn("1.0x", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(64.0f, 34.0f)), BTN_SECONDARY)
    , m_logScrollOffset(0.0f)
    , m_logMaxScroll(0.0f)
    , m_rootNode(nullptr)
{
    sf::Vector2f size = m_engine.getWindowSize();
    relayout(static_cast<unsigned int>(size.x), static_cast<unsigned int>(size.y));
}

void LevelScreenBase::relayout(unsigned int width, unsigned int height)
{
    float w = static_cast<float>(width);
    float h = static_cast<float>(height);

    float headerH = 55.0f;
    float actionBarH = 46.0f;

    m_backBtn.bounds = sf::FloatRect(sf::Vector2f(16.0f, 11.0f), sf::Vector2f(90.0f, 32.0f));

    // Right Sidebar: ~28% of window (min 320px, max 440px), 12px outer padding
    float panelW = std::clamp(w * 0.28f, 320.0f, 440.0f);
    float panelX = w - panelW - 12.0f;
    float panelY = headerH + 10.0f;
    float panelH = h - panelY - 12.0f;
    m_sidePanelBounds = sf::FloatRect(sf::Vector2f(panelX, panelY), sf::Vector2f(panelW, panelH));

    // Left Tree Canvas Area
    float canvasW = std::max(100.0f, panelX - 24.0f);
    float canvasH = std::max(100.0f, h - headerH - actionBarH - 24.0f);
    m_canvasBounds = sf::FloatRect(sf::Vector2f(12.0f, headerH + 10.0f), sf::Vector2f(canvasW, canvasH));

    // Bottom Action Bar
    float barY = m_canvasBounds.position.y + m_canvasBounds.size.y + 6.0f;
    m_actionBarBounds = sf::FloatRect(sf::Vector2f(12.0f, barY), sf::Vector2f(canvasW, actionBarH));

    // Position Action Bar Buttons centered horizontally under the canvas
    std::vector<Button*> actionButtons = { &m_hintBtn, &m_undoBtn, &m_replayBtn, &m_resetBtn, &m_speedBtn };
    layoutButtonBar(actionButtons, m_actionBarBounds, 82.0f, 34.0f, 10.0f);

    // Setup Canvas sf::View
    float vx = m_canvasBounds.position.x / std::max(1.0f, w);
    float vy = m_canvasBounds.position.y / std::max(1.0f, h);
    float vw = m_canvasBounds.size.x / std::max(1.0f, w);
    float vh = m_canvasBounds.size.y / std::max(1.0f, h);
    m_canvasView.setViewport(sf::FloatRect(sf::Vector2f(vx, vy), sf::Vector2f(vw, vh)));

    // FIT button overlay in canvas
    m_fitBtn.bounds = sf::FloatRect(
        sf::Vector2f(m_canvasBounds.position.x + m_canvasBounds.size.x - 52.0f, m_canvasBounds.position.y + 8.0f),
        sf::Vector2f(44.0f, 24.0f));

    if (m_rootNode)
    {
        m_treeRenderer.computeLayout(m_rootNode, m_canvasBounds);
    }
    autoFitTree();
}

void LevelScreenBase::autoFitTree()
{
    if (m_canvasBounds.size.x <= 20.0f || m_canvasBounds.size.y <= 20.0f)
    {
        m_pendingAutoFit = true;
        return;
    }
    m_pendingAutoFit = false;

    float bottomReserve = getCanvasBottomReserve();
    float margin = 28.0f;
    float usableW = std::max(40.0f, m_canvasBounds.size.x - margin * 2.0f);
    float usableH = std::max(40.0f, m_canvasBounds.size.y - margin * 2.0f - bottomReserve);

    sf::FloatRect treeBox;
    if (!m_rootNode || !m_treeRenderer.computeTreeBoundingBox(m_rootNode, treeBox))
    {
        m_zoomLevel = 1.0f;
        m_canvasView.setSize(m_canvasBounds.size);
        m_canvasView.setCenter(sf::Vector2f(
            m_canvasBounds.position.x + m_canvasBounds.size.x * 0.5f,
            m_canvasBounds.position.y + m_canvasBounds.size.y * 0.5f));
        return;
    }

    float boxW = std::max(1.0f, treeBox.size.x);
    float boxH = std::max(1.0f, treeBox.size.y);

    // Never zoom in above 1.0 for small trees (fitScale <= 1.0 => m_zoomLevel >= 1.0)
    float fitScale = std::min(1.0f, std::min(usableW / boxW, usableH / boxH));
    m_zoomLevel = std::clamp(1.0f / std::max(0.25f, fitScale), 1.0f, 4.0f);

    m_canvasView.setSize(sf::Vector2f(m_canvasBounds.size.x * m_zoomLevel, m_canvasBounds.size.y * m_zoomLevel));

    // Center tree inside the usable region (shifting view center down by half of bottomReserve in world units)
    sf::Vector2f treeCenter(treeBox.position.x + treeBox.size.x * 0.5f,
                            treeBox.position.y + treeBox.size.y * 0.5f);
    float offsetY = (bottomReserve * 0.5f) * m_zoomLevel;
    m_canvasView.setCenter(sf::Vector2f(treeCenter.x, treeCenter.y + offsetY));
}

void LevelScreenBase::onResize(unsigned int width, unsigned int height)
{
    relayout(width, height);
}

sf::Vector2f LevelScreenBase::canvasToWorld(sf::Vector2i pixelPos) const
{
    return m_engine.window.mapPixelToCoords(pixelPos, m_canvasView);
}

void LevelScreenBase::setAlarm(int currentAlarm, int alarmCapacity)
{
    if (currentAlarm > m_currentAlarm)
    {
        triggerMistakeFlash();
    }
    m_currentAlarm = currentAlarm;
    m_alarmCap = alarmCapacity > 0 ? alarmCapacity : 10;
}

void LevelScreenBase::setScore(int score)
{
    // Show starting/live standing score (never 0 pts before finishing unless penalty exceeded)
    ILevelLogic* logic = getLevelLogic();
    if (logic && !logic->isFinished())
    {
        int live = 1000 - (10 * logic->state.alarm) - logic->state.penaltyPoints + logic->state.bonus;
        m_score = std::max(0, live);
    }
    else
    {
        m_score = score;
    }
}

void LevelScreenBase::setSteps(int currentSteps, int optimalSteps)
{
    m_currentSteps = currentSteps;
    m_optimalSteps = optimalSteps;
}

void LevelScreenBase::setPenalty(int penaltyPoints)
{
    m_penaltyPoints = penaltyPoints;
}

void LevelScreenBase::setInstruction(const std::string& text)
{
    m_instructionText = text;
}

void LevelScreenBase::setMissionChips(const std::vector<std::string>& chips)
{
    m_missionChips = chips;
}

void LevelScreenBase::setProgress(int current, int total, const std::string& label)
{
    m_progressCurrent = current;
    m_progressTotal = total;
    m_progressLabel = label;
}

void LevelScreenBase::triggerMistakeFlash()
{
    m_mistakeFlashTimer = 0.3f;
}

void LevelScreenBase::addToLog(const std::string& entry, int type, int step)
{
    LogEntry item;
    item.type = type;
    item.message = entry;
    item.step = (step >= 0) ? step : m_currentSteps;
    item.slideTimer = 0.15f;

    // Newest entry on top
    m_logEntries.insert(m_logEntries.begin(), item);
    if (m_logEntries.size() > 200)
    {
        m_logEntries.pop_back();
    }
    m_logScrollOffset = 0.0f;
}

static int findNodeDepthHelper(TreeNode* cur, TreeNode* target, int d)
{
    if (!cur) return -1;
    if (cur == target) return d;
    int l = findNodeDepthHelper(cur->left, target, d + 1);
    if (l >= 0) return l;
    return findNodeDepthHelper(cur->right, target, d + 1);
}

NodeTooltipData LevelScreenBase::getNodeTooltipData(TreeNode* node) const
{
    NodeTooltipData data;
    if (!node) return data;
    TreeRenderer::updateNodeMetrics(m_rootNode);
    data.key = node->val;
    data.size = node->size;
    int lh = node->left ? node->left->height : 0;
    int rh = node->right ? node->right->height : 0;
    data.balanceFactor = lh - rh;
    int d = findNodeDepthHelper(m_rootNode, node, 0);
    data.depth = (d >= 0) ? d : 0;
    // Act 1 uses edge height (leaf = 0); Acts 2-4 use node height (leaf = 1)
    if (m_actTitle.find("ACT 1") != std::string::npos)
    {
        data.height = (node->height > 0) ? (node->height - 1) : 0;
    }
    else
    {
        data.height = node->height;
    }
    data.index = -1;
    data.hideHeight = false;
    return data;
}

std::pair<int, int> LevelScreenBase::getActAndLevel() const
{
    int act = 0, lvl = 0;
    size_t aPos = m_actTitle.find("ACT ");
    if (aPos != std::string::npos)
    {
        act = std::atoi(m_actTitle.c_str() + aPos + 4);
    }
    size_t lPos = m_levelTitle.find("LEVEL ");
    if (lPos != std::string::npos)
    {
        const char* p = m_levelTitle.c_str() + lPos + 6;
        while (*p && *p != '.') p++;
        if (*p == '.') lvl = std::atoi(p + 1);
    }
    return { act, lvl };
}

void LevelScreenBase::resumeFromSaved()
{
    auto [act, lvl] = getActAndLevel();
    std::vector<PlayerAction> actions;
    if (!SaveSystem::loadResume(act, lvl, actions) || actions.empty())
    {
        return;
    }

    try
    {
        resetLevel();
        m_sharedActionHistory.clear();
        m_hintUsed = false;
        m_isReplaying = false;

        ILevelLogic* logic = getLevelLogic();
        if (logic)
        {
            logic->state.alarm = 0;
            logic->state.steps = 0;
            logic->state.penaltyPoints = 0;
            logic->state.penaltyCount = 0;
            logic->state.hintUsed = false;
            logic->state.finished = false;
            logic->state.won = false;
        }

        for (const auto& actObj : actions)
        {
            recordSharedAction(actObj);
            if (actObj.type == CLICK_HINT)
            {
                if (!m_hintUsed)
                {
                    m_hintUsed = true;
                    if (logic) logic->state.hintUsed = true;
                }
                else if (logic)
                {
                    logic->state.alarm += 2;
                    logic->state.checkGameOver();
                }
            }
            else
            {
                reapplyActionSilently(actObj);
            }
        }
        syncWithState();
        if (m_rootNode)
        {
            m_treeRenderer.computeLayout(m_rootNode, m_canvasBounds);
            autoFitTree();
        }
    }
    catch (...)
    {
        SaveSystem::clearResume(act, lvl);
        resetLevel();
        m_sharedActionHistory.clear();
        m_engine.showToast("Saved progress could not be restored", TOAST_ERROR);
    }
}

void LevelScreenBase::showResultModal(bool victory, int starCount, int stepCount, int optSteps, int penaltyPoints, int totalScore,
                                      std::function<void()> nextCallback, std::function<void()> retryCallback, std::function<void()> backCallback)
{
    std::string rankMsg = "";
    auto [act, lvl] = getActAndLevel();
    if (act >= 1 && act <= 4 && lvl >= 1 && lvl <= 5)
    {
        SaveSystem::clearResume(act, lvl);
    }

    if (victory)
    {
        if (act >= 1 && act <= 4 && lvl >= 1 && lvl <= 5)
        {
            SaveSystem::setWon(act, lvl, starCount);
        }

        std::string modeStr = m_levelTitle.empty() ? "Campaign" : m_levelTitle;
        int rank = LeaderboardManager::submitScore(GameEngine::getPlayerName(), modeStr, std::to_string(starCount) + " Stars", totalScore);
        if (rank > 0)
        {
            rankMsg = "New high score, rank " + std::to_string(rank);
        }
        else
        {
            rankMsg = "Score did not reach the top 10";
        }
    }
    else
    {
        rankMsg = "Score did not reach the top 10";
    }

    std::function<void()> replayCb = nullptr;
    if (!victory)
    {
        replayCb = [this]() { onReplayClicked(); };
    }

    m_resultModal.show(victory, starCount, stepCount, optSteps, penaltyPoints, totalScore,
                       nextCallback, retryCallback, backCallback, replayCb, rankMsg);
}

void LevelScreenBase::onBackClicked()
{
    auto [act, lvl] = getActAndLevel();
    int targetAct = (act >= 1 && act <= 4) ? act : 1;

    if (!m_resultModal.active && !m_sharedActionHistory.empty())
    {
        if (act >= 1 && act <= 4 && lvl >= 1 && lvl <= 5)
        {
            SaveSystem::saveResume(act, lvl, m_sharedActionHistory);
            m_engine.showToast("Progress saved", TOAST_INFO);
        }
    }

    m_engine.changeScreen(std::make_unique<CampaignScreen>(m_engine, targetAct));
}

void LevelScreenBase::recordSharedAction(const PlayerAction& action)
{
    m_sharedActionHistory.push_back(action);
}

void LevelScreenBase::layoutButtonBar(const std::vector<Button*>& buttons, const sf::FloatRect& containerBounds, float btnW, float btnH, float spacing)
{
    if (buttons.empty()) return;
    float totalW = static_cast<float>(buttons.size()) * btnW + static_cast<float>(buttons.size() - 1) * spacing;
    float startX = containerBounds.position.x + (containerBounds.size.x - totalW) * 0.5f;
    float btnY = containerBounds.position.y + (containerBounds.size.y - btnH) * 0.5f;

    for (size_t i = 0; i < buttons.size(); ++i)
    {
        if (buttons[i])
        {
            buttons[i]->bounds = sf::FloatRect(sf::Vector2f(startX + static_cast<float>(i) * (btnW + spacing), btnY), sf::Vector2f(btnW, btnH));
        }
    }
}

void LevelScreenBase::onFitClicked()
{
    m_isPanning = false;
    if (m_rootNode)
    {
        m_treeRenderer.computeLayout(m_rootNode, m_canvasBounds);
    }
    autoFitTree();
}

void LevelScreenBase::onHintClicked()
{
    ILevelLogic* logic = getLevelLogic();

    if (!m_hintUsed)
    {
        m_hintUsed = true;
        if (logic)
        {
            logic->state.hintUsed = true;
        }
        std::string hint = getLevelSpecificHint();
        m_engine.showToast(hint, TOAST_HINT);
        addToLog(hint, LOG_HINT);
        m_engine.audio.playHint();
    }
    else
    {
        // Second press and later: do NOT show a hint.
        // Show message: Hint already used.
        // Add exactly 2 to the alarm meter per press.
        if (logic)
        {
            logic->state.alarm += 2;
            logic->state.checkGameOver();
            setAlarm(logic->state.alarm, logic->state.alarmCap);
        }
        else
        {
            m_currentAlarm += 2;
            triggerMistakeFlash();
        }
        m_engine.showToast("Hint already used.", TOAST_ERROR);
        addToLog("Hint already used (+2 alarm)", LOG_WRONG);
        m_engine.audio.playWrong();
    }

    PlayerAction hintAct;
    hintAct.type = CLICK_HINT;
    recordSharedAction(hintAct);

    syncWithState();

    if (m_currentAlarm >= m_alarmCap)
    {
        m_engine.audio.playLose();
        showResultModal(false, 0, m_currentSteps, m_optimalSteps, m_penaltyPoints, 0,
            nullptr,
            [this]() { onResetClicked(); },
            [this]() { onBackClicked(); });
    }
}

void LevelScreenBase::onResetClicked()
{
    auto [act, lvl] = getActAndLevel();
    if (act >= 1 && act <= 4 && lvl >= 1 && lvl <= 5)
    {
        SaveSystem::clearResume(act, lvl);
    }
    resetLevel();
    m_sharedActionHistory.clear();
    m_hintUsed = false;
    m_isReplaying = false;
    m_replayTimer = 0.0f;
    m_replayActionIndex = 0;
    m_currentAlarm = 0;
    m_score = 0;
    m_currentSteps = 0;
    m_penaltyPoints = 0;

    ILevelLogic* logic = getLevelLogic();
    if (logic)
    {
        logic->state.alarm = 0;
        logic->state.steps = 0;
        logic->state.penaltyPoints = 0;
        logic->state.penaltyCount = 0;
        logic->state.hintUsed = false;
        logic->state.finished = false;
        logic->state.won = false;
    }

    syncWithState();
    m_engine.showToast("Level reset to initial state.", TOAST_INFO);
    m_engine.audio.playClick();
}

void LevelScreenBase::onUndoClicked()
{
    if (m_sharedActionHistory.empty())
    {
        m_engine.showToast("No moves made yet.", TOAST_INFO);
        return;
    }

    std::vector<PlayerAction> historyCopy = m_sharedActionHistory;
    historyCopy.pop_back();

    // Silently reset level from JSON without emitting reset sound/toast
    resetLevel();
    m_sharedActionHistory.clear();
    m_hintUsed = false;
    m_isReplaying = false;
    m_replayTimer = 0.0f;
    m_replayActionIndex = 0;

    ILevelLogic* logic = getLevelLogic();
    if (logic)
    {
        logic->state.alarm = 0;
        logic->state.steps = 0;
        logic->state.penaltyPoints = 0;
        logic->state.penaltyCount = 0;
        logic->state.hintUsed = false;
        logic->state.finished = false;
        logic->state.won = false;
    }

    // Reapply all actions except the last silently
    for (const auto& act : historyCopy)
    {
        recordSharedAction(act);
        if (act.type == CLICK_HINT)
        {
            if (!m_hintUsed)
            {
                m_hintUsed = true;
                if (logic) logic->state.hintUsed = true;
            }
            else if (logic)
            {
                logic->state.alarm += 2;
                logic->state.checkGameOver();
            }
        }
        else
        {
            reapplyActionSilently(act);
        }
    }

    syncWithState();
    m_engine.showToast("Last action undone.", TOAST_INFO);
    m_engine.audio.playClick();
}

void LevelScreenBase::onReplayClicked()
{
    if (m_sharedActionHistory.empty())
    {
        m_engine.showToast("No moves to replay.", TOAST_INFO);
        return;
    }

    std::vector<PlayerAction> historyCopy = m_sharedActionHistory;

    // Reset visually & silently
    resetLevel();
    m_sharedActionHistory = historyCopy;

    ILevelLogic* logic = getLevelLogic();
    if (logic)
    {
        logic->state.alarm = 0;
        logic->state.steps = 0;
        logic->state.penaltyPoints = 0;
        logic->state.penaltyCount = 0;
        logic->state.hintUsed = false;
        logic->state.finished = false;
        logic->state.won = false;
    }

    syncWithState();

    m_isReplaying = true;
    m_replayPaused = false;
    m_replayActionIndex = 0;
    m_replayTimer = 0.5f;
    m_engine.showToast("Replaying operation sequence...", TOAST_INFO);
    m_engine.audio.playClick();
}

void LevelScreenBase::stepReplayForward()
{
    if (m_sharedActionHistory.empty()) return;
    if (!m_isReplaying)
    {
        onReplayClicked();
        m_replayPaused = true;
    }
    if (m_replayActionIndex < m_sharedActionHistory.size())
    {
        const auto& act = m_sharedActionHistory[m_replayActionIndex];
        if (act.type != CLICK_HINT) reapplyActionAnimated(act);
        m_replayActionIndex++;
        m_engine.audio.playClick();
    }
}

void LevelScreenBase::stepReplayBackward()
{
    if (m_sharedActionHistory.empty() || m_replayActionIndex == 0) return;
    size_t targetIdx = m_replayActionIndex - 1;
    resetLevel();
    ILevelLogic* logic = getLevelLogic();
    if (logic)
    {
        logic->state.alarm = 0;
        logic->state.steps = 0;
        logic->state.penaltyPoints = 0;
        logic->state.penaltyCount = 0;
        logic->state.hintUsed = false;
        logic->state.finished = false;
        logic->state.won = false;
    }
    for (size_t i = 0; i < targetIdx; ++i)
    {
        if (m_sharedActionHistory[i].type != CLICK_HINT)
            reapplyActionSilently(m_sharedActionHistory[i]);
    }
    m_isReplaying = true;
    m_replayPaused = true;
    m_replayActionIndex = targetIdx;
    syncWithState();
    m_engine.audio.playClick();
}

void LevelScreenBase::onDrawSidePanel(sf::RenderTarget& target, const sf::FloatRect& panelBounds)
{
    // Default no-op implementation - derived screens may override to draw custom side-panel UI.
}

void LevelScreenBase::onNodeClicked(TreeNode* node)
{
    if (!node) return;
    m_engine.audio.playClick();
}

void LevelScreenBase::handleEvent(const sf::Event& event)
{
    m_eventConsumed = false;

    if (m_resultModal.active)
    {
        m_resultModal.handleEvent(event);
        m_eventConsumed = true;
        return;
    }

    if (auto* resized = event.getIf<sf::Event::Resized>())
    {
        onResize(resized->size.x, resized->size.y);
        return;
    }

    if (auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape)
        {
            onBackClicked();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::H)
        {
            onHintClicked();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::R)
        {
            onResetClicked();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::Z)
        {
            onUndoClicked();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::Left)
        {
            stepReplayBackward();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::Right)
        {
            stepReplayForward();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::Space)
        {
            if (m_isReplaying)
            {
                m_replayPaused = !m_replayPaused;
                m_engine.showToast(m_replayPaused ? "Replay paused." : "Replay resumed.", TOAST_INFO);
                m_eventConsumed = true;
                return;
            }
            m_spaceHeld = true;
        }
        else if (key->code == sf::Keyboard::Key::Num0 || key->code == sf::Keyboard::Key::Numpad0)
        {
            onFitClicked();
            m_eventConsumed = true;
            return;
        }
        else if (key->code == sf::Keyboard::Key::U && key->control && key->shift)
        {
            bool unlocked = SaveSystem::toggleUnlockAll();
            if (unlocked)
            {
                m_engine.audio.playWin();
                m_engine.showToast("DEV OVERRIDE: All levels unlocked!", TOAST_INFO);
            }
            else
            {
                m_engine.audio.playClick();
                m_engine.showToast("DEV OVERRIDE: Levels locked back to start state.", TOAST_INFO);
            }
            m_eventConsumed = true;
            return;
        }
    }

    if (auto* keyRel = event.getIf<sf::Event::KeyReleased>())
    {
        if (keyRel->code == sf::Keyboard::Key::Space)
        {
            m_spaceHeld = false;
        }
    }

    // Topmost hit-test routing for buttons:
    // One click triggers exactly one handler. Topmost visible button consumes the click.
    std::vector<Button*> activeBtns = { &m_backBtn, &m_fitBtn, &m_hintBtn, &m_undoBtn, &m_replayBtn, &m_resetBtn, &m_speedBtn };

    if (auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mpos(static_cast<float>(mouseBtn->position.x), static_cast<float>(mouseBtn->position.y));
            for (auto* btn : activeBtns)
            {
                if (btn && btn->enabled && btn->bounds.contains(mpos))
                {
                    m_pressedBtn = btn;
                    btn->handleEvent(event);
                    m_eventConsumed = true;
                    return;
                }
            }
        }
    }
    else if (auto* mouseRel = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (mouseRel->button == sf::Mouse::Button::Left && m_pressedBtn)
        {
            Button* btn = m_pressedBtn;
            m_pressedBtn = nullptr;
            btn->handleEvent(event);
            m_eventConsumed = true;

            if (btn->isClicked())
            {
                btn->resetClick();
                if (btn == &m_backBtn)        onBackClicked();
                else if (btn == &m_hintBtn)   onHintClicked();
                else if (btn == &m_undoBtn)   onUndoClicked();
                else if (btn == &m_replayBtn) onReplayClicked();
                else if (btn == &m_resetBtn)  onResetClicked();
                else if (btn == &m_fitBtn)    onFitClicked();
                else if (btn == &m_speedBtn)
                {
                    float cur = AnimationController::getSpeed();
                    float next = (cur < 0.75f) ? 1.0f : ((cur < 1.25f) ? 1.5f : ((cur < 1.75f) ? 2.0f : 0.5f));
                    SettingsManager::setSpeed(next);
                    m_speedBtn.label = (next == 0.5f) ? "0.5x" : ((next == 1.0f) ? "1.0x" : ((next == 1.5f) ? "1.5x" : "2.0x"));
                    m_engine.audio.playClick();
                }
            }
            return;
        }
    }

    // Mouse hover for buttons
    if (event.getIf<sf::Event::MouseMoved>())
    {
        for (auto* btn : activeBtns)
        {
            if (btn) btn->handleEvent(event);
        }
    }

    // Mouse Wheel Zoom centered on cursor (or scroll Operation Log when over log card)
    if (auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        sf::Vector2f mpos(static_cast<float>(wheel->position.x), static_cast<float>(wheel->position.y));
        if (m_logCardBounds.contains(mpos) && m_logMaxScroll > 0.0f)
        {
            m_logScrollOffset = std::clamp(m_logScrollOffset - wheel->delta * 28.0f, 0.0f, m_logMaxScroll);
            m_eventConsumed = true;
            return;
        }
        if (m_canvasBounds.contains(mpos))
        {
            float factor = (wheel->delta > 0) ? (1.0f / 1.15f) : 1.15f;
            float newZoom = std::clamp(m_zoomLevel * factor, 0.4f, 4.0f);
            factor = newZoom / m_zoomLevel;
            m_zoomLevel = newZoom;

            sf::Vector2f worldBefore = canvasToWorld(sf::Vector2i(wheel->position.x, wheel->position.y));
            m_canvasView.zoom(factor);
            sf::Vector2f worldAfter = canvasToWorld(sf::Vector2i(wheel->position.x, wheel->position.y));
            m_canvasView.move(worldBefore - worldAfter);
            m_eventConsumed = true;
            return;
        }
    }

    // Canvas Pan and Node Click
    if (auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        sf::Vector2f pixelPos(static_cast<float>(mouseBtn->position.x), static_cast<float>(mouseBtn->position.y));
        bool inCanvas = m_canvasBounds.contains(pixelPos);

        if (inCanvas)
        {
            if (mouseBtn->button == sf::Mouse::Button::Middle ||
                mouseBtn->button == sf::Mouse::Button::Right ||
                (mouseBtn->button == sf::Mouse::Button::Left && m_spaceHeld))
            {
                m_isPanning = true;
                m_panStartPixel = mouseBtn->position;
                m_panOriginCenter = m_canvasView.getCenter();
                m_sharedHoverNode = nullptr;
                m_hoverDelayTimer = 0.0f;
                m_eventConsumed = true;
                return;
            }
            else if (mouseBtn->button == sf::Mouse::Button::Left && !m_spaceHeld)
            {
                sf::Vector2f worldPos = canvasToWorld(mouseBtn->position);
                TreeNode* clicked = (m_rootNode) ? m_treeRenderer.getNodeAtPosition(m_rootNode, worldPos) : nullptr;
                if (clicked)
                {
                    onNodeClicked(clicked);
                    m_eventConsumed = true;
                    return;
                }
                else
                {
                    // Dragging canvas background freely
                    m_isPanning = true;
                    m_panStartPixel = mouseBtn->position;
                    m_panOriginCenter = m_canvasView.getCenter();
                    m_sharedHoverNode = nullptr;
                    m_hoverDelayTimer = 0.0f;
                    m_eventConsumed = true;
                    return;
                }
            }
        }
    }

    // Mouse Move (Pan update and Shared Node Hover)
    if (auto* mouseMove = event.getIf<sf::Event::MouseMoved>())
    {
        m_lastMousePixel = mouseMove->position;
        sf::Vector2f mpos(static_cast<float>(mouseMove->position.x), static_cast<float>(mouseMove->position.y));
        if (m_isPanning)
        {
            sf::Vector2i cur = mouseMove->position;
            sf::Vector2i delta = m_panStartPixel - cur;
            float scaleX = m_canvasView.getSize().x / m_canvasBounds.size.x;
            float scaleY = m_canvasView.getSize().y / m_canvasBounds.size.y;
            m_canvasView.setCenter(m_panOriginCenter + sf::Vector2f(delta.x * scaleX, delta.y * scaleY));
            m_sharedHoverNode = nullptr;
            m_hoverDelayTimer = 0.0f;
            m_eventConsumed = true;
            return;
        }
        else if (m_rootNode && m_canvasBounds.contains(mpos))
        {
            sf::Vector2f worldPos = canvasToWorld(mouseMove->position);
            TreeNode* hover = m_treeRenderer.getNodeAtPosition(m_rootNode, worldPos);
            m_treeRenderer.setHoveredNode(hover);
            if (hover != m_sharedHoverNode)
            {
                m_sharedHoverNode = hover;
                m_hoverDelayTimer = 0.0f;
            }
        }
        else
        {
            m_sharedHoverNode = nullptr;
            m_hoverDelayTimer = 0.0f;
            m_treeRenderer.setHoveredNode(nullptr);
        }
    }

    // Mouse Release (Stop Pan)
    if (auto* mouseRel = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (mouseRel->button == sf::Mouse::Button::Middle ||
            mouseRel->button == sf::Mouse::Button::Right ||
            mouseRel->button == sf::Mouse::Button::Left)
        {
            m_isPanning = false;
        }
    }
}

void LevelScreenBase::update(float dt)
{
    float scaledDt = AnimationController::apply(dt);
    if (m_pendingAutoFit)
    {
        autoFitTree();
    }

    if (m_resultModal.active)
    {
        m_resultModal.update(scaledDt);
        // If a screen change was requested while the modal was active, defer it until now.
        if (m_pendingScreenChange && m_pendingCallback)
        {
            // Reset flag before invoking to avoid re-entrancy issues.
            m_pendingScreenChange = false;
            auto cb = std::move(m_pendingCallback);
            m_pendingCallback = nullptr;
            cb();
        }
        return;
    }
    m_treeRenderer.update(scaledDt);

    // Animate telemetry values over ~200ms
    float tickRate = std::min(1.0f, dt * 12.0f);
    m_dispScore   += (static_cast<float>(m_score) - m_dispScore) * tickRate;
    m_dispSteps   += (static_cast<float>(m_currentSteps) - m_dispSteps) * tickRate;
    m_dispPenalty += (static_cast<float>(m_penaltyPoints) - m_dispPenalty) * tickRate;

    if (m_mistakeFlashTimer > 0.0f)
    {
        m_mistakeFlashTimer = std::max(0.0f, m_mistakeFlashTimer - dt);
    }

    if (m_sharedHoverNode && !m_isPanning)
    {
        m_hoverDelayTimer += dt;
    }

    for (auto& entry : m_logEntries)
    {
        if (entry.slideTimer > 0.0f)
        {
            entry.slideTimer = std::max(0.0f, entry.slideTimer - dt);
        }
    }

    // Shared Replay Player Animation Loop
    if (m_isReplaying && !m_replayPaused)
    {
        m_replayTimer -= scaledDt;
        if (m_replayTimer <= 0.0f)
        {
            if (m_replayActionIndex < m_sharedActionHistory.size())
            {
                reapplyActionAnimated(m_sharedActionHistory[m_replayActionIndex]);
                m_replayActionIndex++;
                m_replayTimer = 0.5f;
            }
            else
            {
                m_isReplaying = false;
                m_engine.showToast("Replay completed.", TOAST_INFO);
            }
        }
    }
}

static void drawSidebarCard(sf::RenderTarget& target, const Theme& theme, const sf::FloatRect& bounds,
                            const std::string& headerLabel, sf::Color borderOverride = sf::Color(96, 96, 91, 160))
{
    sf::RectangleShape bg(bounds.size);
    bg.setPosition(bounds.position);
    bg.setFillColor(sf::Color(13, 15, 16, 232));
    bg.setOutlineThickness(1.0f);
    bg.setOutlineColor(borderOverride);
    target.draw(bg);

    // 3px cyan accent stripe on left
    sf::RectangleShape accent(sf::Vector2f(3.0f, bounds.size.y));
    accent.setPosition(bounds.position);
    accent.setFillColor(Theme::BorderCyan);
    target.draw(accent);

    if (!headerLabel.empty())
    {
        sf::Text hdr(theme.fontMono, headerLabel, 10);
        hdr.setFillColor(sf::Color(255, 120, 96, 240));
        hdr.setStyle(sf::Text::Bold);
        hdr.setLetterSpacing(1.4f);
        hdr.setPosition(sf::Vector2f(bounds.position.x + 12.0f, bounds.position.y + 7.0f));
        target.draw(hdr);

        sf::RectangleShape div(sf::Vector2f(bounds.size.x - 24.0f, 1.0f));
        div.setPosition(sf::Vector2f(bounds.position.x + 12.0f, bounds.position.y + 23.0f));
        div.setFillColor(sf::Color(226, 218, 200, 45));
        target.draw(div);
    }
}

void LevelScreenBase::draw(sf::RenderTarget& target)
{
    const Theme& theme = m_engine.theme;
    float w = static_cast<float>(target.getSize().x);
    float h = static_cast<float>(target.getSize().y);

    auto [sector,room]=getActAndLevel();
    std::string image="environments/"+std::to_string(sector)+"-"+std::to_string(room);
    if(m_isReplaying) image="ui/replay";
    else if(m_hintBtn.hovered) image="ui/hint";
    else if(m_currentAlarm>0 && m_currentAlarm*4>=m_alarmCap*3) image=sector<=2?"characters/guard":"characters/drone";
    theme.scene(target,image,150);
    // 1. Top HUD Header Bar
    sf::RectangleShape hudBar(sf::Vector2f(w, 55.0f));
    hudBar.setFillColor(sf::Color(13, 15, 16, 240));
    hudBar.setOutlineThickness(1.0f);
    hudBar.setOutlineColor(sf::Color(96, 96, 91, 160));
    target.draw(hudBar);

    m_backBtn.draw(target, theme);

    sf::Text titleText(theme.fontUI, m_levelTitle, 19);
    titleText.setFillColor(Theme::TextPrimary);
    titleText.setStyle(sf::Text::Bold);
    titleText.setPosition(sf::Vector2f(125.0f, 10.0f));
    target.draw(titleText);

    sf::Text actText(theme.fontMono, m_actTitle, 11);
    actText.setFillColor(Theme::BorderCyan);
    actText.setPosition(sf::Vector2f(125.0f, 32.0f));
    target.draw(actText);

    // 2. Tree Canvas Area

    // Render tree with canvas view
    target.setView(m_canvasView);
    if (m_rootNode)
    {
        m_treeRenderer.draw(target, theme, m_rootNode);
    }
    onCustomDraw(target);

    // Restore default view for GUI panels
    target.setView(sf::View(sf::FloatRect({0,0},sf::Vector2f(target.getSize()))));

    // Fit button overlay on canvas
    m_fitBtn.draw(target, theme);

    // 3. Bottom Action Bar
    theme.drawPanel(target, m_actionBarBounds, sf::Color(96, 96, 91, 160), 1.0f);
    m_hintBtn.draw(target, theme);
    m_undoBtn.draw(target, theme);
    m_replayBtn.draw(target, theme);
    m_resetBtn.draw(target, theme);
    m_speedBtn.draw(target, theme);

    if (m_isReplaying && !m_sharedActionHistory.empty())
    {
        float scrubW = 140.0f;
        float scrubX = m_actionBarBounds.position.x + m_actionBarBounds.size.x - scrubW - 14.0f;
        float scrubY = m_actionBarBounds.position.y + (m_actionBarBounds.size.y - 8.0f) * 0.5f;
        sf::RectangleShape track(sf::Vector2f(scrubW, 8.0f));
        track.setPosition(sf::Vector2f(scrubX, scrubY));
        track.setFillColor(sf::Color(36, 38, 39, 220));
        target.draw(track);

        float frac = std::clamp(static_cast<float>(m_replayActionIndex) / static_cast<float>(m_sharedActionHistory.size()), 0.0f, 1.0f);
        sf::RectangleShape fill(sf::Vector2f(scrubW * frac, 8.0f));
        fill.setPosition(sf::Vector2f(scrubX, scrubY));
        fill.setFillColor(Theme::BorderCyan);
        target.draw(fill);
    }

    // 4. Redesigned Right Sidebar
    float px = m_sidePanelBounds.position.x;
    float py = m_sidePanelBounds.position.y;
    float pw = m_sidePanelBounds.size.x;
    float ph = m_sidePanelBounds.size.y;
    float curY = py;
    float gap = 10.0f;
    float pad = 12.0f;
    float scale = std::clamp(pw / 360.0f, 0.88f, 1.12f);
    unsigned int bodySz = static_cast<unsigned int>(std::round(12.0f * scale));

    // Card 1: LEVEL CARD (compact; hidden if window height < 640)
    if (h >= 640.0f)
    {
        // Parse short act badge e.g. "ACT 3"
        std::string actPill = m_actTitle;
        size_t colonPos = actPill.find(':');
        if (colonPos != std::string::npos) actPill = actPill.substr(0, colonPos);

        float pillW = 64.0f;
        float textMaxW = pw - pad * 2.0f - pillW - 10.0f;
        auto titleLines = UIText::wrapText(theme.fontUI, m_levelTitle, 13, textMaxW);
        float c1H = std::max(44.0f, 18.0f + static_cast<float>(titleLines.size()) * 17.0f);

        drawSidebarCard(target, theme, sf::FloatRect(sf::Vector2f(px, curY), sf::Vector2f(pw, c1H)), "");

        sf::RectangleShape pill(sf::Vector2f(pillW, 22.0f));
        pill.setPosition(sf::Vector2f(px + pad, curY + (c1H - 22.0f) * 0.5f));
        pill.setFillColor(sf::Color(226, 218, 200, 28));
        pill.setOutlineThickness(1.0f);
        pill.setOutlineColor(Theme::BorderCyan);
        target.draw(pill);

        sf::Text pillTxt(theme.fontMono, actPill, 10);
        pillTxt.setFillColor(Theme::BorderCyan);
        pillTxt.setStyle(sf::Text::Bold);
        UIText::centerTextInRect(pillTxt, pill.getGlobalBounds());
        target.draw(pillTxt);

        UIText::drawWrappedInRect(target, theme.fontUI, m_levelTitle, 13, Theme::TextPrimary,
            sf::FloatRect(sf::Vector2f(px + pad + pillW + 8.0f, curY + 4.0f), sf::Vector2f(textMaxW + 6.0f, c1H - 8.0f)),
            4.0f, UIText::ALIGN_LEFT);

        curY += c1H + gap;
    }

    // Card 2: MISSION CARD (objective + chips, dynamically sized)
    auto objLines = UIText::wrapText(theme.fontUI, m_instructionText, bodySz, pw - pad * 2.0f);
    float objH = static_cast<float>(objLines.size()) * (static_cast<float>(bodySz) * 1.35f);
    float chipsH = 0.0f;
    if (!m_missionChips.empty())
    {
        float cx = 0.0f;
        int chipRows = 1;
        for (const auto& ch : m_missionChips)
        {
            sf::Text meas(theme.fontMono, ch, 10);
            float cw = meas.getLocalBounds().size.x + 18.0f;
            if (cx > 0.0f && cx + cw > pw - pad * 2.0f)
            {
                chipRows++;
                cx = 0.0f;
            }
            cx += cw + 6.0f;
        }
        chipsH = static_cast<float>(chipRows) * 26.0f + 4.0f;
    }
    float c2H = std::max(72.0f, 30.0f + objH + chipsH + 10.0f);
    drawSidebarCard(target, theme, sf::FloatRect(sf::Vector2f(px, curY), sf::Vector2f(pw, c2H)), "MISSION");

    float objUsed = UIText::drawWrapped(target, theme.fontUI, m_instructionText, bodySz, Theme::TextPrimary,
        sf::Vector2f(px + pad, curY + 30.0f), pw - pad * 2.0f);

    if (!m_missionChips.empty())
    {
        float chipX = px + pad;
        float chipY = curY + 30.0f + objUsed + 4.0f;
        for (const auto& ch : m_missionChips)
        {
            sf::Text meas(theme.fontMono, ch, 10);
            float cw = std::min(pw - pad * 2.0f, meas.getLocalBounds().size.x + 16.0f);
            if (chipX + cw > px + pw - pad)
            {
                chipX = px + pad;
                chipY += 24.0f;
            }
            sf::RectangleShape chipBox(sf::Vector2f(cw, 20.0f));
            chipBox.setPosition(sf::Vector2f(chipX, chipY));
            chipBox.setFillColor(sf::Color(226, 218, 200, 22));
            chipBox.setOutlineThickness(1.0f);
            chipBox.setOutlineColor(sf::Color(226, 218, 200, 90));
            target.draw(chipBox);

            meas.setFillColor(Theme::BorderCyan);
            UIText::centerTextInRect(meas, chipBox.getGlobalBounds());
            target.draw(meas);
            chipX += cw + 6.0f;
        }
    }
    curY += c2H + gap;

    // Card 3: TELEMETRY CARD (2x2 stat grid + exact segmented alarm meter)
    float c3H = 166.0f;
    sf::Color telBorder = (m_mistakeFlashTimer > 0.0f) ? Theme::CrimsonAlarm : sf::Color(96, 96, 91, 160);
    drawSidebarCard(target, theme, sf::FloatRect(sf::Vector2f(px, curY), sf::Vector2f(pw, c3H)), "TELEMETRY", telBorder);

    float tileW = (pw - pad * 2.0f - 8.0f) * 0.5f;
    float tileH = 40.0f;
    float gridY = curY + 30.0f;

    auto drawStatTile = [&](int col, int row, const std::string& label, const std::string& val, sf::Color valCol, const std::string& sub = "") {
        float tx = px + pad + col * (tileW + 8.0f);
        float ty = gridY + row * (tileH + 6.0f);
        sf::RectangleShape tile(sf::Vector2f(tileW, tileH));
        tile.setPosition(sf::Vector2f(tx, ty));
        tile.setFillColor(sf::Color(36, 38, 39, 210));
        tile.setOutlineThickness(1.0f);
        tile.setOutlineColor(sf::Color(45, 62, 85, 140));
        target.draw(tile);

        sf::Text lTxt(theme.fontMono, label, 9);
        lTxt.setFillColor(Theme::TextMuted);
        lTxt.setPosition(sf::Vector2f(tx + 8.0f, ty + 4.0f));
        target.draw(lTxt);

        sf::Text vTxt(theme.fontMono, val, 14);
        vTxt.setFillColor(valCol);
        vTxt.setStyle(sf::Text::Bold);
        vTxt.setPosition(sf::Vector2f(tx + 8.0f, ty + 16.0f));
        target.draw(vTxt);

        if (!sub.empty())
        {
            sf::Text sTxt(theme.fontMono, sub, 9);
            sTxt.setFillColor(Theme::TextMuted);
            sf::FloatRect sb = sTxt.getLocalBounds();
            sTxt.setPosition(sf::Vector2f(tx + tileW - sb.size.x - sb.position.x - 8.0f, ty + 21.0f));
            target.draw(sTxt);
        }
    };

    int dispStepsInt   = static_cast<int>(std::round(m_dispSteps));
    int dispScoreInt   = static_cast<int>(std::round(m_dispScore));
    int dispPenaltyInt = static_cast<int>(std::round(m_dispPenalty));

    drawStatTile(0, 0, "STEPS",   std::to_string(dispStepsInt), Theme::TextPrimary, "of " + std::to_string(m_optimalSteps) + " opt");
    drawStatTile(1, 0, "SCORE",   std::to_string(dispScoreInt), Theme::BorderCyan);
    drawStatTile(0, 1, "PENALTY", std::to_string(dispPenaltyInt), (m_penaltyPoints > 0) ? Theme::CrimsonAlarm : Theme::TextMuted);
    drawStatTile(1, 1, "HINT",    m_hintUsed ? "Used" : "Available", m_hintUsed ? Theme::AccentYellow : Theme::SuccessEmerald);

    // Alarm Meter
    float alarmY = gridY + tileH * 2.0f + 16.0f;
    sf::Text aLbl(theme.fontMono, "ALARM", 10);
    aLbl.setFillColor(Theme::TextMuted);
    aLbl.setStyle(sf::Text::Bold);
    aLbl.setPosition(sf::Vector2f(px + pad, alarmY));
    target.draw(aLbl);

    std::string aValStr = std::to_string(m_currentAlarm) + " / " + std::to_string(m_alarmCap);
    sf::Text aVal(theme.fontMono, aValStr, 10);
    float alarmRatio = (m_alarmCap > 0) ? (static_cast<float>(m_currentAlarm) / static_cast<float>(m_alarmCap)) : 0.0f;
    sf::Color alarmCol = (alarmRatio > 0.8f) ? Theme::CrimsonAlarm : ((alarmRatio >= 0.5f) ? Theme::AccentYellow : Theme::BorderCyan);
    aVal.setFillColor(alarmCol);
    aVal.setStyle(sf::Text::Bold);
    sf::FloatRect avb = aVal.getLocalBounds();
    aVal.setPosition(sf::Vector2f(px + pw - pad - avb.size.x - avb.position.x, alarmY));
    target.draw(aVal);

    float barX = px + pad;
    float barY = alarmY + 16.0f;
    float barW = pw - pad * 2.0f;
    float barH = 12.0f;

    if (m_alarmCap > 24)
    {
        sf::RectangleShape track(sf::Vector2f(barW, barH));
        track.setPosition(sf::Vector2f(barX, barY));
        track.setFillColor(sf::Color(36, 38, 39, 220));
        track.setOutlineThickness(1.0f);
        track.setOutlineColor(Theme::BorderMuted);
        target.draw(track);

        float fillW = std::clamp(alarmRatio, 0.0f, 1.0f) * barW;
        if (fillW > 0.0f)
        {
            sf::RectangleShape fill(sf::Vector2f(fillW, barH));
            fill.setPosition(sf::Vector2f(barX, barY));
            fill.setFillColor(alarmCol);
            target.draw(fill);
        }
    }
    else
    {
        int numSegs = std::max(1, m_alarmCap);
        float segGap = 3.0f;
        float segW = (barW - (numSegs - 1) * segGap) / static_cast<float>(numSegs);
        int filledSegs = std::clamp(m_currentAlarm, 0, numSegs);
        for (int s = 0; s < numSegs; ++s)
        {
            sf::FloatRect segRect(sf::Vector2f(barX + s * (segW + segGap), barY), sf::Vector2f(segW, barH));
            if (s < filledSegs)
            {
                if (s == filledSegs - 1)
                {
                    theme.drawGlowOutline(target, segRect, alarmCol, 0.7f);
                }
                sf::RectangleShape seg(segRect.size);
                seg.setPosition(segRect.position);
                seg.setFillColor(alarmCol);
                target.draw(seg);
            }
            else
            {
                sf::RectangleShape seg(segRect.size);
                seg.setPosition(segRect.position);
                seg.setFillColor(sf::Color(36, 38, 39, 220));
                seg.setOutlineThickness(1.0f);
                seg.setOutlineColor(sf::Color(45, 62, 85, 140));
                target.draw(seg);
            }
        }
    }

    sf::Text lockCap(theme.fontMono, "Lockdown at " + std::to_string(m_alarmCap), 9);
    lockCap.setFillColor(Theme::TextMuted);
    lockCap.setPosition(sf::Vector2f(barX, barY + barH + 4.0f));
    target.draw(lockCap);

    curY += c3H + gap;

    // Card 4: PROGRESS CARD (only when level reports progress and height allows)
    if (m_progressTotal > 0 && h >= 600.0f)
    {
        float c4H = 54.0f;
        drawSidebarCard(target, theme, sf::FloatRect(sf::Vector2f(px, curY), sf::Vector2f(pw, c4H)), "");

        sf::Text pLbl(theme.fontMono, m_progressLabel, 11);
        pLbl.setFillColor(Theme::TextPrimary);
        pLbl.setPosition(sf::Vector2f(px + pad, curY + 8.0f));
        target.draw(pLbl);

        float pBarW = pw - pad * 2.0f;
        sf::RectangleShape pTrack(sf::Vector2f(pBarW, 8.0f));
        pTrack.setPosition(sf::Vector2f(px + pad, curY + 32.0f));
        pTrack.setFillColor(sf::Color(36, 38, 39, 220));
        target.draw(pTrack);

        float frac = std::clamp(static_cast<float>(m_progressCurrent) / static_cast<float>(m_progressTotal), 0.0f, 1.0f);
        if (frac > 0.0f)
        {
            sf::RectangleShape pFill(sf::Vector2f(pBarW * frac, 8.0f));
            pFill.setPosition(sf::Vector2f(px + pad, curY + 32.0f));
            pFill.setFillColor(Theme::SuccessEmerald);
            target.draw(pFill);
        }
        curY += c4H + gap;
    }

    // Reserve space for custom level panels at bottom if derived screen uses it
    float remH = (py + ph) - curY;
    float customH = std::min(std::max(0.0f, remH * 0.48f), 190.0f);
    float logH = std::max(72.0f, remH - customH - gap);

    // Card 5: OPERATION LOG CARD (fills remaining height above custom controls)
    m_logCardBounds = sf::FloatRect(sf::Vector2f(px, curY), sf::Vector2f(pw, logH));
    drawSidebarCard(target, theme, m_logCardBounds, "OPERATION LOG");

    float logContentTop = curY + 28.0f;
    float logContentH = std::max(10.0f, logH - 36.0f);
    float rowTextMaxW = pw - pad * 2.0f - 58.0f;

    if (m_logEntries.empty())
    {
        m_logMaxScroll = 0.0f;
        UIText::drawWrappedInRect(target, theme.fontUI, "No actions yet. Your moves will appear here.", 11,
            Theme::TextMuted, sf::FloatRect(sf::Vector2f(px + pad, logContentTop + 4.0f), sf::Vector2f(pw - pad * 2.0f, logContentH)),
            4.0f, UIText::ALIGN_CENTER);
    }
    else
    {
        float totalContentH = 0.0f;
        std::vector<float> rowHeights;
        rowHeights.reserve(m_logEntries.size());
        for (const auto& entry : m_logEntries)
        {
            auto lines = UIText::wrapText(theme.fontUI, entry.message, 11, rowTextMaxW);
            float rh = std::max(22.0f, static_cast<float>(lines.size()) * 15.0f + 8.0f);
            rowHeights.push_back(rh);
            totalContentH += rh;
        }
        m_logMaxScroll = std::max(0.0f, totalContentH - logContentH);
        m_logScrollOffset = std::clamp(m_logScrollOffset, 0.0f, m_logMaxScroll);

        // Clip log rows cleanly to card viewport
        sf::View logView(sf::FloatRect(sf::Vector2f(px + 3.0f, logContentTop + m_logScrollOffset),
                                       sf::Vector2f(pw - 6.0f, logContentH)));
        logView.setViewport(sf::FloatRect(
            sf::Vector2f((px + 3.0f) / w, logContentTop / h),
            sf::Vector2f((pw - 6.0f) / w, logContentH / h)));
        target.setView(logView);

        float ry = logContentTop;
        for (size_t i = 0; i < m_logEntries.size(); ++i)
        {
            const auto& entry = m_logEntries[i];
            float rh = rowHeights[i];
            float slideX = (entry.slideTimer > 0.0f) ? (entry.slideTimer / 0.15f) * 20.0f : 0.0f;

            if (i % 2 == 1)
            {
                sf::RectangleShape rowBg(sf::Vector2f(pw - 12.0f, rh));
                rowBg.setPosition(sf::Vector2f(px + 6.0f, ry));
                rowBg.setFillColor(sf::Color(255, 255, 255, 8));
                target.draw(rowBg);
            }

            sf::Color dotCol = Theme::BorderCyan;
            std::string icon = "*";
            if (entry.type == LOG_CORRECT) { dotCol = Theme::SuccessEmerald; icon = "+"; }
            else if (entry.type == LOG_WRONG) { dotCol = Theme::CrimsonAlarm; icon = "x"; }
            else if (entry.type == LOG_HINT) { dotCol = Theme::AccentYellow; icon = "?"; }

            sf::CircleShape dot(4.0f);
            dot.setPosition(sf::Vector2f(px + pad + slideX, ry + 7.0f));
            dot.setFillColor(dotCol);
            target.draw(dot);

            UIText::drawWrapped(target, theme.fontUI, entry.message, 11, Theme::TextPrimary,
                sf::Vector2f(px + pad + 14.0f + slideX, ry + 3.0f), rowTextMaxW);

            sf::Text stepTxt(theme.fontMono, "S" + std::to_string(entry.step), 10);
            stepTxt.setFillColor(Theme::TextMuted);
            sf::FloatRect stb = stepTxt.getLocalBounds();
            stepTxt.setPosition(sf::Vector2f(px + pw - pad - 8.0f - stb.size.x - stb.position.x, ry + 4.0f));
            target.draw(stepTxt);

            ry += rh;
        }
        target.setView(sf::View(sf::FloatRect({0,0},sf::Vector2f(target.getSize()))));

        // Thin scrollbar when overflowing
        if (m_logMaxScroll > 0.0f)
        {
            float sbH = std::max(18.0f, (logContentH / totalContentH) * logContentH);
            float sbY = logContentTop + (m_logScrollOffset / m_logMaxScroll) * (logContentH - sbH);
            sf::RectangleShape sb(sf::Vector2f(3.0f, sbH));
            sb.setPosition(sf::Vector2f(px + pw - 6.0f, sbY));
            sb.setFillColor(sf::Color(226, 218, 200, 130));
            target.draw(sb);
        }
    }

    // Derived level custom side panel area (below log)
    if (customH > 10.0f)
    {
        sf::FloatRect customSlot(sf::Vector2f(px + 8.0f, curY + logH + gap), sf::Vector2f(pw - 16.0f, customH));
        onDrawSidePanel(target, customSlot);
    }

    // 5. Window-Space Shared Hover Tooltip (after 120ms delay, hidden during pan/modal)
    if (m_sharedHoverNode && !m_isPanning && m_hoverDelayTimer >= 0.12f && !m_resultModal.active)
    {
        NodeTooltipData tip = getNodeTooltipData(m_sharedHoverNode);
        TreeRenderer::drawTooltipAtCursor(target, theme, tip,
            sf::Vector2f(static_cast<float>(m_lastMousePixel.x), static_cast<float>(m_lastMousePixel.y)),
            sf::Vector2f(w, h));
    }

    // 6. Result Modal (top layer)
    if (m_resultModal.active)
    {
        m_resultModal.draw(target, theme, sf::Vector2f(w, h));
    }
}
