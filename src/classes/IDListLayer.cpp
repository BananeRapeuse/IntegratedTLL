#include "IDListLayer.hpp"
#include <Geode/binding/GameLevelManager.hpp>
#include "../IntegratedDemonlist.hpp"
#include <Geode/binding/AppDelegate.hpp>
#include <Geode/binding/LevelCell.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/TableView.hpp>
#include <Geode/binding/CustomListView.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/cocos/layers_scenes_transitions_nodes/CCTransition.h>
#include <Geode/binding/GJListLayer.hpp>
#include <Geode/binding/InfoAlertButton.hpp>
#include <Geode/binding/LoadingCircle.hpp>
#include <Geode/binding/SetIDPopup.hpp>
#include <Geode/cocos/textures/CCTextureCache.h>
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelCell.hpp>
using namespace geode::prelude;

// Use the original CustomListView layout with explicit level cells.
// The current bindings can otherwise dispatch level objects as achievements.
class TLLLevelListView : public CustomListView {
public:
    static TLLLevelListView* create(CCArray* levels) {
        auto view = new TLLLevelListView();
        if (view->init(levels, nullptr, 190.0f, 356.0f, 0, BoomListType::Level, 0.0f)) {
            view->autorelease();
            return view;
        }
        delete view;
        return nullptr;
    }
    TableViewCell* getListCell(char const*) override {
        auto cell = LevelCell::create(356.0f, CustomListView::getCellHeight(BoomListType::Level));
        if (cell) cell->setID("tll-list-cell"_spr);
        return cell;
    }
    void loadCell(TableViewCell* cell, int index) override {
        auto levelCell = typeinfo_cast<LevelCell*>(cell);
        if (!levelCell || !m_entries || index < 0 || static_cast<unsigned>(index) >= m_entries->count()) return;
        auto level = typeinfo_cast<GJGameLevel*>(m_entries->objectAtIndex(index));
        if (!level) return;
        levelCell->loadFromLevel(level);
        levelCell->updateBGColor(index);
    }
};

IDListLayer* IDListLayer::create() {
    auto ret = new IDListLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* IDListLayer::scene() {
    auto ret = CCScene::create();
    AppDelegate::get()->m_runningScene = ret;
    ret->addChild(IDListLayer::create());
    return ret;
}

bool IDListLayer::init() {
    if (!CCLayer::init()) return false;

    setID("IDListLayer");
    auto winSize = CCDirector::get()->getWinSize();

    auto bg = CCSprite::create("GJ_gradientBG.png");
    bg->setAnchorPoint({ 0.0f, 0.0f });
    bg->setScaleX((winSize.width + 10.0f) / bg->getTextureRect().size.width);
    bg->setScaleY((winSize.height + 10.0f) / bg->getTextureRect().size.height);
    bg->setPosition({ -5.0f, -5.0f });
    bg->setColor({ 51, 51, 51 });
    bg->setID("background");
    addChild(bg);

    auto bottomLeftCorner = CCSprite::createWithSpriteFrameName("gauntletCorner_001.png");
    bottomLeftCorner->setPosition({ -1.0f, -1.0f });
    bottomLeftCorner->setAnchorPoint({ 0.0f, 0.0f });
    bottomLeftCorner->setID("left-corner");
    addChild(bottomLeftCorner);

    auto bottomRightCorner = CCSprite::createWithSpriteFrameName("gauntletCorner_001.png");
    bottomRightCorner->setPosition({ winSize.width + 1.0f, -1.0f });
    bottomRightCorner->setAnchorPoint({ 1.0f, 0.0f });
    bottomRightCorner->setFlipX(true);
    bottomRightCorner->setID("right-corner");
    addChild(bottomRightCorner);

    m_countLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_countLabel->setAnchorPoint({ 1.0f, 1.0f });
    m_countLabel->setScale(0.6f);
    m_countLabel->setPosition({ winSize.width - 7.0f, winSize.height - 3.0f });
    m_countLabel->setID("level-count-label");
    addChild(m_countLabel);

    m_list = GJListLayer::create(nullptr, IntegratedDemonlist::listNames[m_selected], { 0, 0, 0, 180 }, 356.0f, 220.0f, 0);
    m_list->setPosition(winSize / 2.0f - m_list->getContentSize() / 2.0f);
    m_list->setID("GJListLayer");
    addChild(m_list, 2);

    m_searchBarMenu = CCMenu::create();
    m_searchBarMenu->setContentSize({ 356.0f, 30.0f });
    m_searchBarMenu->setPosition({ 0.0f, 190.0f });
    m_searchBarMenu->setID("search-bar-menu");
    m_list->addChild(m_searchBarMenu);

    auto searchBackground = CCLayerColor::create({ 194, 114, 62, 255 }, 356.0f, 30.0f);
    searchBackground->setID("search-bar-background");
    m_searchBarMenu->addChild(searchBackground);

    auto searchSprite = CCSprite::createWithSpriteFrameName("gj_findBtn_001.png");
    searchSprite->setScale(0.7f);
    m_searchButton = CCMenuItemSpriteExtra::create(searchSprite, this, menu_selector(IDListLayer::onSearch));
    m_searchButton->setPosition({ 337.0f, 15.0f });
    m_searchButton->setID("search-button");
    m_searchBarMenu->addChild(m_searchButton);

    m_searchBar = TextInput::create(310.0f, "Search Levels...");
    m_searchBar->setPosition({ 165.0f, 15.0f });
    m_searchBar->setTextAlign(TextInputAlign::Left);
    auto bgSprite = m_searchBar->getBGSprite();
    bgSprite->setContentSize({ 620.0f, 40.0f });
    bgSprite->setScale(0.5f);
    m_searchBar->setID("search-bar");
    m_searchBarMenu->addChild(m_searchBar);

    auto menu = CCMenu::create();
    menu->setPosition({ 0.0f, 0.0f });
    menu->setID("button-menu");
    addChild(menu);

    auto backButton = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(IDListLayer::onBack)
    );
    backButton->setPosition({ 25.0f, winSize.height - 25.0f });
    backButton->setID("back-button");
    menu->addChild(backButton);

    auto leftBtnSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
    m_leftButton = CCMenuItemSpriteExtra::create(leftBtnSpr, this, menu_selector(IDListLayer::onPrevPage));
    m_leftButton->setPosition({ 24.0f, winSize.height / 2.0f });
    m_leftButton->setID("prev-page-button");
    menu->addChild(m_leftButton);

    auto rightBtnSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
    rightBtnSpr->setFlipX(true);
    m_rightButton = CCMenuItemSpriteExtra::create(rightBtnSpr, this, menu_selector(IDListLayer::onNextPage));
    m_rightButton->setPosition({ winSize.width - 24.0f, winSize.height / 2.0f });
    m_rightButton->setID("next-page-button");
    menu->addChild(m_rightButton);

    m_infoButton = InfoAlertButton::create("The Lounge List",
        "Browse the Main, Challenge and Platformer lists from The Lounge List.", 1.0f);
    m_infoButton->setPosition({ 30.0f, 30.0f });
    m_infoButton->setID("info-button");
    menu->addChild(m_infoButton, 2);

    auto refreshBtnSpr = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
    auto refreshButton = CCMenuItemSpriteExtra::create(refreshBtnSpr, this, menu_selector(IDListLayer::onRefresh));
    refreshButton->setPosition({ winSize.width - refreshBtnSpr->getContentWidth() / 2.0f - 4.0f, refreshBtnSpr->getContentHeight() / 2.0f + 4.0f });
    refreshButton->setID("refresh-button");
    menu->addChild(refreshButton, 2);

    for (size_t i = 0; i < m_listButtons.size(); ++i) {
        auto sprite = ButtonSprite::create(IntegratedDemonlist::listNames[i],
            74, true, "bigFont.fnt", "GJ_button_02.png", 24.0f, 0.42f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(IDListLayer::onSelectList));
        button->setTag(static_cast<int>(i));
        button->setPosition({ winSize.width / 2.0f + (static_cast<float>(i) - 1.0f) * 78.0f, 25.0f });
        button->setColor(i == m_selected ? ccColor3B{255, 255, 255} : ccColor3B{125, 125, 125});
        m_listButtons[i] = button;
        menu->addChild(button, 2);
    }

    auto pageBtnSpr = CCSprite::create("GJ_button_02.png");
    pageBtnSpr->setScale(0.7f);
    m_pageLabel = CCLabelBMFont::create("1", "bigFont.fnt");
    m_pageLabel->setScale(0.8f);
    m_pageLabel->setPosition(pageBtnSpr->getContentSize() / 2.0f);
    pageBtnSpr->addChild(m_pageLabel);
    m_pageButton = CCMenuItemSpriteExtra::create(pageBtnSpr, this, menu_selector(IDListLayer::onPage));
    m_pageButton->setPositionY(winSize.height - 39.5f);
    m_pageButton->setID("page-button");
    menu->addChild(m_pageButton);

    auto randomSprite = CCSprite::create("BI_randomBtn_001.png"_spr);
    randomSprite->setScale(0.9f);
    m_randomButton = CCMenuItemSpriteExtra::create(randomSprite, this, menu_selector(IDListLayer::onRandom));
    m_randomButton->setPositionY(
        m_pageButton->getPositionY() - m_pageButton->getContentHeight() / 2.0f - m_randomButton->getContentHeight() / 2.0f - 5.0f);
    m_randomButton->setID("random-button");
    menu->addChild(m_randomButton);

    auto lastArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
    lastArrow->setFlipX(true);
    auto otherLastArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
    otherLastArrow->setPosition(lastArrow->getContentSize() / 2.0f + CCPoint { 20.0f, 0.0f });
    otherLastArrow->setFlipX(true);
    lastArrow->addChild(otherLastArrow);
    lastArrow->setScale(0.4f);
    m_lastButton = CCMenuItemSpriteExtra::create(lastArrow, this, menu_selector(IDListLayer::onLast));
    m_lastButton->setPositionY(
        m_randomButton->getPositionY() - m_randomButton->getContentHeight() / 2.0f - m_lastButton->getContentHeight() / 2.0f - 5.0f);
    m_lastButton->setID("last-button");
    menu->addChild(m_lastButton);

    auto x = winSize.width - m_randomButton->getContentWidth() / 2.0f - 3.0f;
    m_pageButton->setPositionX(x);
    m_randomButton->setPositionX(x);
    m_lastButton->setPositionX(x - 4.0f);

    auto firstArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
    auto otherFirstArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
    otherFirstArrow->setPosition(firstArrow->getContentSize() / 2.0f - CCPoint { 20.0f, 0.0f });
    firstArrow->addChild(otherFirstArrow);
    firstArrow->setScale(0.4f);
    m_firstButton = CCMenuItemSpriteExtra::create(firstArrow, this, menu_selector(IDListLayer::onFirst));
    m_firstButton->setPosition({ 21.5f, m_lastButton->getPositionY() });
    m_firstButton->setID("first-button");
    menu->addChild(m_firstButton);

    m_loadingCircle = LoadingCircle::create();
    m_loadingCircle->setParentLayer(this);
    m_loadingCircle->setID("loading-circle");
    m_loadingCircle->show();

    showLoading();
    setKeypadEnabled(true);
    setKeyboardEnabled(true);

    if (IntegratedDemonlist::hasCurrentLevels()) populateList("");
    else loadLists();

    return true;
}

void IDListLayer::onBack(CCObject* sender) {
    CCDirector::get()->popSceneWithTransition(0.5f, kPopTransitionFade);
}

void IDListLayer::onPrevPage(CCObject* sender) {
    page(m_page - 1);
}

void IDListLayer::onNextPage(CCObject* sender) {
    page(m_page + 1);
}

void IDListLayer::loadLists() {
    showLoading();
    IntegratedDemonlist::loadTLL(m_listener, [this] {
        m_page = 0;
        populateList(m_query);
    }, [this](int code) {
        m_searchBarMenu->setVisible(true);
        m_countLabel->setVisible(true);
        m_loadingCircle->setVisible(false);
        auto message = code == -1 ? "Set the TLL website URL in the mod settings, then refresh."
            : code == -2 ? "The TLL server returned an invalid response."
            : "Could not load The Lounge List. Check the website URL and try again.";
        FLAlertLayer::create(fmt::format("Load Failed ({})", code).c_str(), message, "OK")->show();
    });
}

void IDListLayer::onRefresh(CCObject*) {
    loadLists();
}

void IDListLayer::onSelectList(CCObject* sender) {
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= m_listButtons.size() || index == m_selected) return;
    m_selected = index;
    for (size_t i = 0; i < m_listButtons.size(); ++i)
        m_listButtons[i]->setColor(i == index ? ccColor3B{255, 255, 255} : ccColor3B{125, 125, 125});
    if (auto title = static_cast<CCLabelBMFont*>(m_list->getChildByID("title"))) {
        title->setString(IntegratedDemonlist::listNames[index]);
        title->limitLabelWidth(280.0f, 0.8f, 0.0f);
    }
    m_page = 0;
    if (IntegratedDemonlist::hasCurrentLevels()) populateList(m_query);
}

void IDListLayer::onPage(CCObject* sender) {
    auto popup = SetIDPopup::create(m_page + 1, 1, (m_fullSearchResults.size() + pageSize - 1) / pageSize, "Go to Page", "Go", true, 1, 60.0f, false, false);
    popup->m_delegate = this;
    popup->show();
}

void IDListLayer::onRandom(CCObject* sender) {
    if (!m_fullSearchResults.empty()) page(random::generate(0uz, (m_fullSearchResults.size() - 1) / pageSize));
}

void IDListLayer::onFirst(CCObject* sender) {
    page(0);
}

void IDListLayer::onLast(CCObject* sender) {
    if (!m_fullSearchResults.empty()) page((m_fullSearchResults.size() - 1) / pageSize);
}

void IDListLayer::showLoading() {
    m_pageLabel->setString(fmt::to_string(m_page + 1).c_str());
    m_loadingCircle->setVisible(true);
    if (auto listView = m_list->m_listView) listView->setVisible(false);
    m_searchBarMenu->setVisible(false);
    m_countLabel->setVisible(false);
    m_leftButton->setVisible(false);
    m_rightButton->setVisible(false);
    m_firstButton->setVisible(false);
    m_lastButton->setVisible(false);
    m_pageButton->setVisible(false);
    m_randomButton->setVisible(false);
}

void IDListLayer::populateList(std::string query) {
    m_fullSearchResults.clear();
    auto lowerQuery = string::toLower(query);
    for (auto const& level : IntegratedDemonlist::lists[m_selected]) {
        if (!lowerQuery.empty() && !string::toLower(level.name).contains(lowerQuery)) continue;
        m_fullSearchResults.push_back(level);
    }
    m_query = std::move(query);
    auto searchSprite = static_cast<CCSprite*>(m_searchButton->getNormalImage());
    if (m_query.empty()) {
        searchSprite->setDisplayFrame(CCSpriteFrameCache::get()->spriteFrameByName("gj_findBtn_001.png"));
    } else {
        auto texture = CCTextureCache::get()->addImage("ID_findBtnOn_001.png"_spr, false);
        searchSprite->setDisplayFrame(CCSpriteFrame::createWithTexture(texture, {{0.0f, 0.0f}, texture->getContentSize()}));
    }

    auto pages = (m_fullSearchResults.size() + pageSize - 1) / pageSize;
    if (m_page >= static_cast<int>(pages)) m_page = 0;
    m_searchBarMenu->setVisible(true);
    m_countLabel->setVisible(true);
    m_loadingCircle->setVisible(false);
    m_countLabel->setString(pages ? fmt::format("{} to {} of {}", m_page * pageSize + 1,
        std::min(m_fullSearchResults.size(), static_cast<size_t>((m_page + 1) * pageSize)),
        m_fullSearchResults.size()).c_str() : "No levels");
    m_countLabel->limitLabelWidth(100.0f, 0.6f, 0.0f);
    m_leftButton->setVisible(m_page > 0);
    m_rightButton->setVisible(static_cast<size_t>(m_page + 1) < pages);
    m_firstButton->setVisible(m_page > 0);
    m_lastButton->setVisible(static_cast<size_t>(m_page + 1) < pages);
    m_pageButton->setVisible(pages > 1);
    m_randomButton->setVisible(pages > 1);
    m_pageLabel->setString(fmt::to_string(m_page + 1).c_str());
    if (m_fullSearchResults.empty()) {
        loadLevelsFinished(CCArray::create(), "", 0);
        return;
    }
    auto end = std::min(m_fullSearchResults.size(), static_cast<size_t>((m_page + 1) * pageSize));
    std::string ids;
    for (size_t i = m_page * pageSize; i < end; ++i) {
        if (!ids.empty()) ids += ',';
        ids += fmt::to_string(m_fullSearchResults[i].id);
    }
    auto search = GJSearchObject::create(SearchType::Type19);
    search->m_searchQuery = ids;
    auto key = std::string(search->getKey());
    if (key.size() > 256) key.erase(0, key.size() - 256);
    auto manager = GameLevelManager::get();
    manager->m_levelManagerDelegate = this;
    if (auto stored = manager->getStoredOnlineLevels(key.c_str())) loadLevelsFinished(stored, "", 0);
    else manager->getOnlineLevels(search);
}

void IDListLayer::loadLevelsFinished(CCArray* levels, const char*, int) {
    if (auto listView = m_list->m_listView) {
        listView->removeFromParent();
        listView->release();
        m_list->m_listView = nullptr;
    }
    if (levels && levels->count() > 0) {
        auto listView = TLLLevelListView::create(levels);
        if (!listView) return loadLevelsFailed("", 0);
        listView->retain();
        m_list->addChild(listView, 6, 9);
        m_list->m_listView = listView;
    }
    m_searchBarMenu->setVisible(true);
    m_countLabel->setVisible(true);
    m_loadingCircle->setVisible(false);
}

void IDListLayer::loadLevelsFailed(const char*, int) {
    m_searchBarMenu->setVisible(true);
    m_countLabel->setVisible(true);
    m_loadingCircle->setVisible(false);
    FLAlertLayer::create("Load Failed", "Failed to load levels. Please try again later.", "OK")->show();
}

IDListLayer::~IDListLayer() {
    if (auto listView = m_list->m_listView) {
        listView->removeFromParent();
        listView->release();
        m_list->m_listView = nullptr;
    }
    auto manager = GameLevelManager::get();
    if (manager->m_levelManagerDelegate == this) manager->m_levelManagerDelegate = nullptr;
}

void IDListLayer::onSearch(CCObject*) {
    auto query = m_searchBar->getString();
    if (m_query == query) return;
    m_page = 0;
    if (!IntegratedDemonlist::hasCurrentLevels()) {
        m_query = query;
        loadLists();
        return;
    }
    populateList(query);
}

void IDListLayer::page(int page) {
    auto maxPage = (m_fullSearchResults.size() + pageSize - 1) / pageSize;
    m_page = maxPage > 0 ? (maxPage + (page % maxPage)) % maxPage : 0;
    showLoading();
    populateList(m_query);
}

void IDListLayer::keyDown(enumKeyCodes key, double timestamp) {
    switch (key) {
        case KEY_Left:
        case CONTROLLER_Left:
            if (m_leftButton->isVisible()) page(m_page - 1);
            break;
        case KEY_Right:
        case CONTROLLER_Right:
            if (m_rightButton->isVisible()) page(m_page + 1);
            break;
        case KEY_Enter:
            onSearch(nullptr);
            break;
        default:
            CCLayer::keyDown(key, timestamp);
            break;
    }
}

void IDListLayer::keyBackClicked() {
    onBack(nullptr);
}

void IDListLayer::setIDPopupClosed(SetIDPopup*, int page) {
    if (m_fullSearchResults.empty()) return;
    m_page = std::clamp<int>(page - 1, 0, (m_fullSearchResults.size() - 1) / pageSize);
    showLoading();
    populateList(m_query);
}








