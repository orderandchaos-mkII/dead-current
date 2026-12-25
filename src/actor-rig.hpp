#pragma once
#include "game.hpp"

namespace dc {
// Client-side third-person locomotion & rigging state for every human actor
// (remote players, Flood Authority militia, and Rival Scavengers).
// Combines Quake III's CG_PlayerAngles / CG_SwingAngles 3-tier yaw split
// with Arma-style staged stance transitions, turn-in-place step pivots,
// distance-locked stride phase, and prone terrain-slope alignment.
struct ActorRig {
    bool active = false;
    Vec lastPos{};
    float headYaw = 0;      // instant aim yaw (a.yaw)
    float torsoYaw = 0;     // trails headYaw with swingTolerance / clampTolerance
    float legsYaw = 0;      // aligns to 8-way velocity while moving; turn-in-place when still
    bool torsoSwinging = false;
    bool legsSwinging = false;

    // Distance-integrated gait phase [0, 1) — eliminates foot skating on players & AI.
    float stridePhase = 0;
    float sighted = 0;
    float speed = 0;        // smoothed horizontal speed (m/s)
    float moveForward = 1;  // local velocity projected onto legs forward [-1, 1]
    float moveRight = 0;    // local velocity projected onto legs right [-1, 1]
    float leanForward = 0;  // speed/acceleration forward trunk lean [0, 1]
    float leanBank = 0;     // cornering / lateral strafe bank [-1, 1]

    // Arma-style staged stance state: Stand (0) <-> Crouch (1) <-> Prone (2).
    // Going Stand <-> Prone routes through Crouch so knees/hands stage naturally.
    float crouch = 0;       // continuous [0, 1]
    float prone = 0;        // continuous [0, 1]
    float dropPulse = 0;    // [0, 1] mid-transition bell for knee-drop & support hand reach

    // Turn-in-place pivot state (standing/crouching step, or chest-anchored prone scoot).
    float turnPhase = 0;    // [0, 1]
    float turnSide = 1;     // +1 clockwise / right, -1 counter-clockwise / left
    float turnAmp = 0;      // [0, 1]

    // Terrain normal alignment when prone (keeps chest & boots conformed to ramps/hills).
    float slopePitch = 0;
    float slopeRoll = 0;
    float lean = 0; // smoothed lateral lean (metres) for players & peeking AI

    void reset() { *this = {}; }

    // Quake III CG_SwingAngles (code/cgame/cg_players.c):
    // Deadzone hysteresis (swingTol), hard twist limit (clampTol), and scaled catch-up rate.
    static void swingAngles(float destination, float swingTol, float clampTol, float rate,
                            float dt, float &angle, bool &swinging) {
        if (!swinging) {
            const float diff = std::remainder(angle - destination, 2 * pi);
            if (std::abs(diff) > swingTol) swinging = true;
        }
        if (!swinging) return;
        float swing = std::remainder(destination - angle, 2 * pi);
        if (swing > clampTol)
            angle = std::remainder(destination - (clampTol - swingTol * .5f), 2 * pi);
        else if (swing < -clampTol)
            angle = std::remainder(destination + (clampTol - swingTol * .5f), 2 * pi);
        swing = std::remainder(destination - angle, 2 * pi);
        const float mag = std::abs(swing);
        const float scale = mag < swingTol ? .55f : mag < swingTol * 2.f ? 1.f : 1.9f;
        const float step = rate * scale * dt;
        if (step >= mag) {
            angle = std::remainder(destination, 2 * pi);
            swinging = false;
        } else {
            angle = std::remainder(angle + (swing > 0 ? step : -step), 2 * pi);
        }
    }

    float legsYawDelta() const { return std::remainder(legsYaw - torsoYaw, 2 * pi); }
    float headYawDelta() const { return std::remainder(headYaw - torsoYaw, 2 * pi); }

    void update(const Actor &a, WorldState bits, float dt) {
        if (a.hp <= 0 || a.faction == 2 || a.fall.active()) {
            reset();
            return;
        }
        if (dt <= 0 || !std::isfinite(dt)) return;
        const float dtClamped = std::min(dt, .12f);
        auto approach = [dtClamped](float &v, float goal, float k) {
            v += (goal - v) * (1.f - std::exp(-dtClamped * k));
            if (std::abs(v - goal) < .0002f) v = goal;
        };

        if (!active || dist(a.pos, lastPos) > 4.f) {
            active = true;
            lastPos = a.pos;
            headYaw = torsoYaw = legsYaw = a.yaw;
            torsoSwinging = legsSwinging = false;
            crouch = a.pose == 2 ? 0.f : a.crouch();
            sighted = a.weapon.raised ? 1.f : 0.f;
            prone = a.pose == 2 ? 1.f : 0.f;
            dropPulse = 0;
            speed = a.speed;
            stridePhase = (a.braced || a.creeping() || a.limp) ? a.stride / 64.f : 0.f;
            turnAmp = 0;
            slopePitch = slopeRoll = 0;
            lean = a.lean;
            return;
        }

        const Vec delta = a.pos - lastPos;
        approach(sighted,a.weapon.raised?1.f:0.f,19.f);
        lastPos = a.pos;
        const float moved = delta.len();
        const float instSpeed = moved > 1e-4f ? std::min(moved / dtClamped, 9.f) : a.speed;
        const float prevSpeed = speed;
        approach(speed, instSpeed, instSpeed > speed ? 14.f : 11.f);

        // Staged stance transition (Arma Erc <-> Knl <-> Pne).
        const float proneGoal = a.pose == 2 ? 1.f : 0.f;
        const float crouchGoal = a.pose == 2 ? 0.f : a.crouch();
        if (proneGoal > .5f) {
            // Stand -> Crouch knee-drop first, then extend into prone.
            if (prone < .18f && crouch < .72f) {
                approach(crouch, 1.f, 11.f);
                approach(prone, .22f, 5.5f);
            } else {
                approach(prone, 1.f, 6.2f);
                approach(crouch, 0.f, 7.5f);
            }
        } else if (prone > .15f) {
            // Prone -> Crouch support-hand push-up before standing.
            approach(prone, 0.f, 6.8f);
            approach(crouch, std::max(crouchGoal, .85f), 9.5f);
        } else {
            approach(prone, 0.f, 10.f);
            approach(crouch, crouchGoal, crouchGoal > crouch ? 10.f : 8.5f);
        }
        const float cBell = 4.f * crouch * (1.f - crouch);
        const float pBell = 4.f * prone * (1.f - prone);
        approach(dropPulse, std::max(cBell * .65f, pBell), 16.f);

        // Distance-integrated gait phase for every human actor (players + militia + scavs).
        const float sprintT = clamp((speed - 3.6f) / 2.4f, 0.f, 1.f);
        const float cycle = prone > .5f   ? .94f
                          : crouch > .5f  ? 1.04f
                          : a.creeping()  ? a.strideLength()
                                          : 1.38f + .84f * sprintT * sprintT * (3.f - 2.f * sprintT);
        const float travel = moved > 1e-4f ? moved : a.speed * dtClamped;
        if (travel > 1e-5f) stridePhase = std::fmod(stridePhase + travel / cycle, 1.f);
        if (a.braced || a.creeping() || a.limp) {
            const float targetPhase = a.stride / 64.f;
            float err = targetPhase - stridePhase;
            if (err > .5f) err -= 1.f;
            if (err < -.5f) err += 1.f;
            stridePhase = std::fmod(stridePhase + err * (1.f - std::exp(-dtClamped * 14.f)) + 1.f, 1.f);
        }

        // Quake III 3-tier yaw split + Arma turn-in-place pivot.
        const float prevTorso = torsoYaw;
        headYaw = a.yaw;
        const bool moving = speed > .24f;
        const bool combat = a.braced || a.swing.frame > 0 || a.laser || a.weapon.raised;
        if (moving) {
            Vec dir = moved > 1e-4f ? delta * (1.f / moved) : front(a.yaw + a.bearing * (pi / 127.f));
            const float moveYaw = std::atan2(dir.x, -dir.z);
            float rel = std::remainder(moveYaw - a.yaw, 2 * pi);
            // Q3 movementOffsets rule: backpedaling reverses legs rather than twisting 180 deg.
            float legsGoal = a.yaw;
            if (prone > .5f) {
                legsGoal = a.yaw + clamp(rel * .35f, -.38f, .38f);
            } else if (std::abs(rel) > 1.92f) {
                const float backRel = std::remainder(rel + pi, 2 * pi);
                legsGoal = a.yaw + clamp(backRel * .65f, -.72f, .72f);
            } else {
                legsGoal = a.yaw + clamp(rel * .72f, -.78f, .78f);
            }
            // Torso snaps quickly toward aim while running/fighting.
            swingAngles(headYaw, combat ? .08f : .18f, .48f, combat ? 10.f : 7.5f, dtClamped, torsoYaw, torsoSwinging);
            swingAngles(legsGoal, .06f, .82f, prone > .5f ? 3.8f : 8.5f, dtClamped, legsYaw, legsSwinging);
            const Vec lf = front(legsYaw), lr = right(legsYaw);
            approach(moveForward, clamp(dir.x * lf.x + dir.z * lf.z, -1.f, 1.f), 14.f);
            approach(moveRight, clamp(dir.x * lr.x + dir.z * lr.z, -1.f, 1.f), 14.f);
            approach(turnAmp, 0.f, 12.f);
        } else {
            // Stationary: <18 deg head only, <40 deg torso follows, >40 deg legs step/scoot to catch up.
            const float torsoTol = combat ? .14f : .31f;
            const float legsTol = prone > .5f ? .32f : .40f;
            swingAngles(headYaw, torsoTol, .68f, combat ? 8.f : 4.8f, dtClamped, torsoYaw, torsoSwinging);
            swingAngles(torsoYaw, legsTol, .84f, prone > .5f ? 2.5f : 4.4f, dtClamped, legsYaw, legsSwinging);
            approach(moveForward, 1.f, 8.f);
            approach(moveRight, 0.f, 8.f);
            if (legsSwinging) {
                const float diff = std::remainder(torsoYaw - legsYaw, 2 * pi);
                turnSide = diff >= 0 ? 1.f : -1.f;
                turnPhase = std::fmod(turnPhase + dtClamped * (prone > .5f ? 1.95f : 2.85f), 1.f);
                approach(turnAmp, clamp(std::abs(diff) / .45f, .35f, 1.f), 16.f);
            } else {
                approach(turnAmp, 0.f, 11.f);
            }
        }

        // Forward run lean & cornering bank.
        const float accelFwd = clamp((speed - prevSpeed) / std::max(.005f, dtClamped) * .08f, -.25f, .35f);
        const float runLean = clamp((speed - 2.6f) / 3.4f, 0.f, 1.f) * std::max(0.f, moveForward);
        approach(leanForward, clamp((runLean + accelFwd * .45f) * (1.f - prone), 0.f, 1.f), 9.f);
        const float yawRate = std::remainder(torsoYaw - prevTorso, 2 * pi) / dtClamped;
        const float bankGoal = clamp((moveRight * .55f + clamp(yawRate * .14f, -.65f, .65f)) *
                                     clamp(speed / 4.2f, 0.f, 1.f) * (1.f - prone),
                                     -1.f, 1.f);
        approach(leanBank, bankGoal, 9.f);
        approach(lean, a.lean, 16.f);

        // Terrain slope alignment for prone posture.
        if (prone > .04f) {
            const Vec fwd = front(legsYaw), rgt = right(legsYaw);
            const float hFront = elevation(a.pos + fwd * .42f, bits);
            const float hBack = elevation(a.pos - fwd * .72f, bits);
            const float hRight = elevation(a.pos + rgt * .28f, bits);
            const float hLeft = elevation(a.pos - rgt * .28f, bits);
            const float pGoal = clamp(std::atan2(hFront - hBack, 1.14f), -.46f, .46f);
            const float rGoal = clamp(std::atan2(hRight - hLeft, .56f), -.34f, .34f);
            approach(slopePitch, pGoal, 10.f);
            approach(slopeRoll, rGoal, 10.f);
        } else {
            approach(slopePitch, 0.f, 10.f);
            approach(slopeRoll, 0.f, 10.f);
        }
    }
};
} // namespace dc
