#include "gui/UIKit.h"
#include <cmath>
#include <sstream>
#include <algorithm>

namespace UIText
{
	std::string ordinal(int n)
	{
		int absN = std::abs(n);
		int mod100 = absN % 100;
		if (mod100 >= 11 && mod100 <= 13)
			return std::to_string(n) + "th";
		switch (absN % 10)
		{
			case 1: return std::to_string(n) + "st";
			case 2: return std::to_string(n) + "nd";
			case 3: return std::to_string(n) + "rd";
			default: return std::to_string(n) + "th";
		}
	}

	void centerTextInRect(sf::Text& text, const sf::FloatRect& rect)
	{
		sf::FloatRect tb = text.getLocalBounds();
		text.setOrigin(sf::Vector2f(tb.position.x + tb.size.x * 0.5f,
		                            tb.position.y + tb.size.y * 0.5f));
		text.setPosition(sf::Vector2f(std::round(rect.position.x + rect.size.x * 0.5f),
		                              std::round(rect.position.y + rect.size.y * 0.5f)));
	}

	std::vector<std::string> wrapText(const sf::Font& font, const std::string& text,
	                                  unsigned int charSize, float maxWidth)
	{
		std::vector<std::string> lines;
		if (text.empty() || maxWidth <= 10.0f)
		{
			lines.push_back(text);
			return lines;
		}

		std::stringstream ss(text);
		std::string rawLine;
		while (std::getline(ss, rawLine, '\n'))
		{
			if (rawLine.empty())
			{
				lines.push_back("");
				continue;
			}

			std::stringstream words(rawLine);
			std::string word;
			std::string currentLine = "";

			sf::Text measurer(font, "", charSize);

			while (words >> word)
			{
				std::string testLine = currentLine.empty() ? word : (currentLine + " " + word);
				measurer.setString(testLine);
				if (measurer.getLocalBounds().size.x <= maxWidth)
				{
					currentLine = testLine;
				}
				else
				{
					if (!currentLine.empty())
					{
						lines.push_back(currentLine);
						currentLine = "";
					}

					// Check if single word exceeds maxWidth
					measurer.setString(word);
					if (measurer.getLocalBounds().size.x > maxWidth)
					{
						std::string partial = "";
						for (char c : word)
						{
							measurer.setString(partial + c);
							if (measurer.getLocalBounds().size.x > maxWidth)
							{
								if (!partial.empty()) lines.push_back(partial);
								partial = std::string(1, c);
							}
							else
							{
								partial += c;
							}
						}
						currentLine = partial;
					}
					else
					{
						currentLine = word;
					}
				}
			}
			if (!currentLine.empty())
			{
				lines.push_back(currentLine);
			}
		}
		if (lines.empty()) lines.push_back("");
		return lines;
	}

	float drawWrapped(sf::RenderTarget& target, const sf::Font& font,
	                  const std::string& text, unsigned int charSize,
	                  sf::Color color, sf::Vector2f topLeft, float maxWidth)
	{
		auto lines = wrapText(font, text, charSize, maxWidth);
		float lineHeight = static_cast<float>(charSize) * 1.35f;
		float y = topLeft.y;
		for (const auto& line : lines)
		{
			if (!line.empty())
			{
				sf::Text t(font, line, charSize);
				t.setFillColor(color);
				t.setPosition(sf::Vector2f(topLeft.x, y));
				target.draw(t);
			}
			y += lineHeight;
		}
		return y - topLeft.y;
	}

	float drawWrappedInRect(sf::RenderTarget& target, const sf::Font& font,
	                        const std::string& text, unsigned int charSize,
	                        sf::Color color, const sf::FloatRect& rect,
	                        float padding, int align)
	{
		float usableW = std::max(10.0f, rect.size.x - padding * 2.0f);
		auto lines = wrapText(font, text, charSize, usableW);
		float lineHeight = static_cast<float>(charSize) * 1.35f;
		float y = rect.position.y + padding;
		float maxY = rect.position.y + rect.size.y - padding;

		for (const auto& line : lines)
		{
			if (y + static_cast<float>(charSize) > maxY + 2.0f)
				break;
			if (!line.empty())
			{
				sf::Text t(font, line, charSize);
				t.setFillColor(color);
				sf::FloatRect lb = t.getLocalBounds();
				float x = rect.position.x + padding - lb.position.x;
				if (align == ALIGN_CENTER)
				{
					x = rect.position.x + (rect.size.x - lb.size.x) * 0.5f - lb.position.x;
				}
				else if (align == ALIGN_RIGHT)
				{
					x = rect.position.x + rect.size.x - padding - lb.size.x - lb.position.x;
				}
				t.setPosition(sf::Vector2f(std::round(x), std::round(y)));
				target.draw(t);
			}
			y += lineHeight;
		}
		return y - (rect.position.y + padding);
	}
}

Button::Button()
	: bounds(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(100.0f, 40.0f)),
	  label("BUTTON"), style(BTN_PRIMARY), hovered(false), pressed(false), clicked(false), enabled(true)
{
}

Button::Button(const std::string& text, const sf::FloatRect& rect, int btnStyle)
	: bounds(rect), label(text), style(btnStyle), hovered(false), pressed(false), clicked(false), enabled(true)
{
}

void Button::handleEvent(const sf::Event& event)
{
	if (!enabled)
	{
		hovered = false;
		pressed = false;
		clicked = false;
		return;
	}

	if (const auto* mm = event.getIf<sf::Event::MouseMoved>())
	{
		sf::Vector2f mpos(static_cast<float>(mm->position.x), static_cast<float>(mm->position.y));
		hovered = bounds.contains(mpos);
	}
	else if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mb->button == sf::Mouse::Button::Left)
		{
			sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
			if (bounds.contains(mpos))
			{
				pressed = true;
			}
		}
	}
	else if (const auto* mr = event.getIf<sf::Event::MouseButtonReleased>())
	{
		if (mr->button == sf::Mouse::Button::Left)
		{
			sf::Vector2f mpos(static_cast<float>(mr->position.x), static_cast<float>(mr->position.y));
			if (pressed && bounds.contains(mpos))
			{
				clicked = true;
			}
			pressed = false;
		}
	}
}

void Button::draw(sf::RenderTarget& target, const Theme& theme) const
{
    const bool hot=enabled && (hovered || style==BTN_PRIMARY);
    sf::Color fillColor=hot?sf::Color(174,32,22,238):sf::Color(13,15,15,210);
    if(pressed) fillColor=sf::Color(110,21,16);
    auto borderColor=hot||style==BTN_DANGER?Theme::CrimsonAlarm:Theme::BorderMuted;
    auto textColor=!enabled?Theme::TextMuted:style==BTN_DANGER?Theme::CrimsonAlarm:Theme::TextPrimary;
    sf::RectangleShape rect(bounds.size);
	rect.setPosition(bounds.position);
	rect.setFillColor(fillColor);
	rect.setOutlineColor(borderColor);
	rect.setOutlineThickness(hovered ? 1.5f : 1.0f);
	target.draw(rect);

	// Label text: shrink font slightly if label is wider than button interior, then center via SFML 3 origin
	unsigned int fontSize = (style == BTN_BACK) ? 14 : 15;
	sf::Text txt(theme.fontUI, label, fontSize);
	float maxLabelW = std::max(10.0f, bounds.size.x - 16.0f);
	while (fontSize > 10 && txt.getLocalBounds().size.x > maxLabelW)
	{
		fontSize--;
		txt.setCharacterSize(fontSize);
	}
	txt.setFillColor(hovered ? sf::Color::White : textColor);
	UIText::centerTextInRect(txt, bounds);
	target.draw(txt);
}

Panel::Panel()
	: bounds(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(200.0f, 150.0f)),
	  title(""), borderColor(Theme::BorderCyan), borderWidth(1.0f)
{
}

Panel::Panel(const sf::FloatRect& rect, const std::string& panelTitle, const sf::Color& bColor, float bWidth)
	: bounds(rect), title(panelTitle), borderColor(bColor), borderWidth(bWidth)
{
}

void Panel::draw(sf::RenderTarget& target, const Theme& theme) const
{
	theme.drawPanel(target, bounds, borderColor, borderWidth);

	if (!title.empty())
	{
		sf::Text tText(theme.fontUI, title, 16);
		tText.setFillColor(Theme::BorderCyan);
		tText.setPosition(sf::Vector2f(bounds.position.x + 16.0f, bounds.position.y + 12.0f));
		target.draw(tText);

		// Divider line under title
		sf::VertexArray divider(sf::PrimitiveType::Lines, 2);
		divider[0].position = sf::Vector2f(bounds.position.x + 16.0f, bounds.position.y + 36.0f);
		divider[0].color = sf::Color(226, 218, 200, 60);
		divider[1].position = sf::Vector2f(bounds.position.x + bounds.size.x - 16.0f, bounds.position.y + 36.0f);
		divider[1].color = sf::Color(226, 218, 200, 60);
		target.draw(divider);
	}
}

namespace Tween
{
	float lerp(float a, float b, float t)
	{
		return a + (b - a) * t;
	}

	float easeOutQuad(float t)
	{
		if (t < 0.0f) return 0.0f;
		if (t > 1.0f) return 1.0f;
		return t * (2.0f - t);
	}

	float easeInOutQuad(float t)
	{
		if (t < 0.0f) return 0.0f;
		if (t > 1.0f) return 1.0f;
		return (t < 0.5f) ? (2.0f * t * t) : (-1.0f + (4.0f - 2.0f * t) * t);
	}

	float pulse(float time, float speed)
	{
		return 0.5f * (1.0f + std::sin(time * speed));
	}

	sf::Vector2f shake(float time, float intensity)
	{
		float ox = std::sin(time * 35.0f) * intensity;
		float oy = std::cos(time * 28.0f) * intensity;
		return sf::Vector2f(ox, oy);
	}
}

// ToastManager Implementation
ToastManager::ToastManager()
{
}

void ToastManager::addToast(const std::string& message, int type)
{
	// Deduplicate: skip if the most recent toast has the same message and was just added
	if (!toasts.empty())
	{
		const Toast& last = toasts.back();
		float elapsed = last.totalTime - last.timeRemaining;
		if (last.message == message && last.type == type && elapsed < 0.15f)
		{
			return; // duplicate within same frame / rapid double-fire
		}
	}

	Toast t;
	t.message = message;
	t.type = type;
	t.totalTime = ToastDuration;
	t.timeRemaining = ToastDuration;
	t.animProgress = 0.0f;

	if (toasts.size() >= 3)
	{
		toasts.erase(toasts.begin());
	}
	toasts.push_back(t);
}

void ToastManager::update(float dt)
{
	for (auto it = toasts.begin(); it != toasts.end(); )
	{
		it->timeRemaining -= dt;

		// Slide down (first 0.25s) or slide up (last 0.25s)
		if (it->timeRemaining > it->totalTime - 0.25f)
		{
			it->animProgress = (it->totalTime - it->timeRemaining) / 0.25f;
		}
		else if (it->timeRemaining < 0.25f)
		{
			it->animProgress = it->timeRemaining / 0.25f;
		}
		else
		{
			it->animProgress = 1.0f;
		}

		if (it->timeRemaining <= 0.0f)
		{
			it = toasts.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void ToastManager::handleEvent(const sf::Event& event, float windowWidth)
{
	if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mb->button == sf::Mouse::Button::Left)
		{
			sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
			float tw = std::min(ToastWidth, windowWidth * 0.9f);
			float startX = (windowWidth - tw) * 0.5f;

			float curY = 16.0f;
			for (size_t i = 0; i < toasts.size(); i++)
			{
				float th = ToastHeight;
				sf::FloatRect rect(sf::Vector2f(startX, curY), sf::Vector2f(tw, th + 20.0f));
				if (rect.contains(mpos))
				{
					toasts.erase(toasts.begin() + i);
					break;
				}
				curY += th + 10.0f;
			}
		}
	}
}

void ToastManager::draw(sf::RenderTarget& target, const Theme& theme, float windowWidth) const
{
	float tw = std::min(ToastWidth, windowWidth * 0.9f);
	float startX = (windowWidth - tw) * 0.5f;
	float curStackY = 16.0f;

	for (size_t i = 0; i < toasts.size(); i++)
	{
		const auto& t = toasts[i];
		sf::Color accentColor = Theme::BorderCyan;
		std::string tag = "INFO: ";
		if (t.type == TOAST_HINT)
		{
			accentColor = Theme::AccentYellow;
			tag = "HINT: ";
		}
		else if (t.type == TOAST_CORRECT)
		{
			accentColor = Theme::SuccessEmerald;
			tag = "OK: ";
		}
		else if (t.type == TOAST_ERROR)
		{
			accentColor = Theme::CrimsonAlarm;
			tag = "ALERT: ";
		}

		std::string fullText = tag + t.message;
		float maxTextW = tw - 28.0f;
		auto wrapped = UIText::wrapText(theme.fontUI, fullText, 13, maxTextW);
		float textH = static_cast<float>(wrapped.size()) * 18.0f;
		float cardH = std::max(ToastHeight, textH + 20.0f);

		float targetY = curStackY;
		curStackY += cardH + 8.0f;

		float curY = targetY - (1.0f - Tween::easeOutQuad(t.animProgress)) * 50.0f;
		sf::FloatRect bounds(sf::Vector2f(startX, curY), sf::Vector2f(tw, cardH));

		// Dark glass card
		sf::RectangleShape card(bounds.size);
		card.setPosition(bounds.position);
		card.setFillColor(sf::Color(13, 15, 16, 240));
		card.setOutlineColor(sf::Color(accentColor.r, accentColor.g, accentColor.b, 160));
		card.setOutlineThickness(1.0f);
		target.draw(card);

		// Left accent bar (4px)
		sf::RectangleShape bar(sf::Vector2f(4.0f, bounds.size.y));
		bar.setPosition(bounds.position);
		bar.setFillColor(accentColor);
		target.draw(bar);

		// Wrapped text rendering
		float ty = bounds.position.y + 10.0f;
		for (const auto& line : wrapped)
		{
			sf::Text txt(theme.fontUI, line, 13);
			txt.setFillColor(Theme::TextPrimary);
			txt.setPosition(sf::Vector2f(bounds.position.x + 14.0f, ty));
			target.draw(txt);
			ty += 18.0f;
		}

		// Remaining time thin bar at bottom
		float timerW = bounds.size.x * (t.timeRemaining / t.totalTime);
		if (timerW > 0.0f)
		{
			sf::RectangleShape timeLine(sf::Vector2f(timerW, 2.0f));
			timeLine.setPosition(sf::Vector2f(bounds.position.x, bounds.position.y + bounds.size.y - 2.0f));
			timeLine.setFillColor(accentColor);
			target.draw(timeLine);
		}
	}
}

// ModalPopup Implementation
ModalPopup::ModalPopup()
	: active(false), type(MODAL_INFO)
{
	btnConfirm = Button("OK", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(120.0f, 38.0f)), BTN_PRIMARY);
	btnCancel  = Button("CANCEL", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(120.0f, 38.0f)), BTN_SECONDARY);
}

void ModalPopup::showInfo(const std::string& modalTitle, const std::string& modalMsg, std::function<void()> onOk)
{
	active = true;
	type = MODAL_INFO;
	title = modalTitle;
	message = modalMsg;
	onConfirm = onOk;
	onCancel = nullptr;
	btnConfirm.label = "DISMISS";
}

void ModalPopup::showConfirm(const std::string& modalTitle, const std::string& modalMsg, std::function<void()> onYes, std::function<void()> onNo)
{
	active = true;
	type = MODAL_CONFIRM;
	title = modalTitle;
	message = modalMsg;
	onConfirm = onYes;
	onCancel = onNo;
	btnConfirm.label = "CONFIRM";
	btnCancel.label = "CANCEL";
}

void ModalPopup::close()
{
	active = false;
	if (onCancel)
	{
		onCancel();
	}
}

void ModalPopup::handleEvent(const sf::Event& event)
{
	if (!active) return;

	if (event.is<sf::Event::KeyPressed>())
	{
		if (const auto* kp = event.getIf<sf::Event::KeyPressed>())
		{
			if (kp->code == sf::Keyboard::Key::Escape)
			{
				close();
				return;
			}
		}
	}

	if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mb->button == sf::Mouse::Button::Left)
		{
			sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
			if (btnConfirm.bounds.contains(mpos))
			{
				active = false;
				auto cb = onConfirm;
				if (cb) cb();
				return;
			}
			if (type == MODAL_CONFIRM && btnCancel.bounds.contains(mpos))
			{
				close();
				return;
			}
		}
	}

	btnConfirm.handleEvent(event);
	if (type == MODAL_CONFIRM)
	{
		btnCancel.handleEvent(event);
	}

	if (btnConfirm.isClicked())
	{
		btnConfirm.resetClick();
		active = false;
		if (onConfirm)
		{
			onConfirm();
		}
	}
	else if (type == MODAL_CONFIRM && btnCancel.isClicked())
	{
		btnCancel.resetClick();
		close();
	}
}

void ModalPopup::update(float dt)
{
	(void)dt;
}

void ModalPopup::draw(sf::RenderTarget& target, const Theme& theme, const sf::Vector2f& windowSize)
{
	if (!active) return;

	// Dimmed dark background overlay
    theme.scene(target,title=="RESET PROGRESS"?"ui/reset":title=="NEW GAME"?"ui/mission":
        title=="LOAD PROGRESS"?"ui/save":title=="RESUME LEVEL"?"ui/resume":"ui/exit",32);
	sf::RectangleShape overlay(windowSize);
	overlay.setFillColor(sf::Color(7, 8, 8, 56));
	target.draw(overlay);

	// Wrap message and compute required modal height dynamically
	float mw = std::min(480.0f, windowSize.x * 0.85f);
	float textPadding = 24.0f;
	float maxTextW = mw - (textPadding * 2.0f);
	auto wrappedLines = UIText::wrapText(theme.fontUI, message, 15, maxTextW);
	float textLineHeight = 22.0f;
	float totalTextH = static_cast<float>(wrappedLines.size()) * textLineHeight;

	float headerH = 55.0f;
	float buttonAreaH = 65.0f;
	float mh = std::clamp(headerH + totalTextH + buttonAreaH + 20.0f, 200.0f, windowSize.y * 0.85f);

	float mx = (windowSize.x - mw) * 0.5f;
	float my = (windowSize.y - mh) * 0.5f;

	sf::FloatRect bounds(sf::Vector2f(mx, my), sf::Vector2f(mw, mh));

	// Modal body panel
	theme.drawPanel(target, bounds, Theme::BorderCyan, 1.5f);
	theme.drawGlowOutline(target, bounds, Theme::BorderCyan, 0.7f);

	// Title
	sf::Text tText(theme.fontUI, title, 18);
	tText.setFillColor(Theme::BorderCyan);
	tText.setPosition(sf::Vector2f(mx + 20.0f, my + 16.0f));
	target.draw(tText);

	// Divider
	sf::VertexArray div(sf::PrimitiveType::Lines, 2);
	div[0].position = sf::Vector2f(mx + 20.0f, my + 44.0f);
	div[0].color = sf::Color(226, 218, 200, 70);
	div[1].position = sf::Vector2f(mx + mw - 20.0f, my + 44.0f);
	div[1].color = sf::Color(226, 218, 200, 70);
	target.draw(div);

	// Wrapped message lines
	float curLineY = my + 56.0f;
	for (const auto& line : wrappedLines)
	{
		if (curLineY + textLineHeight > my + mh - buttonAreaH) break; // Clip inside boundary
		sf::Text msgText(theme.fontUI, line, 15);
		msgText.setFillColor(Theme::TextPrimary);
		msgText.setPosition(sf::Vector2f(mx + textPadding, curLineY));
		target.draw(msgText);
		curLineY += textLineHeight;
	}

	// Buttons placement
	float btnY = my + mh - 50.0f;
	if (type == MODAL_INFO)
	{
		float bw = 140.0f;
		btnConfirm.bounds = sf::FloatRect(sf::Vector2f(mx + (mw - bw) * 0.5f, btnY), sf::Vector2f(bw, 38.0f));
		btnConfirm.draw(target, theme);
	}
	else
	{
		float bw = 120.0f;
		float totalW = bw * 2.0f + 16.0f;
		float startBtnX = mx + (mw - totalW) * 0.5f;

		btnConfirm.bounds = sf::FloatRect(sf::Vector2f(startBtnX, btnY), sf::Vector2f(bw, 38.0f));
		btnCancel.bounds = sf::FloatRect(sf::Vector2f(startBtnX + bw + 16.0f, btnY), sf::Vector2f(bw, 38.0f));

		btnConfirm.draw(target, theme);
		btnCancel.draw(target, theme);
	}
}

// -------------------------------------------------------------
// LevelResultModal implementation
// -------------------------------------------------------------
LevelResultModal::LevelResultModal()
	: active(false)
	, won(false)
	, leaderboardText("")
	, stars(0)
	, steps(0)
	, optimalSteps(0)
	, penalties(0)
	, finalScore(0)
	, btnNext("NEXT LEVEL", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(130.0f, 38.0f)), BTN_PRIMARY)
	, btnRetry("RETRY", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(100.0f, 38.0f)), BTN_SECONDARY)
	, btnReplay("REPLAY", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(100.0f, 38.0f)), BTN_SECONDARY)
	, btnBack("CAMPAIGN", sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(110.0f, 38.0f)), BTN_BACK)
{
}

void LevelResultModal::updateLayout(const sf::Vector2f& windowSize)
{
	if (won)
    {
        float unit = std::min(windowSize.x / 1440.f, windowSize.y / 880.f);
        float x = windowSize.x * .065f;
        auto place = [&](Button& button, float width) {
            button.bounds = {{x, windowSize.y * .815f}, {width * unit, 58 * unit}};
            x += (width + 12) * unit;
        };
        if (onNext) place(btnNext, 196);
        place(btnRetry, 122);
        place(btnBack, 158);
        return;
    }
    float mw = std::min(500.0f, windowSize.x * 0.9f);
	float mh = 350.0f;
	float mx = std::round((windowSize.x - mw) * 0.5f);
	float my = std::round((windowSize.y - mh) * 0.5f);
	float btnY = my + mh - 54.0f;
	float bw = 120.0f;
	float bh = 38.0f;
	float gap = 12.0f;

	if (!won && onReplay)
	{
		float totalBtnW = bw * 3.0f + gap * 2.0f;
		float startBX = std::round(mx + (mw - totalBtnW) * 0.5f);
		btnRetry.bounds  = sf::FloatRect(sf::Vector2f(startBX, btnY), sf::Vector2f(bw, bh));
		btnReplay.bounds = sf::FloatRect(sf::Vector2f(startBX + bw + gap, btnY), sf::Vector2f(bw, bh));
		btnBack.bounds   = sf::FloatRect(sf::Vector2f(startBX + (bw + gap) * 2.0f, btnY), sf::Vector2f(bw, bh));
	}
	else
	{
		float totalBtnW = bw * 2.0f + gap;
		float startBX = std::round(mx + (mw - totalBtnW) * 0.5f);
		btnRetry.bounds = sf::FloatRect(sf::Vector2f(startBX, btnY), sf::Vector2f(bw, bh));
		btnBack.bounds  = sf::FloatRect(sf::Vector2f(startBX + bw + gap, btnY), sf::Vector2f(bw, bh));
	}
}

void LevelResultModal::show(bool victory, int starCount, int stepCount, int optSteps, int penaltyPoints, int totalScore,
                            std::function<void()> nextCallback, std::function<void()> retryCallback, std::function<void()> backCallback,
                            std::function<void()> replayCallback, const std::string& lbMsg)
{
	active = true;
	won = victory;
	stars = std::clamp(starCount, 0, 3);
	steps = stepCount;
	optimalSteps = optSteps;
	penalties = penaltyPoints;
	finalScore = totalScore;
	leaderboardText = lbMsg;

	onNext = nextCallback;
	onRetry = retryCallback;
	onReplay = replayCallback;
	onBack = backCallback;

	title = won ? "MISSION ACCOMPLISHED" : "VAULT LOCKDOWN";
	message = won ? "Security quadrant bypassed successfully!" : "Alarm threshold exceeded. Protocol aborted.";

	updateLayout(sf::Vector2f(1280.0f, 720.0f));
}

void LevelResultModal::close()
{
	active = false;
}

void LevelResultModal::handleEvent(const sf::Event& event)
{
	if (!active) return;

	if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (mb->button == sf::Mouse::Button::Left)
		{
			sf::Vector2f mpos(static_cast<float>(mb->position.x), static_cast<float>(mb->position.y));
			if (won && onNext && btnNext.bounds.contains(mpos))
			{
				close();
				auto cb = onNext;
				if (cb) cb();
				return;
			}
			if (btnRetry.bounds.contains(mpos))
			{
				close();
				auto cb = onRetry;
				if (cb) cb();
				return;
			}
			if (!won && onReplay && btnReplay.bounds.contains(mpos))
			{
				close();
				auto cb = onReplay;
				if (cb) cb();
				return;
			}
			if (btnBack.bounds.contains(mpos))
			{
				close();
				auto cb = onBack;
				if (cb) cb();
				return;
			}
		}
	}

	if (won && onNext)
	{
		btnNext.handleEvent(event);
		if (btnNext.isClicked())
		{
			btnNext.resetClick();
			close();
			auto cb = onNext;
			if (cb) cb();
			return;
		}
	}

	btnRetry.handleEvent(event);
	if (btnRetry.isClicked())
	{
		btnRetry.resetClick();
		close();
		auto cb = onRetry;
		if (cb) cb();
		return;
	}

	if (!won && onReplay)
	{
		btnReplay.handleEvent(event);
		if (btnReplay.isClicked())
		{
			btnReplay.resetClick();
			close();
			auto cb = onReplay;
			if (cb) cb();
			return;
		}
	}

	btnBack.handleEvent(event);
	if (btnBack.isClicked())
	{
		btnBack.resetClick();
		close();
		auto cb = onBack;
		if (cb) cb();
		return;
	}

	if (event.is<sf::Event::KeyPressed>())
	{
		if (const auto* kp = event.getIf<sf::Event::KeyPressed>())
		{
			if (kp->code == sf::Keyboard::Key::Escape)
			{
				close();
				if (onBack) onBack();
			}
			else if (kp->code == sf::Keyboard::Key::Enter)
			{
				close();
				if (won && onNext) onNext();
				else if (onRetry) onRetry();
			}
		}
	}
}

void LevelResultModal::update(float dt)
{
	(void)dt;
}

void LevelResultModal::draw(sf::RenderTarget& target, const Theme& theme, const sf::Vector2f& windowSize)
{
	if (!active) return;

	updateLayout(windowSize);

	// Dim backdrop
    if (won)
    {
        theme.scene(target, "ui/win", 0, 138);
        float u = std::min(windowSize.x / 1440.f, windowSize.y / 880.f);
        float x = windowSize.x * .065f;
        float top = windowSize.y * .44f - 308*u;
        auto label = [&](const sf::Font& font, std::string value, float size,
                         float dx, float dy, sf::Color ink) {
            sf::Text text(font, value, unsigned(size*u));
            auto box = text.getLocalBounds();
            float scale = std::min(1.f, 573*u/std::max(1.f,box.size.x));
            text.setScale({scale,scale});
            text.setOrigin(box.position);
            text.setPosition({x+dx*u,top+dy*u});
            text.setFillColor(ink);
            target.draw(text);
        };
        const sf::Color ivory(249,244,228), gold(255,192,84);
        label(theme.fontMono,"BLACKSITE   /   EXTRACTION",18,0,0,Theme::CrimsonAlarm);
        label(theme.display,"MISSION",105,0,59,ivory);
        label(theme.display,"ACCOMPLISHED",105,0,155,ivory);
        for (int i=0; i<3; ++i)
        {
            sf::VertexArray star(sf::PrimitiveType::TriangleFan,12);
            for (int j=0; j<12; ++j)
            {
                float angle = (j-1)*.62831853f-1.57079633f;
                float r = j==0 ? 0.f : (j%2 ? 23.f : 10.f);
                star[j].position = {x+(23+55*i+r*std::cos(angle))*u,
                                    top+(305+r*std::sin(angle))*u};
                star[j].color = i<stars ? gold : sf::Color(93,102,110);
            }
            target.draw(star);
        }
        label(theme.fontMono,"TOTAL SCORE",18,0,382,Theme::TextMuted);
        label(theme.display,std::to_string(finalScore),82,0,418,ivory);
        label(theme.fontMono,"STEPS",18,235,382,Theme::TextMuted);
        label(theme.fontUI,std::to_string(steps)+" / "+std::to_string(optimalSteps),34,235,442,ivory);
        label(theme.fontMono,"PENALTY",18,404,382,Theme::TextMuted);
        label(theme.fontUI,std::to_string(penalties),34,404,442,ivory);
        if (!leaderboardText.empty())
            label(theme.fontMono,leaderboardText,18,0,534,gold);
        if (onNext) btnNext.draw(target,theme);
        btnRetry.draw(target,theme);
        btnBack.draw(target,theme);
        return;
    }
    theme.scene(target,"ui/lose",25);
	sf::RectangleShape backdrop(windowSize);
	backdrop.setFillColor(sf::Color(7, 8, 8, 56));
	target.draw(backdrop);

	// Modal window dimensions
	float mw = std::min(500.0f, windowSize.x * 0.9f);
	float mh = 350.0f;
	float mx = std::round((windowSize.x - mw) * 0.5f);
	float my = std::round((windowSize.y - mh) * 0.5f);
	sf::FloatRect bounds(sf::Vector2f(mx, my), sf::Vector2f(mw, mh));

	// Draw glass panel
	sf::Color borderColor = won ? Theme::SuccessEmerald : Theme::CrimsonAlarm;
	theme.drawGlowOutline(target, bounds, borderColor, 1.2f);
	theme.drawPanel(target, bounds, borderColor, 1.5f);

	// Header
	sf::Text titleText(theme.fontUI, title, 22);
	titleText.setFillColor(borderColor);
	titleText.setStyle(sf::Text::Bold);
	UIText::centerTextInRect(titleText, sf::FloatRect(sf::Vector2f(mx, my + 12.0f), sf::Vector2f(mw, 30.0f)));
	target.draw(titleText);

	// Sub-message with wrap support
	UIText::drawWrappedInRect(target, theme.fontUI, message, 13, Theme::TextMuted,
	                          sf::FloatRect(sf::Vector2f(mx, my + 42.0f), sf::Vector2f(mw, 36.0f)), 16.0f, UIText::ALIGN_CENTER);

	// Draw Stars
	std::string starStr = "";
	for (int i = 0; i < 3; i++)
	{
		starStr += (i < stars) ? "* " : "- ";
	}
	sf::Text starText(theme.fontMono, won ? ("RATING: " + starStr) : "RATING: FAILED", 15);
	starText.setFillColor(won ? Theme::AccentYellow : Theme::CrimsonAlarm);
	starText.setStyle(sf::Text::Bold);
	UIText::centerTextInRect(starText, sf::FloatRect(sf::Vector2f(mx, my + 78.0f), sf::Vector2f(mw, 24.0f)));
	target.draw(starText);

	// Stats Box
	float sbW = mw - 48.0f;
	float sbH = 90.0f;
	float sbX = mx + 24.0f;
	float sbY = my + 110.0f;

	sf::RectangleShape statsBox(sf::Vector2f(sbW, sbH));
	statsBox.setPosition(sf::Vector2f(sbX, sbY));
	statsBox.setFillColor(sf::Color(13, 15, 16, 220));
	statsBox.setOutlineThickness(1.0f);
	statsBox.setOutlineColor(Theme::BorderMuted);
	target.draw(statsBox);

	// Stats Content (Two columns)
	std::string col1 = "STEPS TAKEN:   " + std::to_string(steps) + "\n" +
	                   "OPTIMAL STEPS: " + std::to_string(optimalSteps);
	sf::Text tCol1(theme.fontMono, col1, 12);
	tCol1.setFillColor(Theme::TextPrimary);
	tCol1.setPosition(sf::Vector2f(sbX + 18.0f, sbY + 22.0f));
	target.draw(tCol1);

	std::string col2 = "PENALTIES:   -" + std::to_string(penalties) + " pts\n" +
	                   "FINAL SCORE:  " + std::to_string(finalScore) + " pts";
	sf::Text tCol2(theme.fontMono, col2, 12);
	tCol2.setFillColor(won ? Theme::SuccessEmerald : Theme::CrimsonAlarm);
	tCol2.setStyle(sf::Text::Bold);
	tCol2.setPosition(sf::Vector2f(sbX + sbW * 0.52f, sbY + 22.0f));
	target.draw(tCol2);

	// Leaderboard Line
	if (!leaderboardText.empty())
	{
		bool isHigh = (leaderboardText.find("New high score") != std::string::npos);
		UIText::drawWrappedInRect(target, theme.fontMono, leaderboardText, 12,
		                          isHigh ? Theme::AccentYellow : Theme::TextMuted,
		                          sf::FloatRect(sf::Vector2f(mx, my + 206.0f), sf::Vector2f(mw, 36.0f)), 16.0f, UIText::ALIGN_CENTER);
	}

	// Draw Buttons
	if (won && onNext)
	{
		btnNext.draw(target, theme);
		btnRetry.draw(target, theme);
		btnBack.draw(target, theme);
	}
	else if (!won && onReplay)
	{
		btnRetry.draw(target, theme);
		btnReplay.draw(target, theme);
		btnBack.draw(target, theme);
	}
	else
	{
		btnRetry.draw(target, theme);
		btnBack.draw(target, theme);
	}
}
