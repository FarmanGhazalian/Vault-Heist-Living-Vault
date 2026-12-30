#include "backend/SettingsManager.h"
#include "gui/MainMenuScreen.h"
#include "gui/CampaignScreen.h"
#include "gui/InfoScreen.h"
#include "gui/SettingsScreen.h"
#include "gui/SandboxScreen.h"
#include "gui/EndlessScreen.h"
#include "gui/GameEngine.h"
#include "backend/SaveSystem.h"
#include <cmath>
#include <algorithm>

MainMenuScreen::MainMenuScreen(GameEngine& gameEngine)
	: engine(gameEngine), windowSize(gameEngine.getWindowSize()), animTimer(0.0f)
{
	updateLayout(windowSize.x, windowSize.y);
}

void MainMenuScreen::updateLayout(float w, float h)
{
	windowSize = sf::Vector2f(w, h);

    float bw=std::min(330.f,w*.35f), bh=h*.052f, gap=h*.006f;
    float startX=w*.065f, startY=h*.385f;

	bool hasSave = SaveSystem::hasSaveFile();
	btnContinue    = Button("CONTINUE",     sf::FloatRect(sf::Vector2f(startX, startY + 0.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_PRIMARY);
	btnContinue.enabled = hasSave;
	btnNewGame     = Button("NEW GAME",     sf::FloatRect(sf::Vector2f(startX, startY + 1.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnCampaign    = Button("CAMPAIGN",     sf::FloatRect(sf::Vector2f(startX, startY + 2.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnEndless     = Button("ENDLESS",      sf::FloatRect(sf::Vector2f(startX, startY + 3.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnSandbox     = Button("SANDBOX",      sf::FloatRect(sf::Vector2f(startX, startY + 4.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnLeaderboard = Button("LEADERBOARD",  sf::FloatRect(sf::Vector2f(startX, startY + 5.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnHowToPlay   = Button("HOW TO PLAY",  sf::FloatRect(sf::Vector2f(startX, startY + 6.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnSettings    = Button("SETTINGS",     sf::FloatRect(sf::Vector2f(startX, startY + 7.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_SECONDARY);
	btnQuit        = Button("QUIT HEIST",   sf::FloatRect(sf::Vector2f(startX, startY + 8.0f * (bh + gap)), sf::Vector2f(bw, bh)), BTN_DANGER);

	// Mute toggle button at top right
	btnMute = Button(engine.audio.isMuted() ? "AUDIO: MUTED" : "AUDIO: ON",
	                 sf::FloatRect(sf::Vector2f(w - 150.0f, 20.0f), sf::Vector2f(130.0f, 32.0f)), BTN_BACK);
}

void MainMenuScreen::onResize(unsigned int width, unsigned int height)
{
	updateLayout(static_cast<float>(width), static_cast<float>(height));
}

void MainMenuScreen::handleEvent(const sf::Event& event)
{
	if (event.is<sf::Event::KeyPressed>())
	{
		if (const auto* kp = event.getIf<sf::Event::KeyPressed>())
		{
			if (kp->code == sf::Keyboard::Key::Escape)
			{
				engine.audio.playClick();
				engine.showConfirmModal("CONFIRM ABORT MISSION", "Are you sure you want to abort the heist and exit?",
					[this]() { engine.window.close(); },
					nullptr);
				return;
			}
		}
	}

	btnContinue.handleEvent(event);
	btnNewGame.handleEvent(event);
	btnCampaign.handleEvent(event);
	btnEndless.handleEvent(event);
	btnSandbox.handleEvent(event);
	btnLeaderboard.handleEvent(event);
	btnHowToPlay.handleEvent(event);
	btnSettings.handleEvent(event);
	btnQuit.handleEvent(event);
	btnMute.handleEvent(event);

	if (btnContinue.isClicked())
	{
		btnContinue.resetClick();
		engine.audio.playClick();
		if (SaveSystem::loadFromDisk())
		{
			engine.showToast("Saved game loaded.", TOAST_INFO);
			engine.changeScreen(std::make_unique<CampaignScreen>(engine));
		}
		else
		{
			engine.showToast("Saved game could not be loaded.", TOAST_ERROR);
			btnContinue.enabled = false;
		}
		return;
	}

	if (btnNewGame.isClicked())
	{
		btnNewGame.resetClick();
		engine.audio.playClick();
		engine.showConfirmModal("NEW GAME",
			"Start a new game? Existing saved progress will be reset.",
			[this]() {
				SaveSystem::resetAll();
				engine.changeScreen(std::make_unique<CampaignScreen>(engine));
			},
			nullptr);
		return;
	}

	if (btnMute.isClicked())
	{
		SettingsManager::setAudio(engine.audio.isMuted(),engine.audio);
		btnMute.label = engine.audio.isMuted() ? "AUDIO: MUTED" : "AUDIO: ON";
		btnMute.resetClick();
	}

	if (btnCampaign.isClicked())
	{
		engine.audio.playClick();
		btnCampaign.resetClick();
		engine.changeScreen(std::make_unique<CampaignScreen>(engine));
	}

	if (btnEndless.isClicked())
	{
		engine.audio.playClick();
		btnEndless.resetClick();
		engine.changeScreen(std::make_unique<EndlessScreen>(engine));
	}

	if (btnSandbox.isClicked())
	{
		engine.audio.playClick();
		btnSandbox.resetClick();
		engine.changeScreen(std::make_unique<SandboxScreen>(engine));
	}

	if (btnLeaderboard.isClicked())
	{
		engine.audio.playClick();
		btnLeaderboard.resetClick();
		engine.changeScreen(std::make_unique<InfoScreen>(engine, MODE_LEADERBOARD));
	}

	if (btnHowToPlay.isClicked())
	{
		engine.audio.playClick();
		btnHowToPlay.resetClick();
		engine.changeScreen(std::make_unique<InfoScreen>(engine, MODE_HOW_TO_PLAY));
	}

	if (btnSettings.isClicked())
	{
		engine.audio.playClick();
		btnSettings.resetClick();
		engine.changeScreen(std::make_unique<SettingsScreen>(engine));
	}

	if (btnQuit.isClicked())
	{
		engine.audio.playClick();
		btnQuit.resetClick();
		engine.showConfirmModal("CONFIRM ABORT MISSION", "Are you sure you want to abort the heist and exit?",
			[this]() {
				if (SaveSystem::hasSaveFile()) SaveSystem::save();
				engine.window.close();
			},
			nullptr);
	}
}

void MainMenuScreen::update(float dt)
{
	animTimer += dt;

}

void MainMenuScreen::draw(sf::RenderTarget& target)
{
    auto& theme=engine.theme;
    theme.scene(target,"backgrounds/menu",4,245);
    float h=windowSize.y,x=windowSize.x*.065f;
    auto type=[&](const sf::Font& font,std::string str,float size,float left,float top,sf::Color color){
        sf::Text text(font,str,unsigned(size));
        text.setFillColor(color);
        auto b=text.getLocalBounds();
        text.setPosition({left-b.position.x,top-b.position.y});
        target.draw(text);
    };
    type(theme.fontMono,"B 17   /   BLACKSITE",h*.017f,x,h*.056f,Theme::CrimsonAlarm);
    type(theme.display,"VAULT",h*.145f,x,h*.102f,Theme::TextPrimary);
    type(theme.display,"HEIST",h*.145f,x,h*.231f,Theme::TextPrimary);
    Button* rows[]={&btnContinue,&btnNewGame,&btnCampaign,&btnEndless,&btnSandbox,
                    &btnLeaderboard,&btnHowToPlay,&btnSettings,&btnQuit};
    Button* focus=btnContinue.enabled?&btnContinue:&btnNewGame;
    for(auto b:rows) if(b->hovered) focus=b;
    for(auto b:rows){
        float y=b->bounds.position.y;
        if(b==focus){
            sf::RectangleShape bar(b->bounds.size);
            bar.setPosition({x,y});
            bar.setFillColor(b->pressed?sf::Color(111,16,11):sf::Color(185,32,24));
            target.draw(bar);
        }
        type(theme.fontUI,b->label,h*.024f,x+18,y+h*.017f,
             b->enabled?Theme::TextPrimary:sf::Color(131,130,125));
    }
    type(theme.fontMono,"THE LIVING VAULT    /    OFFLINE",h*.015f,x,h*.949f,Theme::TextMuted);
    btnMute.draw(target,theme);
}
