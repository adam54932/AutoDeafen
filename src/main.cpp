std::string CLIENT_ID = "";
std::string CLIENT_SECRET = "";

std::string DISCORD_ACCESS_TOKEN;
std::string DISCORD_REFRESH_TOKEN;
long long TOKEN_EXPIRY = 0;

std::string CURRENT_LEVEL;
bool DEAFEN_ENABLED = false;
float DEAFEN_PERCENTAGE = 50.0f;
bool deafenedThisAttempt = false;
bool hasDied = false;

bool currentlyInMenu = false;

bool webRequestDone = false;
bool resDidntReturnOk = false;
int responseCode = 0;
std::string responseError;

#include <Geode/Geode.hpp>
using namespace geode::prelude;

#include "ipc.h"
#include "helpers.h"
#include "gui.h"

#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <cocos2d.h>

$on_mod(Loaded) {
    if (Mod::get()->hasSavedValue("CLIENT_ID")) CLIENT_ID = Mod::get()->getSavedValue<std::string>("CLIENT_ID");
    if (Mod::get()->hasSavedValue("CLIENT_SECRET")) CLIENT_SECRET = Mod::get()->getSavedValue<std::string>("CLIENT_SECRET");
    if (Mod::get()->hasSavedValue("DISCORD_ACCESS_TOKEN")) {
        log::info("loaded");

        if (!Mod::get()->hasSavedValue("DISCORD_REFRESH_TOKEN") || !Mod::get()->hasSavedValue("TOKEN_EXPIRY")) return;
        log::info("passed refresh token check");

        DISCORD_REFRESH_TOKEN = Mod::get()->getSavedValue<std::string>("DISCORD_REFRESH_TOKEN");
        TOKEN_EXPIRY = Mod::get()->getSavedValue<long long>("TOKEN_EXPIRY");

        if (helpers::currentTime() > TOKEN_EXPIRY) {
            log::info("sending refresh request");
            helpers::sendRefreshRequest();
        } else {
            DISCORD_ACCESS_TOKEN = Mod::get()->getSavedValue<std::string>("DISCORD_ACCESS_TOKEN");
            log::info("loaded saved auth token {}", DISCORD_ACCESS_TOKEN);
            helpers::initIPC();
        }
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        deafenedThisAttempt = false;
        hasDied = false;

        int id = m_level->m_levelID.value();
        short levelType = helpers::getLevelType(level);
        if (levelType == 1) id = m_level->m_M_ID;

        CURRENT_LEVEL = std::to_string(id) + "-" + std::to_string(levelType);

        bool defaultEnabled = Mod::get()->getSettingValue<bool>("default_enabled");
        float defaultDeafenPercentage = Mod::get()->getSettingValue<float>("default_percentage");

        if (Mod::get()->hasSavedValue(CURRENT_LEVEL)) {
            auto value = Mod::get()->getSavedValue<matjson::Value>(CURRENT_LEVEL);
            DEAFEN_ENABLED = value["e"].asBool().ok().value_or(defaultEnabled);
            DEAFEN_PERCENTAGE = value["p"].as<float>().ok().value_or(defaultDeafenPercentage);
        } else {
            DEAFEN_ENABLED = defaultEnabled;
            DEAFEN_PERCENTAGE = defaultDeafenPercentage;
        }

        return true;
    }

    void postUpdate(float p0) {
        PlayLayer::postUpdate(p0);
        if (
