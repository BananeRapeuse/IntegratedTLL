#include "../IntegratedDemonlist.hpp"
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/utils/StringBuffer.hpp>
#include <chrono>


using namespace geode::prelude;

namespace {
    TaskHolder<web::WebResponse> s_listListener;
    bool s_loadingLists = false;
    std::string s_failedURL;
    std::chrono::steady_clock::time_point s_retryAfter;

    void ensureLists() {
        if (IntegratedDemonlist::hasCurrentLevels() || s_loadingLists) return;
        auto url = IntegratedDemonlist::levelsURL();
        if (url.empty() || (url == s_failedURL && std::chrono::steady_clock::now() < s_retryAfter)) return;
        s_loadingLists = true;
        IntegratedDemonlist::loadTLL(s_listListener, [] {
            s_loadingLists = false;
            s_failedURL.clear();
        }, [url](int) {
            s_loadingLists = false;
            s_failedURL = url;
            s_retryAfter = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        });
    }
}

class $modify(IDLevelCell, LevelCell) {
    static void onModify(ModifyBase<ModifyDerive<IDLevelCell, LevelCell>>& self) {
        (void)self.setHookPriorityAfterPost("LevelCell::loadFromLevel", "hiimjustin000.level_size");

    }

    void loadFromLevel(GJGameLevel* level) {
        unschedule(schedule_selector(IDLevelCell::checkTLL));
        LevelCell::loadFromLevel(level);
        if (auto old = m_mainLayer->getChildByID("level-rank-label"_spr)) old->removeFromParent();
        if (!Mod::get()->getSettingValue<bool>("enable-rank")) return;
        if (level->m_levelType == GJLevelType::Editor || level->m_levelID.value() <= 0) return;
        if (IntegratedDemonlist::hasCurrentLevels()) return updateTLLRank();
        ensureLists();
        if (s_loadingLists) schedule(schedule_selector(IDLevelCell::checkTLL), 0.2f);
    }

    void checkTLL(float) {
        if (IntegratedDemonlist::hasCurrentLevels()) {
            unschedule(schedule_selector(IDLevelCell::checkTLL));
            updateTLLRank();
        }
        else if (!s_loadingLists) unschedule(schedule_selector(IDLevelCell::checkTLL));
    }

    void updateTLLRank() {
        if (!m_level || m_mainLayer->getChildByID("level-rank-label"_spr)) return;
        StringBuffer<> ranks;
        bool found = false;
        for (size_t i = 0; i < IntegratedDemonlist::lists.size(); ++i) {
            for (auto const& demon : IntegratedDemonlist::lists[i]) {
                if (demon.id != m_level->m_levelID.value()) continue;
                if (found) ranks.append(" / ");
                ranks.append("{} #{}", IntegratedDemonlist::listNames[i], demon.position);
                found = true;
            }
        }
        if (!found) return;

        auto dailyLevel = m_level->m_dailyID.value() > 0;
        auto isWhite = dailyLevel || Mod::get()->getSettingValue<bool>("white-rank");
        auto rankTextNode = CCLabelBMFont::create(ranks.c_str(), "chatFont.fnt");
        if (getID() == "tll-list-cell"_spr) {
            rankTextNode->setAnchorPoint({1.0f, 1.0f});
            rankTextNode->setScale(0.5f);
            rankTextNode->limitLabelWidth(125.0f, 0.5f, 0.0f);
            rankTextNode->setPosition({350.0f, m_height - 3.0f});
            rankTextNode->setID("level-rank-label"_spr);
            m_mainLayer->addChild(rankTextNode, 10);
            return;
        }
        rankTextNode->setPosition({346.0f, dailyLevel ? 6.0f : 1.0f});
        rankTextNode->setAnchorPoint({1.0f, 0.0f});
        rankTextNode->setScale(m_compactView ? 0.45f : 0.6f);
        rankTextNode->limitLabelWidth(300.0f, m_compactView ? 0.45f : 0.6f, 0.0f);
        auto rlc = Loader::get()->getLoadedMod("raydeeux.revisedlevelcells");
        if (rlc && rlc->getSettingValue<bool>("enabled") && rlc->getSettingValue<bool>("blendingText"))
            rankTextNode->setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA});
        else if (isWhite) rankTextNode->setOpacity(152);
        else {
            rankTextNode->setColor({51, 51, 51});
            rankTextNode->setOpacity(200);
        }
        rankTextNode->setID("level-rank-label"_spr);
        m_mainLayer->addChild(rankTextNode);
        if (auto levelSizeLabel = m_mainLayer->getChildByID("hiimjustin000.level_size/size-label")) {
            levelSizeLabel->setPosition({
                m_compactView ? 343.0f - rankTextNode->getScaledContentWidth() : 346.0f,
                m_compactView ? 1.0f : 12.0f
            });
        }
    }
};
