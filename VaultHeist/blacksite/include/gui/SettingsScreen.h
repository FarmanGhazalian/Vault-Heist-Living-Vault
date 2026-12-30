#pragma once
#include <future>
#include "gui/Screen.h"
#include "gui/UIKit.h"
#include <mutex>
#include <string>

class GameEngine;

class SettingsScreen : public Screen
{
private:
    GameEngine& engine;
    sf::Vector2f windowSize;

    Button btnBack;
    Button btnAudioToggle;
    Button btnResetProgress;
    Button btnTestSuite;
    Button btnBenchmark;
    Button lower,raise;

    // Speed slider (0.5x to 2.0x)
    sf::FloatRect m_sliderTrack;
    bool m_draggingSlider = false;

    // Layout geometry
    sf::FloatRect m_columnBounds;
    float m_rowHeight = 52.0f;
    float m_rowStartY = 0.0f;

    std::future<bool> benchmark;
    bool m_benchmarkRunning = false;
    bool m_testsRunning = false;
    std::mutex m_statusMutex;
    std::string m_testingStatus = "Ready. Run tests or benchmarks to generate reports.";

    void updateLayout(float w, float h);
    void setSliderFromMouseX(float mouseX);
    void setStatus(const std::string& s);
    std::string getStatus();

public:
    SettingsScreen(GameEngine& gameEngine);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;
    void onResize(unsigned int width, unsigned int height) override;
};
