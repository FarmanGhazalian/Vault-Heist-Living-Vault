#include "gui/Act4LevelScreen.h"
#include "gui/CampaignScreen.h"
#include "gui/GameEngine.h"
#include "backend/Act4Level1.h"
#include "backend/Act4Level2.h"
#include "backend/Act4Level3.h"
#include "backend/Act4Level4.h"
#include "backend/Act4Level5.h"
#include "backend/MaxHeap.h"
#include "backend/SaveSystem.h"
#include "backend/ScoreSystem.h"
#include "gui/TreeRenderer.h"
#include "gui/AnimationController.h"
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <sstream>

Act4LevelScreen::Act4LevelScreen(GameEngine& engine, int levelNum)
    : LevelScreenBase(engine, "ACT 4: THE HEAP FORTRESS", "LEVEL 4." + std::to_string(levelNum))
    , m_levelNum(levelNum)
    , m_firstSelectedIdx(-1)
    , m_firstSelectedNode(nullptr)
    , m_shakeTimer(0.0f)
    , m_shakingNode(nullptr)
    , m_correctTimer(0.0f)
    , m_correctNode(nullptr)
    , m_hoverNode(nullptr)
{
    resetLevel();
}

const MaxHeap* Act4LevelScreen::getHeap() const
{
    if (!m_logic) return nullptr;
    if (m_levelNum == 1) return &static_cast<Act4Level1*>(m_logic.get())->getHeap();
    if (m_levelNum == 2) return &static_cast<Act4Level2*>(m_logic.get())->getHeap();
    if (m_levelNum == 3) return &static_cast<Act4Level3*>(m_logic.get())->getHeap();
    if (m_levelNum == 4) return &static_cast<Act4Level4*>(m_logic.get())->getHeap();
    if (m_levelNum == 5) return &static_cast<Act4Level5*>(m_logic.get())->getHeap();
    return nullptr;
}

void Act4LevelScreen::rebuildTreeFromHeap()
{
    m_heapTreeNodes.clear();
    m_rootNode = nullptr;

    const MaxHeap* hp = getHeap();
    if (!hp || hp->getCount() <= 0) return;

    int n = hp->getCount();
    m_heapTreeNodes.reserve(n);

    for (int i = 0; i < n; ++i)
    {
        auto node = std::make_unique<TreeNode>();
        node->val = hp->getAt(i);
        node->left = nullptr;
        node->right = nullptr;
        node->height = 1;
        node->size = 1;
        node->isVisited = (i >= hp->getHeapSize()); // Mark sorted/extracted elements visually
        m_heapTreeNodes.push_back(std::move(node));
    }

    for (int i = 0; i < n; ++i)
    {
        int leftIdx = 2 * i + 1;
        int rightIdx = 2 * i + 2;
        if (leftIdx < n)  m_heapTreeNodes[i]->left = m_heapTreeNodes[leftIdx].get();
        if (rightIdx < n) m_heapTreeNodes[i]->right = m_heapTreeNodes[rightIdx].get();
    }

    m_rootNode = m_heapTreeNodes[0].get();
    TreeRenderer::updateNodeMetrics(m_rootNode);
    m_treeRenderer.computeLayout(m_rootNode, m_canvasBounds);
    autoFitTree();
}

int Act4LevelScreen::getNodeHeapIndex(TreeNode* node) const
{
    if (!node) return -1;
    for (size_t i = 0; i < m_heapTreeNodes.size(); ++i)
    {
        if (m_heapTreeNodes[i].get() == node)
            return static_cast<int>(i);
    }
    return -1;
}

static int calcActiveHeapHeight(int idx, int heapSize)
{
    if (idx < 0 || idx >= heapSize) return 0;
    int lh = calcActiveHeapHeight(2 * idx + 1, heapSize);
    int rh = calcActiveHeapHeight(2 * idx + 2, heapSize);
    return 1 + std::max(lh, rh);
}

static int calcActiveHeapSize(int idx, int heapSize)
{
    if (idx < 0 || idx >= heapSize) return 0;
    return 1 + calcActiveHeapSize(2 * idx + 1, heapSize) + calcActiveHeapSize(2 * idx + 2, heapSize);
}

NodeTooltipData Act4LevelScreen::getNodeTooltipData(TreeNode* node) const
{
    NodeTooltipData data;
    if (!node) return data;
    data.key = node->val;
    int idx = getNodeHeapIndex(node);
    data.index = idx;
    const MaxHeap* hp = getHeap();
    int activeSize = hp ? hp->getHeapSize() : 0;
    if (idx >= 0 && idx < activeSize)
    {
        data.height = calcActiveHeapHeight(idx, activeSize);
        data.size = calcActiveHeapSize(idx, activeSize);
    }
    else
    {
        data.height = 1;
        data.size = 1;
    }
    data.hideHeight = false;
    return data;
}

void Act4LevelScreen::resetLevel()
{
    m_firstSelectedIdx = -1;
    m_firstSelectedNode = nullptr;
    m_shakeTimer = 0.0f;
    m_shakingNode = nullptr;
    m_correctTimer = 0.0f;
    m_correctNode = nullptr;
    m_hoveredCellIdx = -1;
    m_swapAnimTimer = 0.0f;
    m_swapIdxA = -1;
    m_swapIdxB = -1;

    switch (m_levelNum)
    {
        case 1: m_logic = std::make_unique<Act4Level1>(); break;
        case 2: m_logic = std::make_unique<Act4Level2>(); break;
        case 3: m_logic = std::make_unique<Act4Level3>(); break;
        case 4: m_logic = std::make_unique<Act4Level4>(); break;
        case 5: m_logic = std::make_unique<Act4Level5>(); break;
        default: m_logic = std::make_unique<Act4Level1>(); break;
    }

    std::string path = "levels/Act4Level" + std::to_string(m_levelNum) + ".json";
    if (!std::filesystem::exists(path))
    {
        path = "VaultHeist/levels/Act4Level" + std::to_string(m_levelNum) + ".json";
    }

    bool loaded = false;
    if (m_levelNum == 1) loaded = static_cast<Act4Level1*>(m_logic.get())->initLevel(path);
    else if (m_levelNum == 2) loaded = static_cast<Act4Level2*>(m_logic.get())->initLevel(path);
    else if (m_levelNum == 3) loaded = static_cast<Act4Level3*>(m_logic.get())->initLevel(path);
    else if (m_levelNum == 4) loaded = static_cast<Act4Level4*>(m_logic.get())->initLevel(path);
    else if (m_levelNum == 5) loaded = static_cast<Act4Level5*>(m_logic.get())->initLevel(path);

    if (loaded)
    {
        rebuildTreeFromHeap();
        syncWithState();

        if (m_levelNum == 1) setInstruction("Heapify the vault rooms into a valid Max-Heap by clicking two elements to swap.");
        else if (m_levelNum == 2) setInstruction("Repair security locks by sifting violated nodes to restore Max-Heap order.");
        else if (m_levelNum == 3) setInstruction("Extract the maximum root element and sift down to sort the vault.");
        else if (m_levelNum == 4) setInstruction("Sort all vault security codes quickly using heap extraction swaps.");
        else if (m_levelNum == 5) setInstruction("Final Vault: Build the Max-Heap and execute full in-place heapsort.");
    }
    else
    {
        setInstruction("Failed to load level file: " + path);
    }
}

void Act4LevelScreen::syncWithState()
{
    if (!m_logic) return;
    const LevelState& state = m_logic->getState();
    setAlarm(state.alarm, state.alarmCap);
    setScore(ScoreSystem::score(state));
    setSteps(state.steps, state.optimalSteps);
    setPenalty(state.penaltyPoints);

    const MaxHeap* hp = getHeap();
    if (hp)
    {
        int total = hp->getCount();
        int active = hp->getHeapSize();
        int sorted = std::max(0, total - active);
        std::vector<std::string> chips;
        chips.push_back("Active heap: " + std::to_string(active) + " of " + std::to_string(total));
        if (sorted > 0) chips.push_back("Sorted: " + std::to_string(sorted));
        setMissionChips(chips);

        if (m_levelNum >= 3 && total > 0)
        {
            setProgress(sorted, total, "Sorted " + std::to_string(sorted) + " of " + std::to_string(total));
        }
    }
}

std::string Act4LevelScreen::getLevelSpecificHint()
{
    if (!m_logic) return "Select parent and child to swap and satisfy heap order.";
    PlayerAction action;
    action.type = CLICK_HINT;
    ActionResult res = m_logic->processAction(action);
    return res.message.empty() ? "Select parent and child to swap and satisfy heap order." : res.message;
}

ILevelLogic* Act4LevelScreen::getLevelLogic()
{
    return m_logic.get();
}

void Act4LevelScreen::onResetClicked()
{
    LevelScreenBase::onResetClicked();
    resetLevel();
    rebuildTreeFromHeap();
}

void Act4LevelScreen::reapplyActionSilently(const PlayerAction& action)
{
    if (m_logic)
    {
        m_logic->processAction(action);
        rebuildTreeFromHeap();
    }
    syncWithState();
}

void Act4LevelScreen::onNodeClicked(TreeNode* node)
{
    if (!node) return;
    handleIndexSelection(getNodeHeapIndex(node));
}

void Act4LevelScreen::handleIndexSelection(int idx)
{
    if (idx < 0 || !m_logic || m_logic->isFinished() || m_resultModal.active) return;
    if (idx >= static_cast<int>(m_heapTreeNodes.size())) return;

    TreeNode* node = m_heapTreeNodes[idx].get();

    if (m_firstSelectedIdx < 0)
    {
        m_firstSelectedIdx = idx;
        m_firstSelectedNode = node;
        m_engine.audio.playClick();
        return;
    }

    if (m_firstSelectedIdx == idx)
    {
        m_firstSelectedIdx = -1;
        m_firstSelectedNode = nullptr;
        m_engine.audio.playClick();
        return;
    }

    PlayerAction action;
    action.type = SWAP_ELEMENTS;
    action.nodeA = m_firstSelectedIdx;
    action.nodeB = idx;

    int prevA = m_firstSelectedIdx;
    int prevB = idx;
    ActionResult res = m_logic->processAction(action);
    syncWithState();

    if (res.correct)
    {
        recordSharedAction(action);
        m_engine.audio.playCorrect();
        m_correctNode = node;
        m_correctTimer = 0.5f;
        m_swapIdxA = prevA;
        m_swapIdxB = prevB;
        m_swapAnimTimer = 0.35f;

        addToLog("Swapped index " + std::to_string(prevA) + " and " + std::to_string(prevB), LOG_CORRECT);
        rebuildTreeFromHeap();

        if (m_logic->isWon())
        {
            m_engine.audio.playWin();
            const LevelState& s = m_logic->getState();
            int stars = ScoreSystem::stars(s);
            int score = ScoreSystem::score(s);
            SaveSystem::setWon(4, m_levelNum, stars);

            std::string extraMsg = "";
            if (m_levelNum == 5)
            {
                const MaxHeap* hp = getHeap();
                std::ostringstream oss;
                oss << "Final Vault Unlocked! Sorted: ";
                if (hp)
                {
                    for (int k = 0; k < hp->getCount(); ++k)
                    {
                        if (k > 0) oss << ", ";
                        oss << hp->getAt(k);
                    }
                }
                extraMsg = oss.str();
                m_engine.showToast("Final Vault Unlocked!", TOAST_CORRECT);
            }

            showResultModal(true, stars, s.steps, s.optimalSteps, s.penaltyPoints, score,
                [this]() {
                    if (m_levelNum < 5)
                        m_engine.changeScreen(std::make_unique<Act4LevelScreen>(m_engine, m_levelNum + 1));
                    else
                        m_engine.changeScreen(std::make_unique<CampaignScreen>(m_engine));
                },
                [this]() { resetLevel(); },
                [this]() { onBackClicked(); }
            );
            if (!extraMsg.empty())
            {
                m_resultModal.message = extraMsg;
            }
        }
    }
    else
    {
        m_engine.audio.playWrong();
        m_shakingNode = node;
        m_shakeTimer = 0.35f;
        std::string errMsg = res.message.empty() ? "Invalid swap operation." : res.message;
        m_engine.showToast(errMsg, TOAST_ERROR);
        addToLog(errMsg, LOG_WRONG);

        if (m_logic->isFinished() && !m_logic->isWon())
        {
            m_engine.audio.playLose();
            const LevelState& s = m_logic->getState();
            showResultModal(false, 0, s.steps, s.optimalSteps, s.penaltyPoints, 0,
                nullptr,
                [this]() { resetLevel(); },
                [this]() { onBackClicked(); }
            );
        }
    }

    m_firstSelectedIdx = -1;
    m_firstSelectedNode = nullptr;
}

void Act4LevelScreen::handleEvent(const sf::Event& event)
{
    if (!m_resultModal.active)
    {
        if (auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
        {
            if (mb->button == sf::Mouse::Button::Left)
            {
                sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
                for (size_t i = 0; i < m_arrayCellBounds.size(); ++i)
                {
                    if (m_arrayCellBounds[i].contains(mpos))
                    {
                        handleIndexSelection(static_cast<int>(i));
                        return;
                    }
                }
            }
        }
        if (auto* mm = event.getIf<sf::Event::MouseMoved>())
        {
            sf::Vector2f mpos(static_cast<float>(mm->position.x), static_cast<float>(mm->position.y));
            m_hoveredCellIdx = -1;
            for (size_t i = 0; i < m_arrayCellBounds.size(); ++i)
            {
                if (m_arrayCellBounds[i].contains(mpos))
                {
                    m_hoveredCellIdx = static_cast<int>(i);
                    break;
                }
            }
        }
    }

    LevelScreenBase::handleEvent(event);

    // Sync hovered node from array cell hover if mouse isn't over a tree node
    if (m_hoveredCellIdx >= 0 && m_hoveredCellIdx < static_cast<int>(m_heapTreeNodes.size()))
    {
        m_hoverNode = m_heapTreeNodes[m_hoveredCellIdx].get();
        m_treeRenderer.setHoveredNode(m_hoverNode);
    }
    else
    {
        m_hoverNode = m_sharedHoverNode;
    }
}

void Act4LevelScreen::update(float dt)
{
    LevelScreenBase::update(dt);
    float scaled = AnimationController::apply(dt);
    if (m_shakeTimer > 0.0f)
    {
        m_shakeTimer -= scaled;
        if (m_shakeTimer <= 0.0f) m_shakingNode = nullptr;
    }
    if (m_correctTimer > 0.0f)
    {
        m_correctTimer -= scaled;
        if (m_correctTimer <= 0.0f) m_correctNode = nullptr;
    }
    if (m_swapAnimTimer > 0.0f)
    {
        m_swapAnimTimer -= scaled;
        if (m_swapAnimTimer <= 0.0f)
        {
            m_swapIdxA = -1;
            m_swapIdxB = -1;
        }
    }
}

void Act4LevelScreen::onCustomDraw(sf::RenderTarget& target)
{
    const Theme& theme = m_engine.theme;
    const MaxHeap* hp = getHeap();
    int activeSize = hp ? hp->getHeapSize() : 0;

    // 1. Highlight root as MAX in tree view
    if (m_rootNode && activeSize > 0)
    {
        sf::CircleShape maxRing(Theme::NodeRadius + 5.0f);
        maxRing.setOrigin(sf::Vector2f(Theme::NodeRadius + 5.0f, Theme::NodeRadius + 5.0f));
        maxRing.setPosition(m_rootNode->position);
        maxRing.setFillColor(sf::Color::Transparent);
        maxRing.setOutlineThickness(2.0f);
        maxRing.setOutlineColor(Theme::AccentYellow);
        target.draw(maxRing);

        sf::Text maxBadge(theme.fontMono, "MAX", 9);
        maxBadge.setFillColor(Theme::AccentYellow);
        maxBadge.setStyle(sf::Text::Bold);
        sf::FloatRect mb = maxBadge.getLocalBounds();
        maxBadge.setPosition(sf::Vector2f(m_rootNode->position.x - mb.size.x * 0.5f - mb.position.x,
                                          m_rootNode->position.y - Theme::NodeRadius - 18.0f));
        target.draw(maxBadge);
    }

    // 2. Indicate invalid heap relationships (child > parent) with crimson outline + "!" badge
    if (hp)
    {
        for (int i = 1; i < activeSize && i < static_cast<int>(m_heapTreeNodes.size()); ++i)
        {
            int p = (i - 1) / 2;
            if (hp->getAt(i) > hp->getAt(p))
            {
                TreeNode* bad = m_heapTreeNodes[i].get();
                sf::CircleShape badRing(Theme::NodeRadius + 3.0f);
                badRing.setOrigin(sf::Vector2f(Theme::NodeRadius + 3.0f, Theme::NodeRadius + 3.0f));
                badRing.setPosition(bad->position);
                badRing.setFillColor(sf::Color::Transparent);
                badRing.setOutlineThickness(2.0f);
                badRing.setOutlineColor(Theme::CrimsonAlarm);
                target.draw(badRing);

                sf::Text ex(theme.fontMono, "!", 11);
                ex.setFillColor(Theme::CrimsonAlarm);
                ex.setStyle(sf::Text::Bold);
                ex.setPosition(bad->position + sf::Vector2f(Theme::NodeRadius + 4.0f, -Theme::NodeRadius - 4.0f));
                target.draw(ex);
            }
        }
    }

    // 3. HEAP_SWAP simultaneous highlight arc in tree view
    if (m_swapAnimTimer > 0.0f && m_swapIdxA >= 0 && m_swapIdxB >= 0 &&
        m_swapIdxA < static_cast<int>(m_heapTreeNodes.size()) &&
        m_swapIdxB < static_cast<int>(m_heapTreeNodes.size()))
    {
        TreeNode* nA = m_heapTreeNodes[m_swapIdxA].get();
        TreeNode* nB = m_heapTreeNodes[m_swapIdxB].get();
        sf::VertexArray swapLine(sf::PrimitiveType::Lines, 2);
        swapLine[0].position = nA->position;
        swapLine[0].color = Theme::SuccessEmerald;
        swapLine[1].position = nB->position;
        swapLine[1].color = Theme::SuccessEmerald;
        target.draw(swapLine);
    }

    // 4. Selection ring
    if (m_firstSelectedNode)
    {
        sf::CircleShape selRing(Theme::NodeRadius + 4.0f);
        selRing.setOrigin(sf::Vector2f(Theme::NodeRadius + 4.0f, Theme::NodeRadius + 4.0f));
        selRing.setPosition(m_firstSelectedNode->position);
        selRing.setFillColor(sf::Color::Transparent);
        selRing.setOutlineThickness(2.5f);
        selRing.setOutlineColor(Theme::AccentYellow);
        target.draw(selRing);
    }

    // 5. Wrong shake ring
    if (m_shakingNode && m_shakeTimer > 0.0f)
    {
        sf::CircleShape shakeRing(Theme::NodeRadius + 5.0f);
        shakeRing.setOrigin(sf::Vector2f(Theme::NodeRadius + 5.0f, Theme::NodeRadius + 5.0f));
        shakeRing.setPosition(m_shakingNode->position + Tween::shake(m_shakeTimer, 7.0f));
        shakeRing.setFillColor(sf::Color::Transparent);
        shakeRing.setOutlineThickness(3.0f);
        shakeRing.setOutlineColor(Theme::CrimsonAlarm);
        target.draw(shakeRing);
    }

    // 6. Draw synchronized array strip in window space (restore canvas view afterwards)
    sf::View prevView = target.getView();
    target.setView(sf::View(sf::FloatRect({0,0},sf::Vector2f(target.getSize()))));
    drawArrayStrip(target);
    target.setView(prevView);
}

void Act4LevelScreen::drawArrayStrip(sf::RenderTarget& target)
{
    const Theme& theme = m_engine.theme;
    const MaxHeap* hp = getHeap();
    m_arrayCellBounds.clear();
    if (!hp || hp->getCount() <= 0) return;

    int n = hp->getCount();
    int activeSize = hp->getHeapSize();
    float stripH = 104.0f;
    float stripW = m_canvasBounds.size.x - 20.0f;
    float stripX = m_canvasBounds.position.x + 10.0f;
    float stripY = m_canvasBounds.position.y + m_canvasBounds.size.y - stripH - 6.0f;

    sf::FloatRect stripRect(sf::Vector2f(stripX, stripY), sf::Vector2f(stripW, stripH));
    sf::RectangleShape bg(stripRect.size);
    bg.setPosition(stripRect.position);
    bg.setFillColor(sf::Color(13, 15, 16, 236));
    bg.setOutlineThickness(1.0f);
    bg.setOutlineColor(sf::Color(96, 96, 91, 180));
    target.draw(bg);

    float cellGap = 6.0f;
    float cellW = std::clamp((stripW - 24.0f - (n - 1) * cellGap) / static_cast<float>(n), 32.0f, 64.0f);
    float cellH = 38.0f;
    float totalCellsW = n * cellW + (n - 1) * cellGap;
    float startX = stripX + (stripW - totalCellsW) * 0.5f;
    float cellY = stripY + 34.0f;

    // Region labels: Active heap vs Sorted
    if (activeSize > 0)
    {
        sf::Text actLbl(theme.fontMono, "Active heap", 10);
        actLbl.setFillColor(Theme::BorderCyan);
        actLbl.setStyle(sf::Text::Bold);
        actLbl.setPosition(sf::Vector2f(startX, stripY + 10.0f));
        target.draw(actLbl);
    }
    if (activeSize < n)
    {
        float sortedStartX = startX + activeSize * (cellW + cellGap);
        sf::Text sortLbl(theme.fontMono, "Sorted", 10);
        sortLbl.setFillColor(Theme::SuccessEmerald);
        sortLbl.setStyle(sf::Text::Bold);
        sortLbl.setPosition(sf::Vector2f(sortedStartX, stripY + 10.0f));
        target.draw(sortLbl);

        if (activeSize > 0)
        {
            float divX = sortedStartX - cellGap * 0.5f;
            sf::RectangleShape div(sf::Vector2f(2.0f, cellH + 18.0f));
            div.setPosition(sf::Vector2f(divX, cellY - 4.0f));
            div.setFillColor(Theme::SuccessEmerald);
            target.draw(div);
        }
    }

    int hoveredTreeIdx = getNodeHeapIndex(m_hoverNode);

    for (int i = 0; i < n; ++i)
    {
        float cx = startX + i * (cellW + cellGap);
        sf::FloatRect cRect(sf::Vector2f(cx, cellY), sf::Vector2f(cellW, cellH));
        m_arrayCellBounds.push_back(cRect);

        bool isActive = (i < activeSize);
        bool isRoot = (i == 0 && activeSize > 0);
        bool isSel = (i == m_firstSelectedIdx);
        bool isHov = (i == m_hoveredCellIdx || i == hoveredTreeIdx);
        bool isSwap = (m_swapAnimTimer > 0.0f && (i == m_swapIdxA || i == m_swapIdxB));
        bool isInvalid = false;
        if (isActive && i > 0 && hp->getAt(i) > hp->getAt((i - 1) / 2))
        {
            isInvalid = true;
        }

        sf::Color fill = isActive ? sf::Color(18, 28, 46, 230) : sf::Color(12, 34, 28, 220);
        sf::Color outline = isActive ? sf::Color(70, 95, 130, 200) : Theme::SuccessEmerald;
        float thick = 1.0f;

        if (isRoot) { outline = Theme::AccentYellow; thick = 1.5f; }
        if (isInvalid) { outline = Theme::CrimsonAlarm; thick = 2.0f; }
        if (isHov) { outline = Theme::BorderCyan; thick = 2.0f; }
        if (isSel) { outline = Theme::AccentYellow; fill = sf::Color(60, 50, 15, 230); thick = 2.5f; }
        if (isSwap) { outline = Theme::SuccessEmerald; fill = sf::Color(15, 65, 45, 240); thick = 2.5f; }

        sf::RectangleShape cell(cRect.size);
        cell.setPosition(cRect.position);
        cell.setFillColor(fill);
        cell.setOutlineThickness(thick);
        cell.setOutlineColor(outline);
        target.draw(cell);

        sf::Text valTxt(theme.fontMono, std::to_string(hp->getAt(i)), 14);
        valTxt.setFillColor(isActive ? Theme::TextPrimary : Theme::SuccessEmerald);
        valTxt.setStyle(sf::Text::Bold);
        UIText::centerTextInRect(valTxt, cRect);
        target.draw(valTxt);

        // Index label below cell
        sf::Text idxTxt(theme.fontMono, std::to_string(i), 10);
        idxTxt.setFillColor(Theme::TextMuted);
        UIText::centerTextInRect(idxTxt, sf::FloatRect(sf::Vector2f(cx, cellY + cellH + 4.0f), sf::Vector2f(cellW, 14.0f)));
        target.draw(idxTxt);
    }
}

void Act4LevelScreen::onDrawSidePanel(sf::RenderTarget& target, const sf::FloatRect& panelBounds)
{
    const Theme& theme = m_engine.theme;
    float px = panelBounds.position.x;
    float py = panelBounds.position.y;
    float pw = panelBounds.size.x;

    sf::Text hdr(theme.fontMono, "HEAP DETAILS", 10);
    hdr.setFillColor(Theme::BorderCyan);
    hdr.setStyle(sf::Text::Bold);
    hdr.setPosition(sf::Vector2f(px + 4.0f, py + 4.0f));
    target.draw(hdr);

    const MaxHeap* hp = getHeap();
    int count = hp ? hp->getCount() : 0;
    int heapSize = hp ? hp->getHeapSize() : 0;

    std::string info = "Total elements: " + std::to_string(count) + "\nActive heap size: " + std::to_string(heapSize) +
                       "\nClick any two nodes or array cells to swap.";
    UIText::drawWrapped(target, theme.fontUI, info, 11, Theme::TextPrimary, sf::Vector2f(px + 4.0f, py + 24.0f), pw - 8.0f);
}
