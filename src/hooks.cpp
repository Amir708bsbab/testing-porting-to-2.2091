#include "Controller.hpp"

using namespace geode::prelude;
using namespace cocos2d;

namespace {

static bool isPortalObject(GameObject* object) {
    if (!object) return false;
    if (object->m_objectID == 99 || object->m_objectID == 101) return true;
    switch (static_cast<int>(object->m_objectType)) {
        case 4: case 5: case 6: case 16: case 19:
        case 26: case 27: case 33: case 41: case 42:
            return true;
        default: return false;
    }
}

static int probeMode(GameObject* object) {
    if (!object) return -1;
    switch (static_cast<int>(object->m_objectType)) {
        case 5:  return 1; case 6:  return 0; case 16: return 2;
        case 19: return 3; case 26: return 5; case 27: return 6;
        case 33: return 7; case 41: return 4; default: return -1;
    }
}

static void setProbeMode(PlayerObject* probePlayer, int targetMode) {
    if (!probePlayer) return;
    if (probePlayer->m_isShip) probePlayer->toggleFlyMode(false, true);
    if (probePlayer->m_isBall) probePlayer->toggleRollMode(false, true);
    if (probePlayer->m_isBird) probePlayer->toggleBirdMode(false, true);
    if (probePlayer->m_isSwing) probePlayer->toggleSwingMode(false, true);
    if (probePlayer->m_isDart) probePlayer->toggleDartMode(false, true);
    if (probePlayer->m_isRobot) probePlayer->toggleRobotMode(false, true);
    if (probePlayer->m_isSpider) probePlayer->toggleSpiderMode(false, true);
    switch (targetMode) {
        case 1: probePlayer->toggleFlyMode(true, true); break;
        case 2: probePlayer->toggleRollMode(true, true); break;
        case 3: probePlayer->toggleBirdMode(true, true); break;
        case 4: probePlayer->toggleSwingMode(true, true); break;
        case 5: probePlayer->toggleDartMode(true, true); break;
        case 6: probePlayer->toggleRobotMode(true, true); break;
        case 7: probePlayer->toggleSpiderMode(true, true); break;
        default: break;
    }
    probePlayer->m_isDead = false;
}

static bool safeObject(PlayerObject* player, GameObject* object) {
    if (!object) return false;
    if (isPortalObject(object) || (player && player->m_isDart && object->m_objectID == 1755)) return true;
    switch (object->m_objectType) {
        case GameObjectType::Solid: case GameObjectType::Hazard: case GameObjectType::Slope:
        case GameObjectType::AnimatedHazard: case GameObjectType::Breakable:
        case GameObjectType::YellowJumpPad: case GameObjectType::PinkJumpPad: case GameObjectType::RedJumpPad:
        case GameObjectType::GravityPad: case GameObjectType::SpiderPad:
        case GameObjectType::YellowJumpRing: case GameObjectType::PinkJumpRing: case GameObjectType::RedJumpRing:
        case GameObjectType::GreenRing: case GameObjectType::GravityRing: case GameObjectType::DropRing:
        case GameObjectType::CustomRing: case GameObjectType::DashRing: case GameObjectType::GravityDashRing:
        case GameObjectType::SpiderOrb: case GameObjectType::TeleportOrb: case GameObjectType::CollisionObject:
            return true;
        default: return false;
    }
}

static bool resetActivation(GameObject* object) {
    if (!object) return false;
    if (isPortalObject(object)) return true;
    switch (object->m_objectType) {
        case GameObjectType::YellowJumpPad: case GameObjectType::PinkJumpPad: case GameObjectType::RedJumpPad:
        case GameObjectType::GravityPad: case GameObjectType::SpiderPad:
        case GameObjectType::YellowJumpRing: case GameObjectType::PinkJumpRing: case GameObjectType::RedJumpRing:
        case GameObjectType::GreenRing: case GameObjectType::GravityRing: case GameObjectType::DropRing:
        case GameObjectType::CustomRing: case GameObjectType::DashRing: case GameObjectType::GravityDashRing:
        case GameObjectType::SpiderOrb: case GameObjectType::TeleportOrb:
            return true;
        default: return false;
    }
}

} // namespace

class $modify(FrameWindowsPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        NodeIDs::provideFor(this);
        frame_windows::Controller::get().pauseStart(PlayLayer::get());
        auto* menu = typeinfo_cast<CCMenu*>(getChildByID("left-button-menu"));
        if (!menu || menu->getChildByID("lasokar.frame-windows/settings-button")) return;
        const auto path = (Mod::get()->getResourcesDir() / "button.png").string();
        auto* sprite = CCSprite::create(path.c_str());
        if (!sprite) return;
        sprite->setScale(33.f / std::max(1.f, sprite->getContentSize().width));
        auto* button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(FrameWindowsPauseLayer::openSettings)
        );
        if (!button) return;
        button->setID("lasokar.frame-windows/settings-button");
        menu->addChild(button);
        menu->updateLayout();
    }
    void openSettings(CCObject*) {
        auto* layer = PlayLayer::get();
        if (layer && layer->m_level && layer->m_level->isPlatformer()) {
            FLAlertLayer::create("Frame Windows", "Frame Windows doesn't work in platformer mode.", "OK")->show();
            return;
        }
        geode::openSettingsPopup(Mod::get());
    }
    void onResume(CCObject* sender) { frame_windows::Controller::get().pauseEnd(PlayLayer::get()); PauseLayer::onResume(sender); }
    void onQuit(CCObject* sender) { frame_windows::Controller::get().pauseEnd(PlayLayer::get()); PauseLayer::onQuit(sender); }
    void onRestartFull(CCObject* sender) { frame_windows::Controller::get().pauseEnd(PlayLayer::get()); PauseLayer::onRestartFull(sender); }
};

class $modify(FrameWindowsPlayerObject, PlayerObject) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayerObject::playDeathEffect", Priority::First);
        (void)self.setHookPriorityPre("PlayerObject::playerDestroyed", Priority::First);
        (void)self.setHookPriorityBeforePre("PlayerObject::playDeathEffect", "absolllute.megahack");
        (void)self.setHookPriorityBeforePre("PlayerObject::playerDestroyed", "absolllute.megahack");
    }
    bool pushButton(PlayerButton button) {
        auto& c = frame_windows::Controller::get();
        if (!c.beforeJump(this, button, true)) return false;
        const bool a = PlayerObject::pushButton(button); c.afterJump(this, button, true, a); return a;
    }
    bool releaseButton(PlayerButton button) {
        auto& c = frame_windows::Controller::get();
        if (!c.beforeJump(this, button, false)) return false;
        const bool a = PlayerObject::releaseButton(button); c.afterJump(this, button, false, a); return a;
    }
    void ringJump(RingObject* object, bool skipCheck) { PlayerObject::ringJump(object, skipCheck); frame_windows::Controller::get().jumpActive(this, object); }
    void incrementJumps() { frame_windows::Controller::get().jumpActive(this, nullptr); PlayerObject::incrementJumps(); }
    void activateStreak() { auto& c = frame_windows::Controller::get(); if (c.skipGhosts(this) || c.skipPlayerFx(this)) { c.stopTrail(this); return; } PlayerObject::activateStreak(); }
    void toggleGhostEffect(GhostType type) { auto& c = frame_windows::Controller::get(); if (c.skipGhosts(this) || c.skipPlayerFx(this)) { c.stopTrail(this); return; } PlayerObject::toggleGhostEffect(type); }
    void playerDestroyed(bool p0) { auto& c = frame_windows::Controller::get(); if (c.probing() && c.isProbe(this)) { c.clearProbeHit(); m_isDead = false; return; } PlayerObject::playerDestroyed(p0); }
    void playDeathEffect() { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::playDeathEffect(); }
    void playSpawnEffect() { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::playSpawnEffect(); }
    void spawnCircle() { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::spawnCircle(); }
    void spawnDualCircle() { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::spawnDualCircle(); }
    void playBumpEffect(int objectType, GameObject* object) { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::playBumpEffect(objectType, object); }
    void playSpiderDashEffect(cocos2d::CCPoint from, cocos2d::CCPoint to) { if (frame_windows::Controller::get().skipPlayerFx(this)) return; PlayerObject::playSpiderDashEffect(from, to); }
};

class $modify(FrameWindowsRingObject, RingObject) {
    void spawnCircle() { if (frame_windows::Controller::get().disableRings()) return; RingObject::spawnCircle(); }
};

class $modify(FrameWindowsGroundLayer, GJGroundLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("GJGroundLayer::showGround", Priority::First);
        (void)self.setHookPriorityPre("GJGroundLayer::fadeInGround", Priority::First);
        (void)self.setHookPriorityPre("GJGroundLayer::fadeOutGround", Priority::First);
    }
    void showGround() { if (frame_windows::Controller::get().hideGround(this)) return; GJGroundLayer::showGround(); }
    void fadeInGround(float duration) { if (frame_windows::Controller::get().hideGround(this)) return; GJGroundLayer::fadeInGround(duration); }
    void fadeOutGround(float duration) { if (frame_windows::Controller::get().hideGround(this)) return; GJGroundLayer::fadeOutGround(duration); }
};

class $modify(FrameWindowsBaseGameLayer, GJBaseGameLayer) {
    static void onModify(auto& self) { (void)self.setHookPriorityPre("GJBaseGameLayer::updateDebugDraw", Priority::First); }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto& c = frame_windows::Controller::get(); if (!c.preButton(this, down, button, isPlayer1)) return;
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
    void update(float dt) override { GJBaseGameLayer::update(dt); frame_windows::Controller::get().afterUpdate(this); }
    void updateDebugDraw() override { if (frame_windows::Controller::get().probing()) return; GJBaseGameLayer::updateDebugDraw(); }

    int checkCollisions(PlayerObject* player, float dt, bool ignoreDamage) {
        auto& c = frame_windows::Controller::get();
        const int r = GJBaseGameLayer::checkCollisions(player, dt, ignoreDamage);
        if (!c.probing()) { auto* layer = PlayLayer::get(); if (layer && static_cast<GJBaseGameLayer*>(layer) == this) c.saveHist(layer, player); }
        return r;
    }

    // ===== OPTIMIZED: lists built ONCE per probe run, reused for all simulated frames =====
    void collisionCheckObjects(PlayerObject* player, std::vector<GameObject*>* objects, int objectCount, float dt) {
        auto& controller = frame_windows::Controller::get();
        const bool probing = controller.probing();
        if (!probing || !controller.isProbe(player)) {
            GJBaseGameLayer::collisionCheckObjects(player, objects, objectCount, dt);
            return;
        }

        static std::vector<GameObject*> filtered;
        static std::vector<GameObject*> resettable;
        static std::vector<frame_windows::ActiveState> backups;
        static bool lastProbing = false;

        // New simulation run? Rebuild the static lists once (the object types don't change mid-run).
        if (!lastProbing) {
            filtered.clear(); resettable.clear(); backups.clear();
            for (int i = 0; i < objectCount; ++i) {
                auto* object = objects->at(i);
                if (!safeObject(player, object)) continue;
                const int mode = probeMode(object);
                if (mode >= 0) {
                    if (controller.usedPortal(object)) continue;
                    if (player->getObjectRect().intersectsRect(object->getObjectRect())) {
                        setProbeMode(player, mode);
                        controller.addPortal(object);
                    }
                    continue;
                }
                const bool portal = isPortalObject(object);
                if (portal && controller.usedPortal(object)) continue;
                filtered.push_back(object);
                if (!resetActivation(object)) continue;
                auto* effect = static_cast<EffectGameObject*>(object);
                if (!effect) continue;
                resettable.push_back(effect);
                backups.push_back({ effect, effect->m_activated, effect->m_activatedByPlayer1, effect->m_activatedByPlayer2, portal });
            }
        }
        lastProbing = true;

        // Per-frame: cheap bool toggles only (no allocation, no object-count loop, no switch).
        for (auto& b : backups) {
            b.object->m_activated = false;
            b.object->m_activatedByPlayer1 = false;
            b.object->m_activatedByPlayer2 = false;
        }

        auto* const liveG1 = this->m_groundLayer;
        auto* const liveG2 = this->m_groundLayer2;
        const auto ground1State = frame_windows::GroundState::capture(liveG1);
        const auto ground2State = frame_windows::GroundState::capture(liveG2);
        const auto gameState = frame_windows::StateBackup::capture(this->m_gameState);
        const bool hideGroundState = this->m_hideGround;

        auto* const livePlayLayer = PlayLayer::get();
        auto* const liveObjects = (livePlayLayer && static_cast<GJBaseGameLayer*>(livePlayLayer) == this) ? livePlayLayer->m_objectLayer : nullptr;
        const auto objectPos = liveObjects ? liveObjects->getPosition() : cocos2d::CCPoint{0.f, 0.f};
        const float objectScaleX = liveObjects ? liveObjects->getScaleX() : 1.f;
        const float objectScaleY = liveObjects ? liveObjects->getScaleY() : 1.f;
        const float objectAngle = liveObjects ? liveObjects->getRotation() : 0.f;
        const bool objectLayerVisible = liveObjects ? liveObjects->isVisible() : true;

        auto* const g1 = controller.probeG1();
        auto* const g2 = controller.probeG2();
        if (g1) this->m_groundLayer = g1;
        if (g2) this->m_groundLayer2 = g2;

        controller.clearProbeHit();
        GJBaseGameLayer::collisionCheckObjects(player, &filtered, static_cast<int>(filtered.size()), dt);
        controller.clearProbeHit();

        this->m_groundLayer = liveG1;
        this->m_groundLayer2 = liveG2;
        ground1State.restore();
        ground2State.restore();
        gameState.restore(this->m_gameState);
        this->m_hideGround = hideGroundState;
        if (liveObjects) {
            liveObjects->setPosition(objectPos);
            liveObjects->setScaleX(objectScaleX);
            liveObjects->setScaleY(objectScaleY);
            liveObjects->setRotation(objectAngle);
            liveObjects->setVisible(objectLayerVisible);
        }

        // Restore flags + drop portals that got used this frame from the cached lists.
        for (size_t k = 0; k < backups.size(); ) {
            auto* obj = backups[k].object;
            const bool portal = backups[k].portal;
            const bool used = obj->m_activated || obj->m_activatedByPlayer1 || obj->m_activatedByPlayer2;
            if (portal && used) controller.addPortal(obj);
            obj->m_activated = backups[k].activated;
            obj->m_activatedByPlayer1 = backups[k].p1;
            obj->m_activatedByPlayer2 = backups[k].p2;
            if (portal && controller.usedPortal(obj)) {
                for (size_t f = 0; f < filtered.size(); ++f) if (filtered[f] == obj) { filtered.erase(filtered.begin() + f); break; }
                for (size_t r = 0; r < resettable.size(); ++r) if (resettable[r] == obj) { resettable.erase(resettable.begin() + r); break; }
                backups.erase(backups.begin() + k);
            } else {
                ++k;
            }
        }
    }

    void gameEventTriggered(GJGameEvent event, int material, int playerID) { if (frame_windows::Controller::get().probing()) return; GJBaseGameLayer::gameEventTriggered(event, material, playerID); }
    void playExitDualEffect(PlayerObject* player) { auto& c = frame_windows::Controller::get(); if (c.probing() && c.isProbe(player)) return; GJBaseGameLayer::playExitDualEffect(player); }
    void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration, int displacement, bool flash, float opacity) { if (frame_windows::Controller::get().probing()) return; GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity); }
    void shakeCamera(float duration, float strength, float interval) { auto& c = frame_windows::Controller::get(); if (c.skipFx(this)) return; GJBaseGameLayer::shakeCamera(duration, strength, interval); }
    cocos2d::CCParticleSystemQuad* spawnParticle(char const* plist, int zOrder, cocos2d::tCCPositionType positionType, cocos2d::CCPoint position) {
        auto* particle = GJBaseGameLayer::spawnParticle(plist, zOrder, positionType, position);
        if (particle && frame_windows::Controller::get().skipFx(this)) { particle->setVisible(false); particle->stopSystem(); }
        return particle;
    }
    void processCommands(float dt, bool isHalfTick, bool isLastTick) { auto& c = frame_windows::Controller::get(); c.preCommands(this); GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick); c.postCommands(this, dt); }
};

class $modify(FrameWindowsPlayLayer, PlayLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::First);
        (void)self.setHookPriorityPre("PlayLayer::toggleGroundVisibility", Priority::First);
        (void)self.setHookPriorityBeforePre("PlayLayer::destroyPlayer", "absolllute.megahack");
    }
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        auto& c = frame_windows::Controller::get(); const bool ns = c.makingSandbox(); if (ns) c.setSandbox(this);
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        if (ns) { this->setVisible(false); return true; }
        c.startLevel(this); return true;
    }
    void playGravityEffect(bool flip) override { if (frame_windows::Controller::get().probing()) return; PlayLayer::playGravityEffect(flip); }
    void toggleGroundVisibility(bool visible) override { if (frame_windows::Controller::get().probing()) return; PlayLayer::toggleGroundVisibility(visible); }
    void spawnCircle() { if (frame_windows::Controller::get().probing()) return; PlayLayer::spawnCircle(); }
    void playEndAnimationToPos(CCPoint position) { if (frame_windows::Controller::get().probing()) return; PlayLayer::playEndAnimationToPos(position); }
    void destroyPlayer(PlayerObject* player, GameObject* object) override {
        auto& c = frame_windows::Controller::get();
        if (c.probing() && c.isProbe(player)) { c.probeDeath(player, object); return; }
        if (c.blockDeath(this, player)) return;
        const bool br = c.runningBatch(this); if (br && c.batchDead(this)) return;
        const bool cl = c.claimDeath(this, player); PlayLayer::destroyPlayer(player, object);
        if (cl && c.confirmDeath(this, player)) { if (br && (c.isClone(player) || c.isSandbox(this))) c.markDeath(this, object); else c.handleDeath(this, object); }
    }
    void updateAttempts() { if (frame_windows::Controller::get().skipAttempts(this)) return; PlayLayer::updateAttempts(); }
    void resetLevel() override { auto& c = frame_windows::Controller::get(); if (c.probing()) return; const bool i = c.internalReset(); c.beforeReset(this); PlayLayer::resetLevel(); c.onReset(this, i); }
    void resetLevelFromStart() { auto& c = frame_windows::Controller::get(); if (c.probing()) return; const bool i = c.internalReset(); c.beforeReset(this); PlayLayer::resetLevelFromStart(); c.onReset(this, i); }
    void postUpdate(float dt) override { auto& c = frame_windows::Controller::get(); if (!c.batching()) PlayLayer::postUpdate(dt); c.afterTick(this); }
    void levelComplete() { auto& c = frame_windows::Controller::get(); if (c.probing()) { c.probeDone(); return; } if (c.completeLevel(this)) PlayLayer::levelComplete(); }
    void pauseGame(bool unfocused) { frame_windows::Controller::get().pauseStart(this); PlayLayer::pauseGame(unfocused); }
    void resume() { frame_windows::Controller::get().pauseEnd(this); PlayLayer::resume(); }
    void onQuit() { frame_windows::Controller::get().onQuit(this); PlayLayer::onQuit(); }
    void onExit() override { frame_windows::Controller::get().onExit(this); PlayLayer::onExit(); }
}; 
