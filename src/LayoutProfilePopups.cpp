#include "LayoutProfilePopups.hpp"
#include "LayoutProfiles.hpp"
#include "ModIcons.hpp"

#include <Geode/ui/Label.hpp>

#include <algorithm>
#include <cctype>
#include <ctime>

using namespace geode::prelude;

namespace pause_menu_studio {
namespace {
std::string trim(std::string value) {
    auto whitespace = [](unsigned char c) { return std::isspace(c); };
    value.erase(value.begin(), std::find_if_not(value.begin(), value.end(), whitespace));
    value.erase(std::find_if_not(value.rbegin(), value.rend(), whitespace).base(), value.end());
    return value;
}

std::string itemName(CCObject* sender) {
    auto node = typeinfo_cast<CCNode*>(sender);
    auto value = node ? typeinfo_cast<CCString*>(node->getUserObject()) : nullptr;
    return value ? std::string(value->getCString()) : std::string();
}

std::string savedDate(std::string const& name) {
    auto timestamp = profiles::savedAt(name);
    if (timestamp <= 0) return "LEGACY LAYOUT";
    std::time_t raw = static_cast<std::time_t>(timestamp);
    std::tm local {};
#ifdef GEODE_IS_WINDOWS
    localtime_s(&local, &raw);
#else
    localtime_r(&raw, &local);
#endif
    char buffer[32] {};
    if (std::strftime(buffer, sizeof(buffer), "SAVED %Y-%m-%d", &local) == 0) return "SAVED LAYOUT";
    return buffer;
}

ScrollLayer* createPopupList(CCSize size, CCPoint origin, std::string const& id) {
    auto list = ScrollLayer::create(size);
    // Positions below are bottom-left coordinates in the popup, not centers.
    list->setAnchorPoint(CCPointZero);
    list->setPosition(origin);
    list->setID(id);
    list->setStealingTouches(true);
    return list;
}

CCMenu* createListRow(CCSize size, float y) {
    auto menu = CCMenu::create();
    menu->ignoreAnchorPointForPosition(false);
    menu->setAnchorPoint(CCPointZero);
    menu->setContentSize(size);
    menu->setPosition({0.f, y});
    return menu;
}

}

LayoutNamePopup* LayoutNamePopup::create(
    Function<void(std::string)> callback,
    std::string title,
    std::string initialValue
) {
    auto ret = new LayoutNamePopup();
    if (ret && ret->init(std::move(callback), std::move(title), std::move(initialValue))) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool LayoutNamePopup::init(
    Function<void(std::string)> callback,
    std::string title,
    std::string initialValue
) {
    if (!Popup::init(310.f, 155.f)) return false;
    m_callback = std::move(callback);
    setTitle(title.c_str());
    if (auto close = mod_icons::create("close-icon.png", 18.f)) {
        setCloseButtonSpr(close, 1.f);
    }

    m_input = TextInput::create(230.f, "Layout name");
    m_input->setCommonFilter(CommonFilter::TextEmojis);
    m_input->setDisplayEmojis(true);
    m_input->setMaxCharCount(24);
    m_input->setString(initialValue);
    m_input->setPosition({m_size.width / 2.f, 82.f});
    m_mainLayer->addChild(m_input);

    auto sprite = mod_icons::labeledButton(
        "save-icon.png", "SAVE", {92.f, 30.f}, 20.f, {45, 105, 88}
    );
    auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(LayoutNamePopup::onSave));
    auto saveMenu = CCMenu::create();
    saveMenu->setID("save-layout-menu");
    saveMenu->setPosition({m_size.width / 2.f, 35.f});
    saveMenu->addChild(button);
    m_mainLayer->addChild(saveMenu);
    m_input->focus();
    return true;
}

void LayoutNamePopup::onSave(CCObject*) {
    auto name = trim(m_input ? std::string(m_input->getString()) : std::string());
    if (name.empty()) {
        Notification::create("Enter a layout name", NotificationIcon::Warning)->show();
        return;
    }
    auto callback = std::move(m_callback);
    onClose(nullptr);
    if (callback) callback(name);
}

SaveLayoutPopup* SaveLayoutPopup::create(
    std::vector<std::string> names,
    std::string activeName,
    std::string title,
    Function<void(std::string)> saveNewCallback,
    Function<void(std::string)> updateCallback
) {
    auto ret = new SaveLayoutPopup();
    if (ret && ret->init(
        std::move(names), std::move(activeName), std::move(title),
        std::move(saveNewCallback), std::move(updateCallback)
    )) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool SaveLayoutPopup::init(
    std::vector<std::string> names,
    std::string activeName,
    std::string title,
    Function<void(std::string)> saveNewCallback,
    Function<void(std::string)> updateCallback
) {
    if (!Popup::init(400.f, 292.f)) return false;
    m_names = std::move(names);
    std::ranges::sort(m_names);
    m_activeName = std::move(activeName);
    m_saveNewCallback = std::move(saveNewCallback);
    m_updateCallback = std::move(updateCallback);
    setTitle(title.c_str());
    if (auto close = mod_icons::create("close-icon.png", 18.f)) {
        setCloseButtonSpr(close, 1.f);
    }

    auto newLabel = Label::create("CREATE NEW", "bigFont.fnt");
    newLabel->setAnchorPoint({0.f, .5f});
    newLabel->setPosition({25.f, 239.f});
    newLabel->setScale(.38f);
    newLabel->setColor({80, 235, 255});
    m_mainLayer->addChild(newLabel);

    m_input = TextInput::create(218.f, "New layout name");
    m_input->setCommonFilter(CommonFilter::TextEmojis);
    m_input->setDisplayEmojis(true);
    m_input->setMaxCharCount(24);
    m_input->setPosition({134.f, 207.f});
    m_mainLayer->addChild(m_input);

    auto saveSprite = mod_icons::labeledButton(
        "save-icon.png", "SAVE NEW", {108.f, 30.f}, 20.f, {45, 105, 88}
    );
    auto save = CCMenuItemSpriteExtra::create(
        saveSprite, this, menu_selector(SaveLayoutPopup::onSaveNew)
    );
    auto saveMenu = CCMenu::create();
    saveMenu->setID("save-new-layout-menu");
    saveMenu->setPosition({321.f, 207.f});
    saveMenu->addChild(save);
    m_mainLayer->addChild(saveMenu);

    auto divider = CCLayerColor::create({30, 22, 36, 150}, 350.f, 1.f);
    divider->setPosition({25.f, 177.f});
    m_mainLayer->addChild(divider);

    auto updateLabel = Label::create("UPDATE EXISTING", "bigFont.fnt");
    updateLabel->setAnchorPoint({0.f, .5f});
    updateLabel->setPosition({25.f, 159.f});
    updateLabel->setScale(.38f);
    updateLabel->setColor({185, 135, 255});
    m_mainLayer->addChild(updateLabel);

    m_scroll = createPopupList({350.f, 125.f}, {25.f, 24.f}, "update-layout-list"_spr);
    m_mainLayer->addChild(m_scroll);
    rebuildList();
    return true;
}

void SaveLayoutPopup::rebuildList() {
    auto content = m_scroll->m_contentLayer;
    content->removeAllChildren();
    constexpr float rowHeight = 44.f;
    auto const view = m_scroll->getContentSize();
    auto const height = std::max(view.height, static_cast<float>(m_names.size()) * rowHeight);
    content->setContentSize({view.width, height});

    if (m_names.empty()) {
        auto empty = Label::create("NO LAYOUTS TO UPDATE", "bigFont.fnt");
        empty->setScale(.34f);
        empty->setOpacity(125);
        empty->setPosition({view.width / 2.f, height / 2.f});
        content->addChild(empty);
        content->setPosition(CCPointZero);
        return;
    }

    for (size_t index = 0; index < m_names.size(); ++index) {
        auto const& name = m_names[index];
        constexpr float y = rowHeight / 2.f;
        auto row = createListRow({view.width, rowHeight}, height - static_cast<float>(index + 1) * rowHeight);

        auto card = CCScale9Sprite::create("GJ_square02.png");
        card->setContentSize({view.width - 8.f, 38.f});
        card->setPosition({view.width / 2.f, y});
        card->setColor(name == m_activeName ? ccColor3B {38, 104, 86} : ccColor3B {35, 31, 75});
        card->setOpacity(225);
        row->addChild(card, -2);

        auto label = Label::create(name, "bigFont.fnt");
        label->setEmojiRegistry(EmojiRegistry::vanillaEmojis());
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({15.f, y});
        label->setScale(.38f);
        label->setLimitLabelWidth(210.f, .38f, .2f);
        if (name == m_activeName) label->setColor({105, 255, 175});
        row->addChild(label);

        auto updateSprite = mod_icons::labeledButton(
            "update-layout-icon.png", "UPDATE", {92.f, 28.f}, 19.f, {76, 52, 128}
        );
        auto update = CCMenuItemSpriteExtra::create(
            updateSprite, this, menu_selector(SaveLayoutPopup::onUpdate)
        );
        update->setPosition({view.width - 55.f, y});
        update->setUserObject(CCString::create(name));
        row->addChild(update);
        content->addChild(row);
    }
    content->setPosition({0.f, view.height - height});
}

void SaveLayoutPopup::onSaveNew(CCObject*) {
    auto name = trim(m_input ? std::string(m_input->getString()) : std::string());
    if (name.empty()) {
        Notification::create("Enter a layout name", NotificationIcon::Warning)->show();
        return;
    }
    if (std::ranges::find(m_names, name) != m_names.end()) {
        Notification::create("That layout already exists - use Update", NotificationIcon::Warning)->show();
        return;
    }
    auto callback = std::move(m_saveNewCallback);
    onClose(nullptr);
    if (callback) callback(name);
}

void SaveLayoutPopup::onUpdate(CCObject* sender) {
    auto name = itemName(sender);
    if (name.empty()) return;
    auto self = WeakRef<SaveLayoutPopup>(this);
    createQuickPopup(
        "Update layout",
        "Replace <cy>" + name + "</c> with the current pause-menu layout?",
        "Cancel", "Update",
        [self, name](FLAlertLayer*, bool confirmed) {
            if (!confirmed) return;
            auto popup = self.lock();
            if (!popup) return;
            auto callback = std::move(popup->m_updateCallback);
            popup->onClose(nullptr);
            if (callback) callback(name);
        }
    );
}

LayoutListPopup* LayoutListPopup::create(
    std::vector<std::string> names,
    std::string activeName,
    std::string title,
    Function<void(std::string)> applyCallback,
    Function<bool(std::string, std::string)> renameCallback,
    Function<bool(std::string, std::string)> duplicateCallback,
    Function<void(std::string)> deleteCallback
) {
    auto ret = new LayoutListPopup();
    if (ret && ret->init(
        std::move(names), std::move(activeName), std::move(title),
        std::move(applyCallback), std::move(renameCallback),
        std::move(duplicateCallback), std::move(deleteCallback)
    )) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool LayoutListPopup::init(
    std::vector<std::string> names,
    std::string activeName,
    std::string title,
    Function<void(std::string)> applyCallback,
    Function<bool(std::string, std::string)> renameCallback,
    Function<bool(std::string, std::string)> duplicateCallback,
    Function<void(std::string)> deleteCallback
) {
    constexpr float rowHeight = 72.f;
    auto visibleRows = std::clamp<size_t>(std::max<size_t>(names.size(), 1), 1, 3);
    m_listHeight = static_cast<float>(visibleRows) * rowHeight;
    if (!Popup::init(400.f, m_listHeight + 75.f)) return false;
    m_names = std::move(names);
    m_activeName = std::move(activeName);
    m_applyCallback = std::move(applyCallback);
    m_renameCallback = std::move(renameCallback);
    m_duplicateCallback = std::move(duplicateCallback);
    m_deleteCallback = std::move(deleteCallback);
    setTitle(title.c_str());
    if (auto close = mod_icons::create("close-icon.png", 18.f)) {
        setCloseButtonSpr(close, 1.f);
    }

    m_scroll = createPopupList({360.f, m_listHeight}, {20.f, 25.f}, "layout-list"_spr);
    m_mainLayer->addChild(m_scroll);
    rebuildList();
    return true;
}

void LayoutListPopup::rebuildList() {
    auto content = m_scroll->m_contentLayer;
    content->removeAllChildren();
    constexpr float rowHeight = 72.f;
    auto const view = m_scroll->getContentSize();
    auto const height = std::max(view.height, static_cast<float>(m_names.size()) * rowHeight);
    content->setContentSize({view.width, height});

    if (m_names.empty()) {
        auto empty = Label::create("No saved layouts", "bigFont.fnt");
        empty->setScale(.45f);
        empty->setOpacity(150);
        empty->setPosition({view.width / 2.f, height / 2.f});
        content->addChild(empty);
        content->setPosition(CCPointZero);
        return;
    }

    for (size_t index = 0; index < m_names.size(); ++index) {
        auto const& name = m_names[index];
        constexpr float y = rowHeight / 2.f;
        auto row = createListRow({view.width, rowHeight}, height - static_cast<float>(index + 1) * rowHeight);

        auto card = CCScale9Sprite::create("GJ_square02.png");
        card->setContentSize({view.width - 8.f, 64.f});
        card->setPosition({view.width / 2.f, y});
        card->setColor(name == m_activeName ? ccColor3B {38, 112, 85} : ccColor3B {38, 34, 82});
        card->setOpacity(235);
        row->addChild(card, -2);

        auto label = Label::create(name, "bigFont.fnt");
        label->setEmojiRegistry(EmojiRegistry::vanillaEmojis());
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({18.f, y + 12.f});
        label->setScale(.44f);
        label->setLimitLabelWidth(195.f, .44f, .2f);
        if (name == m_activeName) label->setColor({100, 255, 170});
        row->addChild(label);

        auto date = Label::create(savedDate(name), "chatFont.fnt");
        date->setAnchorPoint({0.f, .5f});
        date->setPosition({18.f, y - 9.f});
        date->setScale(.42f);
        date->setOpacity(150);
        row->addChild(date);

        auto applySprite = mod_icons::labeledButton(
            "apply-layout-icon.png", name == m_activeName ? "ACTIVE" : "APPLY",
            {92.f, 28.f}, 19.f, name == m_activeName ? ccColor3B {38, 112, 85} : ccColor3B {76, 52, 128}
        );
        auto apply = CCMenuItemSpriteExtra::create(applySprite, this, menu_selector(LayoutListPopup::onApply));
        apply->setPosition({285.f, y + 13.f});
        apply->setUserObject(CCString::create(name));
        row->addChild(apply);

        auto renameSprite = mod_icons::iconButton(
            "rename-icon.png", {30.f, 26.f}, 15.5f, {60, 52, 108}
        );
        auto rename = CCMenuItemSpriteExtra::create(renameSprite, this, menu_selector(LayoutListPopup::onRename));
        rename->setPosition({256.f, y - 17.f});
        rename->setUserObject(CCString::create(name));
        row->addChild(rename);

        auto copySprite = mod_icons::iconButton(
            "copy-icon.png", {30.f, 26.f}, 18.f, {60, 52, 108}
        );
        auto copy = CCMenuItemSpriteExtra::create(copySprite, this, menu_selector(LayoutListPopup::onDuplicate));
        copy->setPosition({296.f, y - 17.f});
        copy->setUserObject(CCString::create(name));
        row->addChild(copy);

        auto trashSprite = mod_icons::iconButton(
            "trash-icon.png", {30.f, 26.f}, 18.f, {116, 52, 86}
        );
        auto trash = CCMenuItemSpriteExtra::create(trashSprite, this, menu_selector(LayoutListPopup::onDelete));
        trash->setPosition({336.f, y - 17.f});
        trash->setUserObject(CCString::create(name));
        row->addChild(trash);
        content->addChild(row);
    }
    content->setPosition({0.f, view.height - height});
}

void LayoutListPopup::onApply(CCObject* sender) {
    auto name = itemName(sender);
    if (name.empty()) return;
    if (m_applyCallback) m_applyCallback(name);
    onClose(nullptr);
}

void LayoutListPopup::onRename(CCObject* sender) {
    auto oldName = itemName(sender);
    if (oldName.empty()) return;
    auto self = WeakRef<LayoutListPopup>(this);
    if (auto popup = LayoutNamePopup::create(
        [self, oldName](std::string newName) {
            auto list = self.lock();
            if (!list || !list->m_renameCallback) return;
            if (!list->m_renameCallback(oldName, newName)) {
                Notification::create("That layout name is unavailable", NotificationIcon::Warning)->show();
                return;
            }
            for (auto& name : list->m_names) if (name == oldName) name = newName;
            if (list->m_activeName == oldName) list->m_activeName = newName;
            std::ranges::sort(list->m_names);
            list->rebuildList();
        },
        "Rename layout", oldName
    )) popup->show();
}

void LayoutListPopup::onDuplicate(CCObject* sender) {
    auto sourceName = itemName(sender);
    if (sourceName.empty()) return;
    auto self = WeakRef<LayoutListPopup>(this);
    if (auto popup = LayoutNamePopup::create(
        [self, sourceName](std::string newName) {
            auto list = self.lock();
            if (!list || !list->m_duplicateCallback) return;
            if (!list->m_duplicateCallback(sourceName, newName)) {
                Notification::create("That layout name is unavailable", NotificationIcon::Warning)->show();
                return;
            }
            list->m_names.push_back(newName);
            std::ranges::sort(list->m_names);
            list->rebuildList();
        },
        "Duplicate layout", sourceName + " copy"
    )) popup->show();
}

void LayoutListPopup::onDelete(CCObject* sender) {
    auto name = itemName(sender);
    if (name.empty()) return;
    auto self = WeakRef<LayoutListPopup>(this);
    createQuickPopup(
        "Delete layout",
        "Delete the saved layout <cy>" + name + "</c>?",
        "Cancel", "Delete",
        [self, name](FLAlertLayer*, bool confirmed) {
            if (!confirmed) return;
            auto popup = self.lock();
            if (!popup) return;
            if (popup->m_deleteCallback) popup->m_deleteCallback(name);
            std::erase(popup->m_names, name);
            if (popup->m_activeName == name) popup->m_activeName.clear();
            popup->rebuildList();
        }
    );
}
}
