#include "gui/GameEngine.h"
#include <filesystem>
#include <iostream>
#include "gui/LoaderScreen.h"
#include "gui/PlayerNameScreen.h"
#include "gui/MainMenuScreen.h"
#include "gui/SettingsScreen.h"
#include "gui/InfoScreen.h"
#include "gui/CampaignScreen.h"
#include "gui/EndlessScreen.h"
#include "gui/SandboxScreen.h"
#include "gui/Act1Level1Screen.h"
#include "gui/Act1Level2Screen.h"
#include "gui/Act1Level3Screen.h"
#include "gui/Act1Level4Screen.h"
#include "gui/Act1Level5Screen.h"
#include "gui/Act2Level1Screen.h"
#include "gui/Act2Level2Screen.h"
#include "gui/Act2Level3Screen.h"
#include "gui/Act2Level4Screen.h"
#include "gui/Act2Level5Screen.h"
#include "gui/Act3Level1Screen.h"
#include "gui/Act3Level2Screen.h"
#include "gui/Act3Level3Screen.h"
#include "gui/Act3Level4Screen.h"
#include "gui/Act3Level5Screen.h"
#include "gui/Act4LevelScreen.h"

int main(int,char** argv) {
    namespace fs=std::filesystem;
    fs::current_path(fs::absolute(argv[0]).parent_path());
    GameEngine e;
    if(!e.init()) return 1;
    e.window.setPosition({0,0});
    e.audio.setMuted(false);
    sf::sleep(sf::milliseconds(120));
    if(!e.audio.playing()) return 2;
    e.audio.setMuted(true);
    if(e.audio.playing()) return 3;
    e.audio.setMuted(false);
    for(auto sound:{&AudioManager::playClick,&AudioManager::playCorrect,&AudioManager::playHint,
                    &AudioManager::playWrong,&AudioManager::playWin,&AudioManager::playLose}){
        (e.audio.*sound)();
        sf::sleep(sf::milliseconds(450));
    }
    for(auto item:fs::recursive_directory_iterator("assets/images")){
        if(item.path().extension()==".jpg"){
            auto key=fs::relative(item.path(),"assets/images").replace_extension().generic_string();
            if(!e.theme.photo(key).getSize().x) return 4;
        }
    }
    if(e.theme.artwork.size()!=42) return 5;
    e.theme.artwork.clear(); // Exercise first access without relying on preloaded scenes.
    for(sf::Vector2u size : {sf::Vector2u(1440,880),sf::Vector2u(960,600)}){
        e.window.setSize(size);
        sf::sleep(sf::milliseconds(100));
        while(e.window.pollEvent()){}
        e.window.setView(sf::View(sf::FloatRect({0,0},sf::Vector2f(size))));
        sf::Texture frame(size);
        auto capture=[&](std::string name){
            frame.update(e.window);
            auto path=name+"-"+std::to_string(size.x)+".png";
            if(!frame.copyToImage().saveToFile(path)) throw std::runtime_error(path);
            e.window.display();
            std::cout<<path<<std::endl;
        };
        auto render=[&](std::string name,Screen&& screen){
            e.window.clear();
            screen.onResize(size.x,size.y);
            screen.update(.016f);
            screen.draw(e.window);
            capture(name);
        };
        render("Loader",LoaderScreen(e));
        render("PlayerName",PlayerNameScreen(e));
        render("MainMenu",MainMenuScreen(e));
        render("Settings",SettingsScreen(e));
        render("Campaign",CampaignScreen(e));
        render("Endless",EndlessScreen(e));
        render("Sandbox",SandboxScreen(e));
        render("Act1Level1",Act1Level1Screen(e));
        render("Act1Level2",Act1Level2Screen(e));
        render("Act1Level3",Act1Level3Screen(e));
        render("Act1Level4",Act1Level4Screen(e));
        render("Act1Level5",Act1Level5Screen(e));
        render("Act2Level1",Act2Level1Screen(e));
        render("Act2Level2",Act2Level2Screen(e));
        render("Act2Level3",Act2Level3Screen(e));
        render("Act2Level4",Act2Level4Screen(e));
        render("Act2Level5",Act2Level5Screen(e));
        render("Act3Level1",Act3Level1Screen(e));
        render("Act3Level2",Act3Level2Screen(e));
        render("Act3Level3",Act3Level3Screen(e));
        render("Act3Level4",Act3Level4Screen(e));
        render("Act3Level5",Act3Level5Screen(e));
        render("Guide",InfoScreen(e,MODE_HOW_TO_PLAY));
        render("Ranking",InfoScreen(e,MODE_LEADERBOARD));
        for(int i=1;i<=4;i++) render("Rooms"+std::to_string(i),CampaignScreen(e,i));
        for(int i=1;i<=5;i++) render("Act4Level"+std::to_string(i),Act4LevelScreen(e,i));
        for(bool won:{true,false}){
            LevelResultModal result;
            result.show(won,won?3:0,9,9,0,910,nullptr,nullptr,nullptr);
            result.draw(e.window,e.theme,e.getWindowSize());
            capture(won?"Victory":"Lockdown");
        }
        for(auto title:{"NEW GAME","LOAD PROGRESS","RESET PROGRESS","CONFIRM ABORT MISSION","RESUME LEVEL"}){
            e.modal.showConfirm(title,"Confirm selection?");
            e.modal.draw(e.window,e.theme,e.getWindowSize());
            capture(title);
        }
    }
}
