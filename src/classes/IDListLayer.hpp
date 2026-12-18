#pragma once
#include "../IntegratedDemonlist.hpp"
#include <Geode/binding/SetIDPopupDelegate.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/binding/LevelManagerDelegate.hpp>
#include <Geode/utils/web.hpp>

class IDListLayer : public cocos2d::CCLayer, SetIDPopupDelegate, LevelManagerDelegate {
public:
    static IDListLayer* create();
    static cocos2d::CCScene* scene();

    void page(int);
    void keyDown(cocos2d::enumKeyCodes, double) override;
    void keyBackClicked() override;

    ~IDListLayer() override;
protected:
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_listener;
    size_t m_selected = 0;
    std::array<CCMenuItemSpriteExtra*, 3> m_listButtons {};
    GJListLayer* m_list;
    cocos2d::CCLabelBMFont* m_listLabel;
    LoadingCircle* m_loadingCircle;
    cocos2d::CCMenu* m_searchBarMenu;
    geode::TextInput* m_searchBar;
    cocos2d::CCLabelBMFont* m_countLabel;
    cocos2d::CCLabelBMFont* m_pageLabel;
    InfoAlertButton* m_infoButton;
    CCMenuItemSpriteExtra* m_leftButton;
    CCMenuItemSpriteExtra* m_rightButton;
    CCMenuItemSpriteExtra* m_pageButton;
    CCMenuItemSpriteExtra* m_randomButton;
    CCMenuItemSpriteExtra* m_firstButton;
    CCMenuItemSpriteExtra* m_lastButton;
    CCMenuItemSpriteExtra* m_searchButton;
    int m_page = 0;
    std::string m_query;
    std::vector<IDListDemon> m_fullSearchResults;
    static constexpr int pageSize = 10;
    void loadLists();

    bool init() override;
    void onSearch(cocos2d::CCObject*);
    void onBack(cocos2d::CCObject*);
    void onPrevPage(cocos2d::CCObject*);
    void onNextPage(cocos2d::CCObject*);
    void onRefresh(cocos2d::CCObject*);
    void onSelectList(cocos2d::CCObject*);
    void onPage(cocos2d::CCObject*);
    void onRandom(cocos2d::CCObject*);
    void onFirst(cocos2d::CCObject*);
    void onLast(cocos2d::CCObject*);
    void showLoading();
    void populateList(std::string query);
    void loadLevelsFinished(cocos2d::CCArray*, const char*, int) override;
    void loadLevelsFailed(const char*, int) override;
    void setupPageInfo(std::string, const char*) override {}
    void setIDPopupClosed(SetIDPopup*, int) override;
};
