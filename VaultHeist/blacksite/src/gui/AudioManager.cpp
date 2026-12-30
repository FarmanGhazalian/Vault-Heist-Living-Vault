#include "gui/AudioManager.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>

AudioManager::AudioManager() : muted(true) {}

void AudioManager::init()
{
    int value;
    if (std::ifstream("volume.cfg") >> value) volume = std::clamp(value,0,100);
    if (!score.openFromFile("assets/audio/score.ogg"))
        throw std::runtime_error("Missing Blacksite score");
    score.setLooping(true);
    auto bind = [](auto& buffer, auto& sound, const char* name) {
        if (!buffer.loadFromFile(std::string("assets/audio/")+name+".ogg"))
            throw std::runtime_error(name);
        sound.emplace(buffer);
    };
    bind(bufClick,soundClick,"click");
    bind(bufCorrect,soundCorrect,"correct");
    bind(bufWrong,soundWrong,"wrong");
    bind(bufWin,soundWin,"win");
    bind(bufLose,soundLose,"lose");
    soundHint.emplace(bufCorrect);
    soundHint->setPitch(1.45f);
    loaded=true;
    setMuted(false);
}
void AudioManager::setVolume(int value)
{
    volume=std::clamp(value,0,100);
    std::ofstream("volume.cfg") << volume;
    setMuted(muted);
}
void AudioManager::setMuted(bool value)
{
    muted=value;
    if (!loaded) return;
    float gain=muted?0.f:float(volume);
    score.setVolume(gain*.42f);
    for(auto* s : {&soundClick,&soundCorrect,&soundHint,&soundWrong,&soundWin,&soundLose})
        (*s)->setVolume(gain);
    if(muted) score.pause();
    else if(!playing()) score.play();
}
bool AudioManager::isMuted() const {return muted;}
void AudioManager::toggleMute(){setMuted(!muted);}
void AudioManager::playClick(){if(!muted && soundClick) soundClick->play();}
void AudioManager::playCorrect(){if(!muted && soundCorrect) soundCorrect->play();}
void AudioManager::playHint(){if(!muted && soundHint) soundHint->play();}
void AudioManager::playWrong(){if(!muted && soundWrong) soundWrong->play();}
void AudioManager::playWin(){if(!muted && soundWin) soundWin->play();}
void AudioManager::playLose(){if(!muted && soundLose) soundLose->play();}
