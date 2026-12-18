#include "IntegratedDemonlist.hpp"
#include <Geode/loader/Mod.hpp>

using namespace geode::prelude;

IntegratedDemonlist::Lists IntegratedDemonlist::lists;
static std::string loadedURL;

std::string IntegratedDemonlist::levelsURL(int levelID) {
    auto base = Mod::get()->getSettingValue<std::string>("tll-url");
    while (!base.empty() && base.back() == '/') base.pop_back();
    if (!base.starts_with("https://") && !base.starts_with("http://")) return {};
    auto url = base + "/api/v1/tll/levels/";
    if (levelID > 0) url += "?level_id=" + std::to_string(levelID);
    return url;
}

bool IntegratedDemonlist::hasCurrentLevels() {
    return !loadedURL.empty() && loadedURL == levelsURL();
}

bool IntegratedDemonlist::parseLevels(matjson::Value const& json, Lists& result) {
    auto root = json.get("lists");
    if (root.isErr()) return false;
    Lists parsed;
    for (size_t i = 0; i < listKeys.size(); ++i) {
        auto entries = root.unwrap().get<std::vector<matjson::Value>>(listKeys[i]);
        if (entries.isErr()) return false;
        for (auto const& entry : entries.unwrap()) {
            auto id = entry.get<int>("level_id");
            auto position = entry.get<int>("position");
            auto name = entry.get<std::string>("name");
            if (id.isErr() || position.isErr() || name.isErr()) return false;
            if (id.unwrap() <= 0 || position.unwrap() <= 0) return false;
            parsed[i].push_back({id.unwrap(), position.unwrap(), name.unwrap()});
        }
        std::ranges::sort(parsed[i], {}, &IDListDemon::position);
    }
    result = std::move(parsed);
    return true;
}

void IntegratedDemonlist::loadTLL(TaskHolder<web::WebResponse>& listener,
    Function<void()> success, CopyableFunction<void(int)> failure) {
    auto url = levelsURL();
    if (url.empty()) return failure(-1);
    listener.spawn(web::WebRequest().get(url),
        [url, success = std::move(success), failure = std::move(failure)](web::WebResponse response) mutable {
            if (!response.ok()) return failure(response.code());
            if (url != levelsURL()) return failure(-3);
            auto json = response.json();
            Lists fresh;
            if (json.isErr() || !parseLevels(json.unwrap(), fresh)) return failure(-2);
            lists = std::move(fresh);
            loadedURL = url;
            success();
        });
}
