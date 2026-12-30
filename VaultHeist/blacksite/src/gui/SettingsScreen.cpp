#include "gui/SettingsScreen.h"
#include "gui/MainMenuScreen.h"
#include "gui/GameEngine.h"
#include "backend/SettingsManager.h"
#include "gui/AnimationController.h"
#include "backend/Benchmark.h"
#include "backend/TestSuite.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <thread>

SettingsScreen::SettingsScreen(GameEngine& gameEngine)
    : engine(gameEngine)
    , windowSize(gameEngine.getWindowSize())
    , btnBack("< BACK", sf::FloatRect(sf::Vector2f(16.0f, 11.0f), sf::Vector2f(90.0f, 32.0f)), BTN_BACK)
    , btnAudioToggle("ON", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(220.0f, 40.0f)), BTN_PRIMARY)
    , btnResetProgress("RESET PROGRESS", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(220.0f, 40.0f)), BTN_DANGER)
    , btnTestSuite("RUN TESTS", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(220.0f, 40.0f)), BTN_SECONDARY)
    , btnBenchmark("RUN BENCHMARKS", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(220.0f, 40.0f)), BTN_SECONDARY)
{
    bool muted = engine.audio.isMuted();
    btnAudioToggle.label = muted ? "MUTED" : "ON";
    btnAudioToggle.style = muted ? BTN_SECONDARY : BTN_PRIMARY;
    updateLayout(windowSize.x, windowSize.y);
}

void SettingsScreen::setStatus(const std::string& s)
{
    std::lock_guard<std::mutex> lk(m_statusMutex);
    m_testingStatus = s;
}

std::string SettingsScreen::getStatus()
{
    std::lock_guard<std::mutex> lk(m_statusMutex);
    return m_testingStatus;
}

void SettingsScreen::setSliderFromMouseX(float mouseX)
{
    float t = (mouseX - m_sliderTrack.position.x) / std::max(1.0f, m_sliderTrack.size.x);
    t = std::clamp(t, 0.0f, 1.0f);
    float rawSpeed = 0.5f + t * 1.5f; // 0.5x to 2.0x
    float snapped = std::round(rawSpeed * 10.0f) / 10.0f;
    SettingsManager::setSpeed(snapped);
}

void SettingsScreen::updateLayout(float w, float h)
{
    windowSize = sf::Vector2f(w, h);
    btnBack.bounds = sf::FloatRect(sf::Vector2f(16.0f, 11.0f), sf::Vector2f(90.0f, 32.0f));

    float colW = std::min(760.0f, w - 48.0f);
    float colX = std::round((w - colW) * 0.5f);
    float headerH = 55.0f;
    float colY = headerH + 36.0f;
    m_rowHeight = 52.0f;
    m_rowStartY = colY + 24.0f;

    // 4 rows (AUDIO, ANIMATION, PROGRESS, TESTING) + testing second row / status area
    float colH = std::max(340.0f, 24.0f + m_rowHeight * 4.0f + 92.0f);
    m_columnBounds = sf::FloatRect(sf::Vector2f(colX, colY), sf::Vector2f(colW, colH));

    lower=Button("-",{{colX,colY+colH+10},{48,40}});
    raise=Button("+",{{colX+235,colY+colH+10},{48,40}});
    float ctrlW = 220.0f;
    float ctrlH = 40.0f;
    float rightEdge = colX + colW - 24.0f;
    float ctrlX = rightEdge - ctrlW;

    // Row 0: AUDIO
    float r0Y = m_rowStartY + (m_rowHeight - ctrlH) * 0.5f;
    btnAudioToggle.bounds = sf::FloatRect(sf::Vector2f(ctrlX, r0Y), sf::Vector2f(ctrlW, ctrlH));

    // Row 1: ANIMATION (slider width = 220 - 48 value readout = 172, or 220px slider with value on right)
    float r1MidY = m_rowStartY + m_rowHeight * 1.0f + m_rowHeight * 0.5f;
    float sliderW = 168.0f;
    m_sliderTrack = sf::FloatRect(sf::Vector2f(rightEdge - sliderW - 52.0f, r1MidY - 4.0f), sf::Vector2f(sliderW, 8.0f));

    // Row 2: PROGRESS
    float r2Y = m_rowStartY + m_rowHeight * 2.0f + (m_rowHeight - ctrlH) * 0.5f;
    btnResetProgress.bounds = sf::FloatRect(sf::Vector2f(ctrlX, r2Y), sf::Vector2f(ctrlW, ctrlH));

    // Row 3: TESTING (two equal 220x40 buttons side-by-side right-aligned, or wrapped if column narrow)
    float r3Y = m_rowStartY + m_rowHeight * 3.0f + (m_rowHeight - ctrlH) * 0.5f;
    float gap = 12.0f;
    btnBenchmark.bounds = sf::FloatRect(sf::Vector2f(rightEdge - ctrlW, r3Y), sf::Vector2f(ctrlW, ctrlH));
    btnTestSuite.bounds = sf::FloatRect(sf::Vector2f(rightEdge - ctrlW * 2.0f - gap, r3Y), sf::Vector2f(ctrlW, ctrlH));
}

void SettingsScreen::onResize(unsigned int width, unsigned int height)
{
    updateLayout(static_cast<float>(width), static_cast<float>(height));
}

void SettingsScreen::handleEvent(const sf::Event& event)
{
    lower.handleEvent(event);
    raise.handleEvent(event);
    if (lower.isClicked()||raise.isClicked()){
        engine.audio.setVolume(engine.audio.getVolume()+(raise.isClicked()?5:-5));
        lower.resetClick(); raise.resetClick(); engine.audio.playClick(); return;
    }
    btnBack.handleEvent(event);
    btnAudioToggle.handleEvent(event);
    btnResetProgress.handleEvent(event);
    btnTestSuite.handleEvent(event);
    btnBenchmark.handleEvent(event);

    if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mb->button == sf::Mouse::Button::Left)
        {
            sf::FloatRect hitTrack(
                sf::Vector2f(m_sliderTrack.position.x - 10.0f, m_sliderTrack.position.y - 14.0f),
                sf::Vector2f(m_sliderTrack.size.x + 20.0f, m_sliderTrack.size.y + 28.0f));
            sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
            if (hitTrack.contains(mpos))
            {
                m_draggingSlider = true;
                setSliderFromMouseX(mpos.x);
                engine.audio.playClick();
                return;
            }
        }
    }
    else if (const auto* mm = event.getIf<sf::Event::MouseMoved>())
    {
        if (m_draggingSlider)
        {
            setSliderFromMouseX(static_cast<float>(mm->position.x));
            return;
        }
    }
    else if (const auto* mr = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (mr->button == sf::Mouse::Button::Left && m_draggingSlider)
        {
            m_draggingSlider = false;
            return;
        }
    }

    if (btnBack.isClicked())
    {
        btnBack.resetClick();
        engine.audio.playClick();
        engine.changeScreen(std::make_unique<MainMenuScreen>(engine));
        return;
    }

    if (btnAudioToggle.isClicked())
    {
        btnAudioToggle.resetClick();
        bool newAudio = engine.audio.isMuted();
        SettingsManager::setAudio(newAudio, engine.audio);
        bool muted = engine.audio.isMuted();
        btnAudioToggle.label = muted ? "MUTED" : "ON";
        btnAudioToggle.style = muted ? BTN_SECONDARY : BTN_PRIMARY;
        if (!muted) engine.audio.playClick();
        return;
    }

    if (btnResetProgress.isClicked())
    {
        btnResetProgress.resetClick();
        engine.audio.playClick();
        engine.showConfirmModal("RESET PROGRESS",
            "Are you sure you want to reset all campaign progress?\nOnly Room 1.1 will remain unlocked.",
            [this]() {
                SettingsManager::resetProgress();
                engine.showToast("Campaign progress reset.", TOAST_INFO);
            },
            nullptr);
        return;
    }

    if (btnTestSuite.isClicked() && !m_testsRunning)
    {
        btnTestSuite.resetClick();
        engine.audio.playClick();
        m_testsRunning = true;
        btnTestSuite.enabled = false;
        btnTestSuite.label = "RUNNING...";
        setStatus("Running unit test suite...");

        {
            int p = 0, f = 0;
            TestSuite::runAll("test_report.txt", &p, &f);
            m_testsRunning = false;
            btnTestSuite.enabled = true;
            btnTestSuite.label = "RUN TESTS";
            std::string msg = "Tests complete (" + std::to_string(p) + "/" + std::to_string(p + f) + " passed), saved to test_report.txt";
            setStatus(msg);
            engine.showToast(msg, f == 0 ? TOAST_CORRECT : TOAST_ERROR);
        }
        return;
    }

    if (btnBenchmark.isClicked() && !m_benchmarkRunning)
    {
        btnBenchmark.resetClick();
        engine.audio.playClick();
        m_benchmarkRunning = true;
        btnBenchmark.enabled = false;
        btnBenchmark.label = "RUNNING...";
        setStatus("Running performance benchmarks...");

        benchmark=std::async(std::launch::async,[]{return Benchmark::runAll("benchmark_results.csv");});
        return;
    }

    if (const auto* kp = event.getIf<sf::Event::KeyPressed>())
    {
        if (kp->code == sf::Keyboard::Key::Escape)
        {
            engine.audio.playClick();
            engine.changeScreen(std::make_unique<MainMenuScreen>(engine));
            return;
        }
    }
}

void SettingsScreen::update(float dt)
{
    (void)dt;
    if (benchmark.valid() && benchmark.wait_for(std::chrono::milliseconds(0))==std::future_status::ready) {
        bool ok=benchmark.get();
        m_benchmarkRunning=false;
        btnBenchmark.enabled=true;
        btnBenchmark.label="RUN BENCHMARKS";
        setStatus(ok?"Benchmark complete, saved to benchmark_results.csv":"Benchmark failed");
    }
}

void SettingsScreen::draw(sf::RenderTarget& target)
{
    engine.theme.scene(target,"environments/settings",70);
    const Theme& theme = engine.theme;
    float w = windowSize.x;

    // Top Header Bar (consistent with level screens)
    sf::RectangleShape hudBar(sf::Vector2f(w, 55.0f));
    hudBar.setFillColor(sf::Color(13, 15, 16, 240));
    hudBar.setOutlineThickness(1.0f);
    hudBar.setOutlineColor(sf::Color(96, 96, 91, 160));
    target.draw(hudBar);

    btnBack.draw(target, theme);

    sf::Text title(theme.fontUI, "SYSTEM SETTINGS", 20);
    title.setFillColor(Theme::TextPrimary);
    title.setStyle(sf::Text::Bold);
    UIText::centerTextInRect(title, sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(w, 55.0f)));
    target.draw(title);

    // Centered Settings Column Card
    sf::RectangleShape colBg(m_columnBounds.size);
    colBg.setPosition(m_columnBounds.position);
    colBg.setFillColor(sf::Color(13, 15, 16, 232));
    colBg.setOutlineThickness(1.0f);
    colBg.setOutlineColor(sf::Color(96, 96, 91, 160));
    target.draw(colBg);

    sf::RectangleShape accent(sf::Vector2f(3.0f, m_columnBounds.size.y));
    accent.setPosition(m_columnBounds.position);
    accent.setFillColor(Theme::BorderCyan);
    target.draw(accent);

    float colX = m_columnBounds.position.x;
    float colW = m_columnBounds.size.x;
    float labelX = colX + 24.0f;

    auto drawRowHeader = [&](int idx, const std::string& secTag, const std::string& labelStr) {
        float ry = m_rowStartY + idx * m_rowHeight;
        sf::Text sec(theme.fontMono, secTag, 10);
        sec.setFillColor(Theme::BorderCyan);
        sec.setStyle(sf::Text::Bold);
        sec.setPosition(sf::Vector2f(labelX, ry + 8.0f));
        target.draw(sec);

        sf::Text lbl(theme.fontUI, labelStr, 15);
        lbl.setFillColor(Theme::TextPrimary);
        lbl.setPosition(sf::Vector2f(labelX, ry + 22.0f));
        target.draw(lbl);

        // Thin divider line below row
        sf::RectangleShape div(sf::Vector2f(colW - 48.0f, 1.0f));
        div.setPosition(sf::Vector2f(labelX, ry + m_rowHeight));
        div.setFillColor(sf::Color(96, 96, 91, 120));
        target.draw(div);
    };

    drawRowHeader(0, "AUDIO",     "Music and effects");
    drawRowHeader(1, "ANIMATION", "Global Animation Speed");
    drawRowHeader(2, "PROGRESS",  "Reset Campaign Save Data");
    drawRowHeader(3, "TESTING",   "Tests and benchmarks");

    // Draw Audio toggle button
    btnAudioToggle.draw(target, theme);

    // Draw Speed Slider + value readout on right
    float speed = AnimationController::getSpeed();
    float t = std::clamp((speed - 0.5f) / 1.5f, 0.0f, 1.0f);

    sf::RectangleShape trackBg(m_sliderTrack.size);
    trackBg.setPosition(m_sliderTrack.position);
    trackBg.setFillColor(sf::Color(36, 38, 39, 230));
    trackBg.setOutlineThickness(1.0f);
    trackBg.setOutlineColor(Theme::BorderMuted);
    target.draw(trackBg);

    sf::RectangleShape trackFill(sf::Vector2f(m_sliderTrack.size.x * t, m_sliderTrack.size.y));
    trackFill.setPosition(m_sliderTrack.position);
    trackFill.setFillColor(Theme::BorderCyan);
    target.draw(trackFill);

    sf::CircleShape knob(8.0f);
    knob.setOrigin(sf::Vector2f(8.0f, 8.0f));
    knob.setPosition(sf::Vector2f(m_sliderTrack.position.x + m_sliderTrack.size.x * t, m_sliderTrack.position.y + m_sliderTrack.size.y * 0.5f));
    knob.setFillColor(Theme::TextPrimary);
    knob.setOutlineThickness(2.0f);
    knob.setOutlineColor(Theme::BorderCyan);
    target.draw(knob);

    std::ostringstream spdStream;
    spdStream << std::fixed << std::setprecision(1) << speed << "x";
    sf::Text spdVal(theme.fontMono, spdStream.str(), 14);
    spdVal.setFillColor(Theme::BorderCyan);
    spdVal.setStyle(sf::Text::Bold);
    sf::FloatRect svb = spdVal.getLocalBounds();
    spdVal.setPosition(sf::Vector2f(std::round(colX + colW - 24.0f - svb.size.x - svb.position.x),
                                    m_rowStartY + m_rowHeight * 1.0f + 16.0f));
    target.draw(spdVal);

    // Draw Reset and Testing buttons
    btnResetProgress.draw(target, theme);
    btnTestSuite.draw(target, theme);
    btnBenchmark.draw(target, theme);

    lower.draw(target,theme); raise.draw(target,theme);
    sf::Text volume(theme.fontMono,"VOLUME   "+std::to_string(engine.audio.getVolume())+"%",16);
    volume.setPosition(lower.bounds.position+sf::Vector2f(74,9));
    target.draw(volume);
    // Status message wrapped inside column below TESTING row
    std::string statusStr = getStatus();
    float statusY = m_rowStartY + m_rowHeight * 4.0f + 12.0f;
    sf::FloatRect statusRect(sf::Vector2f(colX + 24.0f, statusY), sf::Vector2f(colW - 48.0f, 64.0f));
    UIText::drawWrappedInRect(target, theme.fontMono, statusStr, 12, Theme::TextMuted, statusRect, 4.0f, UIText::ALIGN_LEFT);
}
