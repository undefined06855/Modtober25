#include "GJGarageLayer.hpp"
#include "../FunnySpriteManager.hpp"

namespace {
bool isMorphEnabledForType(IconType type) {
    auto mod = geode::Mod::get();
    switch (type) {
        case IconType::Cube: return mod->getSettingValue<bool>("cube");
        case IconType::Ship: return mod->getSettingValue<bool>("ship");
        case IconType::Ball: return mod->getSettingValue<bool>("ball");
        case IconType::Ufo: return mod->getSettingValue<bool>("ufo");
        case IconType::Wave: return mod->getSettingValue<bool>("wave");
        case IconType::Robot: return mod->getSettingValue<bool>("robot");
        case IconType::Spider: return mod->getSettingValue<bool>("spider");
        case IconType::Swing: return mod->getSettingValue<bool>("swing");
        case IconType::Jetpack: return mod->getSettingValue<bool>("ship");
        default: return true;
    }
}
}

bool HookedGJGarageLayer::init() {
    auto fields = m_fields.self();
    fields->m_initializing = true;
    if (!GJGarageLayer::init()) return false;
    fields->m_initializing = false;

    // set m_iconPages to set the start pages for each tab
    auto& fsm = FunnySpriteManager::get();
    for (IconType type = IconType::Cube; type <= IconType::Jetpack; type = (IconType)(fmt::underlying(type) + 1)) {
        m_iconPages[type] = defaultPageForIconType(type);
        geode::log::debug("icon page for type {}: {}", fmt::underlying(type), m_iconPages[type]);
    }

    auto winWidth = cocos2d::CCDirector::get()->getWinSize().width;

    // still not entirely sure why this is needed but
    auto wrap = cocos2d::CCNode::create();
    wrap->setID("funny-sprite-wrap"_spr);
    wrap->setPosition({ winWidth / 2.f, 235.f });
    wrap->setScale(1.5f);
    addChild(wrap);

    auto player = FunnySprite::create();
    player->setID("funny-sprite"_spr);
    auto iconType = (FunnySpriteGamemode)GameManager::get()->m_playerIconType;
    player->updateForGamemode(iconType);
    player->addLimbs(iconType);

    wrap->addChild(player);
    fields->m_player = player;

    auto player2 = getChildByID("player2-icon");
    if (player2) player2->setVisible(false);

    // just in case some mod sets icons outside of gjgaragelayer onSelect
    fsm.updateRenderedSprites();

    // Respect per-gamemode morph settings in the icon kit preview
    updatePreviewVisibility();

    return true;
}

int HookedGJGarageLayer::defaultPageForIconType(IconType type) {
    auto& fsm = FunnySpriteManager::get();

    // loop through all pages in the tab and see if the current icon is on
    // that tab
    bool found = false;

    auto& currentIcon = fsm.m_icon[type];
    for (int i = 0; i < GameManager::get()->countForType(type); i++) {
        auto& icon = fsm.m_iconsForIconType[type][i];
        if (icon.m_index == currentIcon.m_index && icon.m_type == currentIcon.m_iconType) {
            // yeah we got it
            geode::log::debug("default page for icon type {}: {} ({})", fmt::underlying(type), (i+1) / 36, m_fields->m_initializing ? "init" : "");
            return (i+1) / 36;
        }
    }

    geode::log::warn("did not find page for type {}!", fmt::underlying(type));
    return 0;
}

void HookedGJGarageLayer::setupPage(int page, IconType type) {
    auto fields = m_fields.self();
    if (fields->m_initializing) {
        page = defaultPageForIconType(type);
    }

    geode::log::debug("setting up page {} for icon type {}", page, fmt::underlying(type));

    m_currentIcon = nullptr; // fixes a crash
    GJGarageLayer::setupPage(page, type);

    // Keep the preview in sync with the current tab's morph setting
    updatePreviewVisibility();

    // Also refresh the FunnySprite to the current tab so the morph (when enabled)
    // matches the selected icon for this gamemode.
    if (fields->m_player && type <= IconType::Jetpack) {
        fields->m_player->updateForGamemode(FunnySpriteGamemode::Cube);
        fields->m_player->animateToGamemode((FunnySpriteGamemode)type);
        fields->m_player->addLimbs((FunnySpriteGamemode)type);
    }

    if (type > IconType::Jetpack) return;

    // set up cursor for currently selected icon
    // normally done in gjgaragelayer getItems i believe but we dont call orig
    // there so it all works out

    auto& fsm = FunnySpriteManager::get();

    if (!fsm.m_icon.contains(type)) return;

    auto& selectedIcon = fsm.m_icon[type];

    m_cursor1->setVisible(false);

    for (auto btn : geode::cocos::CCArrayExt<CCMenuItemSpriteExtra*>(fields->m_lastItemsFetched)) {
        if (!btn->getParent()) return;

        auto index = btn->getTag();
        auto iconType = btn->m_iconType;
        if (index == selectedIcon.m_index && iconType == selectedIcon.m_iconType) {
            // this is the selected icon!
            auto pos = btn->getParent()->convertToWorldSpace(btn->getPosition());
            m_cursor1->setVisible(true);
            m_cursor1->setPosition(pos);
            return;
        }
    }
}

cocos2d::CCArray* HookedGJGarageLayer::getItems(int count, int page, IconType type, int current) {
    auto& fsm = FunnySpriteManager::get();

    if (type > IconType::Jetpack) {
        return GJGarageLayer::getItems(fsm.realCountForType(type), page, type, current);
    }

    int offset = page * 36;
    auto ret = cocos2d::CCArray::createWithCapacity(36);
    auto& icons = fsm.m_iconsForIconType[type];
    for (int i = offset; i < offset + 36; i++) {
        if (i >= icons.size()) break;
        auto icon = fsm.getIcon(icons[i], this);
        ret->addObject(icon);
    }

    m_fields->m_lastItemsFetched = ret;

    return ret;
}

void HookedGJGarageLayer::onSelect(cocos2d::CCObject* sender) {
    auto cast = static_cast<CCMenuItemSpriteExtra*>(sender);
    auto fields = m_fields.self();

    if (m_iconType > IconType::Jetpack) {
        GJGarageLayer::onSelect(sender);
        return;
    }

    if (cast->getUserObject("hiimjustin000.more_icons/name")) {
        // more icons icon
        GJGarageLayer::onSelect(sender);
        FunnySpriteManager::get().updateRenderedSprites();
        fields->m_player->updateForGamemode(FunnySpriteGamemode::Cube);
        fields->m_player->animateToGamemode((FunnySpriteGamemode)m_iconType);
        fields->m_player->addLimbs((FunnySpriteGamemode)m_iconType);
        updatePreviewVisibility();
        return;
    }

    if (!GameManager::get()->isIconUnlocked(cast->getTag(), cast->m_iconType)) {
        auto unlock = GameManager::get()->iconTypeToUnlockType(cast->m_iconType);
        showUnlockPopup(cast->getTag(), unlock);
        return;
    }

    auto& fsm = FunnySpriteManager::get();

    fsm.m_icon[m_iconType] = IconChoiceInfo{
        .m_index = cast->getTag(),
        .m_iconType = cast->m_iconType
    };

    // update sprites
    fsm.updateRenderedSprites();
    fsm.saveIconChoice();

    fields->m_player->updateForGamemode(FunnySpriteGamemode::Cube);
    fields->m_player->animateToGamemode((FunnySpriteGamemode)m_iconType);
    fields->m_player->addLimbs((FunnySpriteGamemode)m_iconType);

    GameManager::get()->m_playerIconType = m_iconType;

    auto pos = cast->getParent()->convertToWorldSpace(cast->getPosition());
    m_cursor1->setVisible(true);
    m_cursor1->setPosition(pos);

    updatePreviewVisibility();
}

void HookedGJGarageLayer::onBack(cocos2d::CCObject* sender) {
    auto& fsm = FunnySpriteManager::get();
    fsm.updateRenderedSprites();
    fsm.saveIconChoice();
    GJGarageLayer::onBack(sender);
}

void HookedGJGarageLayer::updateLimbs() {
    auto player = m_fields->m_player;
    if (player) player->addLimbs(player->m_currentGamemode);
}

void HookedGJGarageLayer::updatePreviewVisibility() {
    auto fields = m_fields.self();
    if (!fields->m_player) return;

    // When morphing is disabled for the currently selected gamemode tab,
    // show Geometry Dash's own player preview instead of the warped FunnySprite.
    bool morph = isMorphEnabledForType(m_iconType);

    fields->m_player->setVisible(morph);
    if (auto wrap = getChildByID("funny-sprite-wrap"_spr)) {
        wrap->setVisible(morph);
    }

    if (m_playerObject) {
        m_playerObject->setVisible(!morph);
    }
}
