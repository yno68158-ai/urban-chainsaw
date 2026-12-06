#include <Geode/Geode.hpp>
#include "mixer.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>
#include <algorithm>
#include <iterator>
using namespace geode::prelude;
namespace {
struct Entry { std::string name, data; };
std::vector<Entry> pool;
std::vector<mixer::Section> sections;
std::mt19937 rng(std::random_device{}());
GJGameLevel* active = nullptr;
std::size_t previous = static_cast<std::size_t>(-1);
std::filesystem::path folder() { return Mod::get()->getSaveDir() / "levels"; }
void scan() {
    pool.clear(); sections.clear(); previous = static_cast<std::size_t>(-1);
    std::error_code ec;
    std::filesystem::create_directories(folder(), ec);
    for (auto const& file : std::filesystem::directory_iterator(folder(), ec)) {
        if (!file.is_regular_file() || file.path().extension() != ".txt") continue;
        std::ifstream in(file.path(), std::ios::binary);
        std::string data((std::istreambuf_iterator<char>(in)), {});
        while (!data.empty() && (data.back() == '\n' || data.back() == '\r')) data.pop_back();
        // Raw section files: first line is start,end; remainder is decoded GD data.
        if (auto nl=data.find('\n'); nl!=std::string::npos) {
            try { auto bounds=mixer::split(data.substr(0,nl),',');
                if(bounds.size()==2){double a=std::stod(bounds[0]), b=std::stod(bounds[1]);
                if(std::isfinite(a)&&std::isfinite(b)&&b>a){auto part=mixer::cut(file.path().stem().string(),data.substr(nl+1),a,b);if(!part.objects.empty())sections.push_back(std::move(part));}}
            } catch(...) {} continue;
        }
        // Accept only pre-encoded GD k4 payloads, not arbitrary raw object strings.
        if (data.empty() || data.size() > 16000000 || !std::all_of(data.begin(), data.end(), [](unsigned char c) {
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '=';
        })) continue;
        pool.push_back({file.path().stem().string(), std::move(data)});
    }
}
void launch() {
    if (pool.empty() && sections.empty()) return;
    if (!sections.empty()) {
        auto level=GJGameLevel::create();
        level->m_levelName="Randomizer+ Mix";
        level->m_levelString=ZipUtils::compressString(mixer::assemble(sections,rng,8,450),false,0);
        level->m_levelType=GJLevelType::Editor; active=level;
        CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.25f,PlayLayer::scene(level,false,false))); return;
    }
    std::uniform_int_distribution<std::size_t> pick(0, pool.size()-1);
    auto index = pick(rng);
    if (pool.size() > 1) while (index == previous) index = pick(rng);
    previous = index;
    auto level = GJGameLevel::create();
    level->m_levelName = pool[index].name;
    level->m_levelString = pool[index].data;
    level->m_levelType = GJLevelType::Editor;
    active = level;
    auto scene = PlayLayer::scene(level, false, false);
    CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.25f, scene));
}
}
class $modify(RandomizerMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = CCMenu::create();
        auto label = CCLabelBMFont::create("Randomizer+", "goldFont.fnt");
        label->setScale(0.65f);
        auto button = CCMenuItemSpriteExtra::create(label, this, menu_selector(RandomizerMenu::openRandomizer));
        menu->addChild(button);
        auto size = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({size.width / 2, 30.f});
        addChild(menu, 20);
        return true;
    }
    void openRandomizer(CCObject*) {
        scan();
        if (pool.empty() && sections.empty()) {
            FLAlertLayer::create("Randomizer+", "Add raw section files or encoded payloads as .txt files to the mod save directory's levels folder, then try again.", "OK")->show();
            return;
        }
        launch();
    }
};
// No death hook yet: replacing a running PlayLayer requires verified lifecycle handling.
