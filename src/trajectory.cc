#include <Geode/Geode.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include "common.hh"

namespace uv::hacks::trajectory {
    bool making_trajectory = false;
    bool trajectory_end = false;

    namespace {
        void polygon_from_rect(cocos2d::CCRect const &r, cocos2d::CCPoint out[4]) {
            out[0] = cocos2d::CCPoint(r.getMinX(), r.getMinY());
            out[1] = cocos2d::CCPoint(r.getMaxX(), r.getMinY());
            out[2] = cocos2d::CCPoint(r.getMaxX(), r.getMaxY());
            out[3] = cocos2d::CCPoint(r.getMinX(), r.getMaxY());
        }
    }

    static void update_player(GJBaseGameLayer *gjbgl, PlayerObject *player, cocos2d::CCDrawNode *node, bool hold) {
        float delta = 60.0f / uv::hacks::cache::tps;

        if (hold) player->pushButton(PlayerButton::Jump);
        else player->releaseButton(PlayerButton::Jump);

        cocos2d::CCRect box = player->getObjectRect();
        OBB2D *oriented_box = nullptr;

        int length = uv::hacks::cache::trajectory_length;
        float thickness = uv::hacks::cache::hitboxes_thickness;
        cocos2d::ccColor4F segment_color = uv::hacks::cache::player;

        for (int i = 0; i < length; i++) {
            cocos2d::CCPoint previous = player->getPosition();

            player->m_collisionLogTop->removeAllObjects();
            player->m_collisionLogBottom->removeAllObjects();
            player->m_collisionLogLeft->removeAllObjects();
            player->m_collisionLogRight->removeAllObjects();

            gjbgl->checkCollisions(player, delta, false);

            box = player->getObjectRect();
            oriented_box = player->getOrientedBox();

            if (trajectory_end) {
                player->updatePlayerScale();
                trajectory_end = false;
                break;
            }

            player->update(delta);
            player->updateRotation(delta);
            player->updatePlayerScale();

            cocos2d::CCPoint current = player->getPosition();

            node->drawSegment(previous, current, thickness, segment_color);
        }

        const cocos2d::ccColor4F blank {0.0f, 0.0f, 0.0f, 0.0f};
        const cocos2d::ccColor4F yellow {1.0f, 1.0f, 0.0f, 1.0f};

        cocos2d::CCPoint polygon[4];
        polygon_from_rect(box, polygon);
        node->drawPolygon(polygon, 4, blank, 1, yellow);

        if (oriented_box) {
            cocos2d::CCPoint polygon_2[4] = {
                oriented_box->m_corners[0],
                oriented_box->m_corners[1],
                oriented_box->m_corners[2],
                oriented_box->m_corners[3],
            };
            node->drawPolygon(polygon_2, 4, blank, 1, yellow);
        }
    }

    void update(GJBaseGameLayer *gjbgl, PlayerObject *trajectory_players[2], cocos2d::CCDrawNode *trajectory_node) {
        making_trajectory = true;
        update_player(gjbgl, trajectory_players[0], trajectory_node, false);
        update_player(gjbgl, trajectory_players[1], trajectory_node, true);
        making_trajectory = false;
    }
}

class $modify(GJBaseGameLayer) {
    struct Fields {
        PlayerObject *trajectory_players[2] = { nullptr, nullptr };
        cocos2d::CCDrawNode *trajectory_node = nullptr;
    };

    bool canBeActivatedByPlayer(PlayerObject *p0, EffectGameObject *p1) {
        if (uv::hacks::trajectory::making_trajectory) {
            return false;
        }
        return GJBaseGameLayer::canBeActivatedByPlayer(p0, p1);
    }

    void playerTouchedRing(PlayerObject *p0, RingObject *p1) {
        if (!uv::hacks::trajectory::making_trajectory) GJBaseGameLayer::playerTouchedRing(p0, p1);
    }

    void playerTouchedTrigger(PlayerObject *player, EffectGameObject *p1) {
        if (!uv::hacks::trajectory::making_trajectory) GJBaseGameLayer::playerTouchedTrigger(player, p1);
    }

    void collisionCheckObjects(PlayerObject *p0, std::vector<GameObject*> *objects, int p2, float p3) {
        if (uv::hacks::trajectory::making_trajectory) {
            std::vector<GameObject*> to_reenable;

            for (GameObject *obj : *objects) {
                if (!obj) continue;

                switch (obj->m_objectType) {
                case GameObjectType::Collectible:
                case GameObjectType::UserCoin:
                case GameObjectType::SecretCoin: {
                    if (obj->m_isDisabled || obj->m_isDisabled2) break;

                    to_reenable.push_back(obj);
                    obj->m_isDisabled = true;
                    obj->m_isDisabled2 = true;
                } break;
                default:
                    break;
                }
            }

            GJBaseGameLayer::collisionCheckObjects(p0, objects, p2, p3);

            for (GameObject *obj : to_reenable) {
                if (!obj) continue;

                obj->m_isDisabled = false;
                obj->m_isDisabled2 = false;
            }
        } else GJBaseGameLayer::collisionCheckObjects(p0, objects, p2, p3);
    }

    void activateSFXTrigger(SFXTriggerGameObject *p0) {
        if (!uv::hacks::trajectory::making_trajectory) GJBaseGameLayer::activateSFXTrigger(p0);
    }

    void activateSongEditTrigger(SongTriggerGameObject *p0) {
        if (!uv::hacks::trajectory::making_trajectory) GJBaseGameLayer::activateSongEditTrigger(p0);
    }

    void update(float dt) {
        GJBaseGameLayer::update(dt);

        if (!PlayLayer::get() || !uv::hacks::cache::trajectory) return;
        if (!this->m_player1 || !this->m_debugDrawNode || !this->m_debugDrawNode->getParent()) return;

        if (!m_fields->trajectory_players[0] || !m_fields->trajectory_players[1] || !m_fields->trajectory_node) {
            m_fields->trajectory_players[0] = PlayerObject::create(1, 1, this, this, true);
            m_fields->trajectory_players[1] = PlayerObject::create(1, 1, this, this, true);
            m_fields->trajectory_node = cocos2d::CCDrawNode::create();

            m_fields->trajectory_players[0]->setVisible(false);
            m_fields->trajectory_players[1]->setVisible(false);
            m_fields->trajectory_node->setVisible(true);

            cocos2d::_ccBlendFunc blendFunc;
            blendFunc.src = GL_SRC_ALPHA;
            blendFunc.dst = GL_ONE_MINUS_SRC_ALPHA;

            m_fields->trajectory_node->setBlendFunc(blendFunc);

            this->m_objectLayer->addChild(m_fields->trajectory_players[0]);
            this->m_objectLayer->addChild(m_fields->trajectory_players[1]);
            this->m_debugDrawNode->getParent()->addChild(m_fields->trajectory_node, 1402, -9998);
        }

        auto copy_player = [](PlayerObject *a, PlayerObject *b) {
            a->copyAttributes(b);
            a->setRotation(b->getRotation());
            a->m_yVelocity = b->m_yVelocity;
            a->m_isCollidingWithSlope = b->m_isCollidingWithSlope;
            a->m_isOnGround = b->m_isOnGround;
            a->m_isOnGround2 = b->m_isOnGround2;
            a->m_isOnGround3 = b->m_isOnGround3;
            a->m_isOnGround4 = b->m_isOnGround4;
            a->m_isOnSlope = b->m_isOnSlope;
        };

        m_fields->trajectory_node->clear();

        copy_player(m_fields->trajectory_players[0], this->m_player1);
        copy_player(m_fields->trajectory_players[1], this->m_player1);

        uv::hacks::trajectory::update(this, m_fields->trajectory_players, m_fields->trajectory_node);

        if (this->m_player2) {
            copy_player(m_fields->trajectory_players[0], this->m_player2);
            copy_player(m_fields->trajectory_players[1], this->m_player2);

            uv::hacks::trajectory::update(this, m_fields->trajectory_players, m_fields->trajectory_node);
        }
    }
};

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject *po, GameObject *go) {
        if (uv::hacks::trajectory::making_trajectory) {
            uv::hacks::trajectory::trajectory_end = true;
            return;
        }

        bool let_him_live = uv::hacks::cache::noclip || (uv::hacks::cache::noclip_p1 && po == this->m_player1) || (uv::hacks::cache::noclip_p2 && po == this->m_player2);
        if (!let_him_live) PlayLayer::destroyPlayer(po, go);
    }

    void updateProgressbar(void) {
        PlayLayer::updateProgressbar();

        if (!this->m_debugDrawNode || !this->m_debugDrawNode->getParent()) return;
        cocos2d::CCNode *trajectory_node = this->m_debugDrawNode->getParent()->getChildByTag(-9998);
        if (trajectory_node) trajectory_node->setVisible(uv::hacks::cache::hitboxes && uv::hacks::cache::trajectory);
    }
};

class $modify(PlayerObject) {
    void playSpiderDashEffect(cocos2d::CCPoint p0, cocos2d::CCPoint p1) {
        if (!uv::hacks::trajectory::making_trajectory) PlayerObject::playSpiderDashEffect(p0, p1);
    }
};
