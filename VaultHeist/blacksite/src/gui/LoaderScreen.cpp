#include "gui/LoaderScreen.h"
#include "gui/MainMenuScreen.h"
#include "gui/PlayerNameScreen.h"
#include "gui/GameEngine.h"
#include "gui/UIKit.h"
#include <cmath>

LoaderScreen::LoaderScreen(GameEngine& gameEngine)
	: engine(gameEngine), windowSize(gameEngine.getWindowSize()),
	  elapsed(0.0f), totalDuration(2.6f), vaultAngle(0.0f), finished(false),
	  fullSubtitle("The Living Vault"), visibleSubtitle("")
{
	updateLayout(windowSize.x, windowSize.y);
}

void LoaderScreen::updateLayout(float w, float h)
{
	windowSize = sf::Vector2f(w, h);
}

void LoaderScreen::onResize(unsigned int width, unsigned int height)
{
	updateLayout(static_cast<float>(width), static_cast<float>(height));
}

void LoaderScreen::proceedToMenu()
{
	if (!finished)
	{
		finished = true;
		engine.changeScreen(std::make_unique<PlayerNameScreen>(engine));
	}
}

void LoaderScreen::handleEvent(const sf::Event& event)
{
	// Any key or click skips the loader
	if (event.is<sf::Event::KeyPressed>() || event.is<sf::Event::MouseButtonPressed>())
	{
		proceedToMenu();
	}
}

void LoaderScreen::update(float dt)
{
	elapsed += dt;
	vaultAngle += dt * 140.0f; // rotate vault bolts

	// Subtitle typewriter effect: reveals letters progressively
	float subProgress = (elapsed - 0.4f) / 1.2f;
	if (subProgress < 0.0f) subProgress = 0.0f;
	if (subProgress > 1.0f) subProgress = 1.0f;

	size_t charCount = static_cast<size_t>(subProgress * static_cast<float>(fullSubtitle.length()));
	if (charCount > fullSubtitle.length()) charCount = fullSubtitle.length();
	visibleSubtitle = fullSubtitle.substr(0, charCount);

	if (elapsed >= totalDuration)
	{
		proceedToMenu();
	}
}

void LoaderScreen::draw(sf::RenderTarget& target)
{
    engine.theme.scene(target,"backgrounds/loading",20,222);
    float w=windowSize.x,h=windowSize.y;
    sf::Text title(engine.theme.display,"VAULT HEIST",unsigned(h*.097f));
    title.setPosition({w*.07f,h*.63f});
    target.draw(title);
    float progress=std::min(1.f,elapsed/totalDuration);
    sf::RectangleShape bar({w*.38f,4});
    bar.setPosition({w*.07f,h*.80f});
    bar.setFillColor(Theme::BorderMuted);
    target.draw(bar);
    bar.setSize({w*.38f*progress,4});
    bar.setFillColor(Theme::CrimsonAlarm);
    target.draw(bar);
    sf::Text info(engine.theme.fontMono,"CONNECTING   "+std::to_string(int(progress*100))+"%    /    PRESS ANY KEY",14);
    info.setPosition({w*.07f,h*.83f});
    target.draw(info);
}
