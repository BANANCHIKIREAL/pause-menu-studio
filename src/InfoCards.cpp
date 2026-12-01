#include "InfoCards.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/CustomSongWidget.hpp>

#include <vector>

using namespace geode::prelude;

namespace pause_menu_studio::info_cards {
namespace {

GJFeatureState featureStateForLevel(GJGameLevel* level) {
    if (!level) return GJFeatureState::None;
    if (level->m_isEpic >= 3) return GJFeatureState::Mythic;
    if (level->m_isEpic == 2) return GJFeatureState::Legendary;
    if (level->m_isEpic == 1) return GJFeatureState::Epic;
    if (level->m_featured >= 1) return GJFeatureState::Featured;
    return GJFeatureState::None;
}

CCNode* createDifficultyVisual(GJGameLevel* level) {
    auto difficulty = level->getAverageDifficulty();
    if (
        difficulty <= static_cast<int>(GJDifficulty::Auto) &&
        !level->m_autoLevel &&
        level->m_levelType == GJLevelType::Main
    ) {
        auto stars = level->m_stars.value();
        if (stars <= 2) difficulty = static_cast<int>(GJDifficulty::Easy);
        else if (stars == 3) difficulty = static_cast<int>(GJDifficulty::Normal);
        else if (stars <= 5) difficulty = static_cast<int>(GJDifficulty::Hard);
        else if (stars <= 7) difficulty = static_cast<int>(GJDifficulty::Harder);
        else if (stars <= 9) difficulty = static_cast<int>(GJDifficulty::Insane);
        else difficulty = static_cast<int>(GJDifficulty::Demon);
    }
    if (static_cast<int>(level->m_demon) != 0) {
        difficulty = GJGameLevel::demonIconForDifficulty(
            static_cast<DemonDifficultyType>(level->m_demonDifficulty)
        );
    }
    auto icon = GJDifficultySprite::create(difficulty, GJDifficultyName::Short);
    if (icon) icon->updateFeatureState(featureStateForLevel(level));
    return icon;
}

CCScale9Sprite* panel(CCSize size) {
    auto bg = CCScale9Sprite::create("square02_001.png");
    bg->setContentSize(size);
    bg->setColor({20, 15, 35});
    bg->setOpacity(215);
    return bg;
}

void addLabel(CCNode* parent, std::string const& text, CCPoint pos, float scale, ccColor3B color = {255, 255, 255}) {
    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->setPosition(pos);
    label->setScale(scale);
    label->setColor(color);
    label->limitLabelWidth(parent->getContentWidth() - 14.f, scale, .1f);
    parent->addChild(label);
}

CustomSongWidget* createSongCard(GJGameLevel* level) {
    if (!level) return nullptr;

    auto const isRobTopSong = level->m_songID <= 0;
    auto const songIDs = std::string(level->m_songIDs);
    auto const sfxIDs = std::string(level->m_sfxIDs);
    auto const hasMultiAssets = !songIDs.empty() || !sfxIDs.empty();
    SongInfoObject* info = nullptr;
    if (hasMultiAssets) {
        auto const creator = level->m_creatorName.empty()
            ? std::string("Unknown")
            : level->m_creatorName;
        info = SongInfoObject::create(
            level->m_songID,
            level->m_levelName,
            creator,
            0,
            0.f,
            "",
            0,
            "",
            false,
            0,
            0
        );
    }
    else if (isRobTopSong) {
        info = LevelTools::getSongObject(level->m_audioTrack);
    }
    else {
        info = MusicDownloadManager::sharedState()->getSongInfoObject(level->m_songID);
        if (!info) info = SongInfoObject::create(level->m_songID);
    }
    if (!info) return nullptr;

    auto widget = CustomSongWidget::create(
        info,
        nullptr,
        false,
        false,
        true,
        isRobTopSong,
        false,
        false,
        0,
        false,
        false
    );
    if (widget) {
        widget->setID("song-card");
        if (hasMultiAssets) {
            widget->updateWithMultiAssets(level->m_songIDs, level->m_sfxIDs, level->m_songSize);
        }
    }
    return widget;
}

}

CCNode* create(std::unordered_set<std::string> const& forcedCards) {
    auto play = PlayLayer::get();
    auto level = play ? play->m_level : nullptr;
    if (!level) return nullptr;

    auto cards = CCNode::create();
    cards->setID(containerID);
    cards->setContentSize({360.f, 130.f});
    cards->setAnchorPoint({.5f, .5f});
    cards->ignoreAnchorPointForPosition(false);

    std::vector<CCNode*> built;
    if (Mod::get()->getSettingValue<bool>("show-level") || forcedCards.contains("level-card")) {
        auto card = panel({145.f, 60.f});
        card->setID("level-card");
        addLabel(card, level->m_levelName, {72.5f, 40.f}, .55f);
        auto creator = level->m_creatorName.empty() ? "Local level" : "by " + std::string(level->m_creatorName.c_str());
        addLabel(card, creator, {72.5f, 18.f}, .32f, {190, 120, 255});
        built.push_back(card);
    }
    if (Mod::get()->getSettingValue<bool>("show-song") || forcedCards.contains("song-card")) {
        if (auto song = createSongCard(level)) {
            song->setPosition({0.f, 0.f});
            cards->addChild(song);
        }
    }
    if (Mod::get()->getSettingValue<bool>("show-difficulty") || forcedCards.contains("difficulty-card")) {
        auto card = panel({108.f, 72.f});
        card->setID("difficulty-card");
        if (auto icon = createDifficultyVisual(level)) {
            icon->setID("difficulty-icon");
            auto const maxIconHeight = 45.f;
            if (icon->getScaledContentHeight() > maxIconHeight) {
                icon->setScale(icon->getScale() * maxIconHeight / icon->getScaledContentHeight());
            }
            icon->setPosition({54.f, 45.f});
            card->addChild(icon);
        }

        auto const ratedStars = level->m_stars.value();
        if (ratedStars > 0) {
            auto stars = CCLabelBMFont::create(std::to_string(ratedStars).c_str(), "bigFont.fnt");
            stars->setID("star-count");
            stars->setAnchorPoint({1.f, .5f});
            stars->setPosition({53.f, 15.f});
            stars->setScale(.3f);
            card->addChild(stars);

            auto starIcon = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
            starIcon->setID("star-icon");
            starIcon->setAnchorPoint({0.f, .5f});
            starIcon->setPosition({57.f, 15.f});
            starIcon->setScale(.3f);
            card->addChild(starIcon);
        }

        built.push_back(card);
    }

    float gap = 5.f;
    float total = -gap;
    for (auto card : built) total += card->getContentWidth() + gap;
    float x = (cards->getContentWidth() - total) / 2.f;
    for (auto card : built) {
        card->setAnchorPoint({0.f, .5f});
        card->setPosition({x, 16.f});
        cards->addChild(card);
        x += card->getContentWidth() + gap;
    }
    if (total > cards->getContentWidth() && total > 0.f) {
        auto rowScale = cards->getContentWidth() / total;
        for (auto card : built) card->setScale(rowScale);
    }
    return cards;
}

}
