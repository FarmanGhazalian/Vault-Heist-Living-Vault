#include "gui/Theme.h"
#include <filesystem>
#include <cmath>

namespace fs = std::filesystem;

// Palette definitions
const sf::Color Theme::BgMidnight     = sf::Color(13, 15, 16);
const sf::Color Theme::GridLine       = sf::Color(36, 38, 39, 120);
const sf::Color Theme::PanelBg        = sf::Color(13, 15, 16, 230);
const sf::Color Theme::BorderCyan     = sf::Color(226, 218, 200);
const sf::Color Theme::BorderMuted    = sf::Color(101, 102, 98);
const sf::Color Theme::AccentYellow   = sf::Color(246, 186, 99);
const sf::Color Theme::SuccessEmerald = sf::Color(127, 212, 163);
const sf::Color Theme::CrimsonAlarm   = sf::Color(255, 75, 60);
const sf::Color Theme::TextPrimary    = sf::Color(245, 240, 225);
const sf::Color Theme::TextMuted      = sf::Color(187, 182, 173);
const sf::Color Theme::NodeDarkFill   = sf::Color(36, 38, 39);

Theme::Theme()
	: fontsLoaded(false), gridOffset(0.0f)
{
}

void Theme::update(float dt)
{
	// Slowly drift grid diagonally
	gridOffset += dt * 15.0f;
	if (gridOffset >= 40.0f)
	{
		gridOffset -= 40.0f;
	}
}


void Theme::drawPanel(sf::RenderTarget& target, const sf::FloatRect& bounds, const sf::Color& borderColor, float borderWidth) const
{
	// Panel body
	sf::RectangleShape rect(bounds.size);
	rect.setPosition(bounds.position);
	rect.setFillColor(PanelBg);
	rect.setOutlineColor(borderColor);
	rect.setOutlineThickness(borderWidth);
	target.draw(rect);
}

bool Theme::loadFonts()
{
    fontsLoaded=fontUI.openFromFile("assets/fonts/barlow.ttf")
        && fontMono.openFromFile("assets/fonts/ibmplexmono.ttf")
        && display.openFromFile("assets/fonts/oswald.ttf");
    return fontsLoaded;
}

const sf::Texture& Theme::photo(const std::string& key) const
{
    auto [it, fresh]=artwork.try_emplace(key);
    auto& texture=it->second;
    if(fresh){
        if(!texture.loadFromFile("assets/images/"+key+".jpg"))
            throw std::runtime_error("Missing scene: "+key);
        texture.setSmooth(true);
    }
    return texture;
}
void Theme::scene(sf::RenderTarget& target,const std::string& key,int shade,int left) const
{
    const auto& texture=photo(key);
    sf::Vector2f size(target.getSize()), source(texture.getSize());
    float scale=std::max(size.x/source.x,size.y/source.y);
    sf::Sprite photo(texture);
    photo.setScale({scale,scale});
    photo.setPosition((size-source*scale)*.5f);
    target.draw(photo);
    sf::VertexArray film(sf::PrimitiveType::TriangleStrip,6);
    for(int i=0;i<6;i++){
        float x=i/2==0?0.f:i/2==1?.32f:1.f;
        int opacity=left<0||i>=4?shade:i<2?left:left*3/4;
        film[i].position={size.x*x,size.y*(i%2)};
        film[i].color=sf::Color(3,5,6,static_cast<std::uint8_t>(opacity));
    }
    target.draw(film);
}
void Theme::drawGlowOutline(sf::RenderTarget& t,const sf::FloatRect& b,const sf::Color& c,float) const
{
    sf::RectangleShape line({std::min(42.f,b.size.x),2});
    line.setPosition(b.position);
    line.setFillColor(c);
    t.draw(line);
}
