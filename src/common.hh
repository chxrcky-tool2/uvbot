#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <type_traits>
#include <utility>
#include <unordered_set>
#include <vector>

#include <Geode/Geode.hpp>

namespace uv {
    template <class P>
    std::filesystem::path to_std_path(P const &p) {
        if constexpr (std::is_convertible_v<P, std::filesystem::path>) {
            return std::filesystem::path(p);
        } else if constexpr (requires { p.toStdPath().unwrapOr(std::filesystem::path{}); }) {
            return p.toStdPath().unwrapOr(std::filesystem::path{});
        } else {
            return std::filesystem::path(p.string());
        }
    }

    inline std::string path_str(std::filesystem::path const &p) {
        auto s = p.u8string();
        return std::string(reinterpret_cast<const char*>(s.data()), s.size());
    }

    inline std::filesystem::path const &macro_dir() {
        static const std::filesystem::path dir = to_std_path(geode::Mod::get()->getSaveDir()) / "Macros";
        return dir;
    }

    extern std::vector<std::string> installed_conflict_mods;

    namespace gui {
        extern bool show;
        extern std::chrono::time_point<std::chrono::steady_clock> toggle_time;

        void setup(void);
        void draw(void);
    }

    namespace hacks {
        namespace cache {
            extern bool dirty;

            extern bool accuracy_fix, practice_fix;
            extern bool speedhack, speedhack_classic, lock_delta;
            extern bool hitboxes, trajectory;
            extern bool noclip, noclip_p1, noclip_p2;
            extern bool layout_mode, layout_shake, show_triggers, copy_hack;

            extern float tps, speedhack_multiplier, hitboxes_thickness;
            extern int trajectory_length;

            extern cocos2d::ccColor4F hazards, hazards_fill, solids, solids_fill;
            extern cocos2d::ccColor4F specials, specials_fill, player, player_fill;
            extern cocos2d::ccColor3B lm_bg, lm_ground, lm_line, lm_mg, lm_ee;

            void refresh(void);
            void refresh_if_dirty(void);
        }

        template <typename T = bool>
        T get(std::string id, T d) {
            return geode::Mod::get()->getSavedValue<T>(id, d);
        }

        template <typename T = bool>
        T set(std::string id, T d) {
            cache::dirty = true;
            return geode::Mod::get()->setSavedValue<T>(id, d);
        }

        namespace trajectory {
            extern bool making_trajectory, trajectory_end;

            void update(GJBaseGameLayer *gjbgl, PlayerObject *trajectory_players[2], cocos2d::CCDrawNode *trajectory_node);
        }

        namespace frame_stepper {
            extern bool on;
            extern int step_for;
        }
    }

    namespace bot {
        typedef unsigned long long frame_t;

        struct input_action {
            frame_t frame;
            unsigned char flags;
        };

        struct physic_action {
            frame_t frame;
            float x, y, rotation;
            double y_velocity;
        };

        extern std::vector<input_action> input_actions;
        extern std::vector<physic_action> physic_player_1_actions;
        extern std::vector<physic_action> physic_player_2_actions;

        enum state: int {
            none = 0,
            recording,
            playing,
        };

        extern state current_state;

        extern float record_tps;

        frame_t get_frame(void);

        void reset(void);
        void state_changed(void);
        bool button(bool held, int button, bool player_1);
        void update_input(GJBaseGameLayer *self);
        void update_physics(GJBaseGameLayer *self);

        void clear(void);
        bool save(std::string name);
        bool load(std::string name);

        namespace foreign {
            enum error {
                none = 0,
                unsupported,
                unsupported_slc_v2,
                unsupported_slc_v3,
            };

            extern std::vector<std::string> supported_exts;

            error load(std::string name);
        }
    }

    namespace practice_fix {
        #define UV_CP_FIELDS(X) \
            X(m_wasTeleported) \
            X(m_fixGravityBug) \
            X(m_reverseSync) \
            X(m_yVelocityBeforeSlope) \
            X(m_dashX) \
            X(m_dashY) \
            X(m_dashAngle) \
            X(m_dashStartTime) \
            X(m_dashRing) \
            X(m_slopeStartTime) \
            X(m_maybeLastGroundObject) \
            X(m_collisionLogTop) \
            X(m_collisionLogBottom) \
            X(m_collisionLogLeft) \
            X(m_collisionLogRight) \
            X(m_lastCollisionBottom) \
            X(m_lastCollisionTop) \
            X(m_lastCollisionLeft) \
            X(m_lastCollisionRight) \
            X(m_unk50C) \
            X(m_unk510) \
            X(m_currentSlope2) \
            X(m_preLastGroundObject) \
            X(m_slopeAngle) \
            X(m_slopeSlidingMaybeRotated) \
            X(m_quickCheckpointMode) \
            X(m_collidedObject) \
            X(m_lastGroundObject) \
            X(m_collidingWithLeft) \
            X(m_collidingWithRight) \
            X(m_maybeSavedPlayerFrame) \
            X(m_scaleXRelated2) \
            X(m_groundYVelocity) \
            X(m_yVelocityRelated) \
            X(m_scaleXRelated3) \
            X(m_scaleXRelated4) \
            X(m_scaleXRelated5) \
            X(m_isCollidingWithSlope) \
            X(m_isBallRotating) \
            X(m_unk669) \
            X(m_currentSlope3) \
            X(m_currentSlope) \
            X(unk_584) \
            X(m_collidingWithSlopeId) \
            X(m_slopeFlipGravityRelated) \
            X(m_particleSystems) \
            X(m_slopeAngleRadians) \
            X(m_rotateObjectsRelated) \
            X(m_maybeRotatedObjectsMap) \
            X(m_rotationSpeed) \
            X(m_rotateSpeed) \
            X(m_isRotating) \
            X(m_isBallRotating2) \
            X(m_speedMultiplier) \
            X(m_yStart) \
            X(m_gravity) \
            X(m_unk648) \
            X(m_gameModeChangedTime) \
            X(m_padRingRelated) \
            X(m_maybeIsFalling) \
            X(m_maybeCanRunIntoBlocks) \
            X(m_isOnGround3) \
            X(m_lastJumpTime) \
            X(m_lastFlipTime) \
            X(m_lastSpiderFlipTime) \
            X(m_unkBool5) \
            X(m_accelerationOrSpeed) \
            X(m_snapDistance) \
            X(m_ringJumpRelated) \
            X(m_ringRelatedSet) \
            X(m_objectSnappedTo) \
            X(m_streakStrokeWidth) \
            X(m_slopeRotation) \
            X(m_currentSlopeYVelocity) \
            X(m_unk3d0) \
            X(m_blackOrbRelated) \
            X(m_unk3e0) \
            X(m_unk3e1) \
            X(m_isAccelerating) \
            X(m_isCurrentSlopeTop) \
            X(m_collidedTopMinY) \
            X(m_collidedBottomMaxY) \
            X(m_collidedLeftMaxX) \
            X(m_collidedRightMinX) \
            X(m_maybeIsColliding) \
            X(m_jumpBuffered) \
            X(m_stateRingJump) \
            X(m_wasJumpBuffered) \
            X(m_wasRobotJump) \
            X(m_stateJumpBuffered) \
            X(m_stateRingJump2) \
            X(m_touchedRing) \
            X(m_touchedCustomRing) \
            X(m_touchedGravityPortal) \
            X(m_maybeTouchedBreakableBlock) \
            X(m_jumpRelatedAC2) \
            X(m_touchedPad) \
            X(m_yVelocity) \
            X(m_fallSpeed) \
            X(m_isOnSlope) \
            X(m_wasOnSlope) \
            X(m_slopeVelocity) \
            X(m_maybeUpsideDownSlope) \
            X(m_isShip) \
            X(m_isBird) \
            X(m_isBall) \
            X(m_isDart) \
            X(m_isRobot) \
            X(m_isSpider) \
            X(m_isUpsideDown) \
            X(m_isOnGround) \
            X(m_isGoingLeft) \
            X(m_isSideways) \
            X(m_isSwing) \
            X(m_reverseRelated) \
            X(m_maybeReverseSpeed) \
            X(m_maybeReverseAcceleration) \
            X(m_xVelocityRelated2) \
            X(m_isDashing) \
            X(m_unk9e8) \
            X(m_groundObjectMaterial) \
            X(m_vehicleSize) \
            X(m_playerSpeed) \
            X(m_shipRotation) \
            X(m_lastPortalPos) \
            X(m_isOnGround2) \
            X(m_lastLandTime) \
            X(m_platformerVelocityRelated) \
            X(m_maybeIsBoosted) \
            X(m_scaleXRelatedTime) \
            X(m_decreaseBoostSlide) \
            X(m_unkA29) \
            X(m_lastGroundedPos) \
            X(m_touchingRings) \
            X(m_touchedRings) \
            X(m_lastActivatedPortal) \
            X(m_hasEverJumped) \
            X(m_hasEverHitRing) \
            X(m_position) \
            X(m_isSecondPlayer) \
            X(m_unkA99) \
            X(m_totalTime) \
            X(m_isBeingSpawnedByDualPortal) \
            X(m_unkAAC) \
            X(m_unkAngle1) \
            X(m_yVelocityRelated3) \
            X(m_unk838) \
            X(m_stateOnGround) \
            X(m_stateUnk) \
            X(m_stateNoStickX) \
            X(m_stateNoStickY) \
            X(m_stateUnk2) \
            X(m_stateBoostX) \
            X(m_stateBoostY) \
            X(m_maybeStateForce2) \
            X(m_stateScale) \
            X(m_platformerXVelocity) \
            X(m_holdingRight) \
            X(m_holdingLeft) \
            X(m_leftPressedFirst) \
            X(m_scaleXRelated) \
            X(m_maybeHasStopped) \
            X(m_xVelocityRelated) \
            X(m_maybeGoingCorrectSlopeDirection) \
            X(m_isSliding) \
            X(m_maybeSlopeForce) \
            X(m_isOnIce) \
            X(m_physDeltaRelated) \
            X(m_isOnGround4) \
            X(m_maybeSlidingTime) \
            X(m_maybeSlidingStartTime) \
            X(m_changedDirectionsTime) \
            X(m_slopeEndTime) \
            X(m_isMoving) \
            X(m_platformerMovingLeft) \
            X(m_platformerMovingRight) \
            X(m_isSlidingRight) \
            X(m_maybeChangedDirectionAngle) \
            X(m_isPlatformer) \
            X(m_stateNoAutoJump) \
            X(m_stateDartSlide) \
            X(m_stateHitHead) \
            X(m_stateFlipGravity) \
            X(m_gravityMod) \
            X(m_stateForce) \
            X(m_stateForceVector) \
            X(m_affectedByForces) \
            X(m_jumpPadRelated) \
            X(m_somethingPlayerSpeedTime) \
            X(m_playerSpeedAC) \
            X(m_fixRobotJump) \
            X(m_holdingButtons) \
            X(m_isOutOfBounds) \
            X(m_fallStartY)

        template <class T>
        inline constexpr bool restorable_v = !std::is_pointer_v<std::remove_cvref_t<T>> || std::is_convertible_v<std::remove_cvref_t<T>, GameObject*>;

        struct checkpoint_data_base {};

        #define UV_CP_HOLDER(name) \
            template <class P, class = void> struct holder_##name {}; \
            template <class P> struct holder_##name<P, std::void_t<decltype(std::declval<P&>().name)>> { \
                std::remove_cvref_t<decltype(std::declval<P&>().name)> name{}; \
            };
        UV_CP_FIELDS(UV_CP_HOLDER)
        #undef UV_CP_HOLDER

        #define UV_CP_BASE(name) , holder_##name<PlayerObject>
        struct checkpoint_data : checkpoint_data_base UV_CP_FIELDS(UV_CP_BASE) {
            double rotation = 0.0;
        };
        #undef UV_CP_BASE

        void log_missing_fields(void);
        checkpoint_data from_playerobject(PlayerObject *po);
        void restore_playerobject(PlayerObject *po, checkpoint_data const &cpd);
        void expect_rotation(PlayerObject *po);
        bool take_rotation_override(PlayerObject *po);
    }
}
