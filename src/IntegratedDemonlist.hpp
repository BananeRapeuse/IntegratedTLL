#pragma once
#include <Geode/utils/web.hpp>
#include <array>
#include <string>
#include <vector>

struct IDListDemon {
    int id = 0;
    int position = 0;
    std::string name;
};

namespace IntegratedDemonlist {
    enum class List : size_t { Main, Challenge, Platformer };
    inline constexpr std::array<char const*, 3> listNames = {"Main List", "Challenge List", "Platformer List"};
    inline constexpr std::array<char const*, 3> listKeys = {"main", "challenge", "platformer"};
    using Lists = std::array<std::vector<IDListDemon>, 3>;
    extern Lists lists;
    bool hasCurrentLevels();

    std::string levelsURL(int levelID = 0);
    // Returns false if the response does not match the TLL contract.
    bool parseLevels(matjson::Value const& json, Lists& result);
    void loadTLL(geode::async::TaskHolder<geode::utils::web::WebResponse>&,
        geode::Function<void()>, geode::CopyableFunction<void(int)>);
}
