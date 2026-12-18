#pragma once
// Adapted from Eclipse SUMO v1_29_0, src/microsim/lcmodels/MSLCM_LC2013.cpp: Copyright (C) 2001-2026
// German Aerospace Center (DLR) and others, EPL-2.0 OR GPL-2.0-or-later; used here under GPL-2.0-or-later
// as part of MULTRA (GPL-3.0-or-later). See THIRD-PARTY-NOTICES.md.
#include "following.hpp"
#include "types.hpp"
#include <optional>
#include <string>
#include <vector>

// Route (i), docs/reference/OVERTAKING_INCENTIVE.md (D815): SUMO LC2013's speed-gain and keep-right
// desires (MSLCM_LC2013.cpp, v1_29_0; docs/evidence/lc2013-speed-gain.md). Pure arithmetic; lanes.cpp
// supplies the speeds and distances.
namespace multra {
// §2: the keys' ranges and completeness at `path`.<key>; empty when the behaviour carries none.
std::vector<ValidationIssue> speedGainIssues(const DriverBehaviour&, const std::string& path);
// §3 rule 1 (D819): the speed LC2013 anticipates on a lane (anticipateFollowSpeed). With an accelerating
// leader on either lane, `oneSecondSpeed` (v + a·1 s). Otherwise SUMO's safe speed (MSCFModel, onInsertion):
// stopping within the gap less `minGap` plus the leader's braking distance, or within `remain` with no leader,
// at `decel` after `headway`. Always within [0, desiredSpeed].
struct Anticipation { double desiredSpeed{}, decel{}, headway{}, minGap{}; };
double anticipatedSpeed(const Anticipation&, double oneSecondSpeed, double remain, const std::optional<Leader>& leader,
                        bool acceleratingLeader);
// The thresholds (§3): outward 0.2 / speedGainEagerness, kerb that over speedGainKerbFactor, both
// infinite when the eagerness is 0; keep-kerb the kerb one with the eagerness taken as 1 there.
struct SpeedGainThresholds { double out{}, kerb{}, keep{}; };
SpeedGainThresholds speedGainThresholds(const DriverBehaviour&);
// §3 rule 2: (there - here) / max(there, 10 m/s).
double relativeSpeedGain(double here, double there);
// §3 rule 3: the outward desire after one step of `dt` s.
double updateOutward(double desire, double here, double there, double dt);
// §3 rule 4: the kerb desire and the keep-kerb desire after one step. `freeSeconds` is T_free and
// `keepThreshold` SpeedGainThresholds::keep.
struct KerbStep { double kerb{}, keep{}; bool notSlower{}; }; // notSlower: the branch keep-kerb may change in (D819)
KerbStep updateKerb(double kerb, double keep, double here, double there, double speed, double freeSeconds,
                    double keepThreshold, double dt);
// §3 rule 4: T_acc = 7 max(1, v), LC2013's legacy acceptance time with road speed factor 1.
double keepKerbAcceptanceTime(double speed);
// One side's first holding span: the speed anticipated there, the distance D the vehicle can stay
// on the target, the target's nearest leader, and whether the target is a stub (D is to its dead end).
struct SpeedGainSide { double there{}, remain{}; std::optional<Leader> leader; bool stub{}; double here{}; }; // `here`: this lane, as anticipated for this side (D819)
// §3 rules 3-5 for one tick: the updated desires, and which sides are candidates. `kerb` is tried
// before `out` (rule 5's priority; both kerb candidates are the same span). An absent side is not updated.
struct SpeedGainStep { SpeedGainDesire desire; bool kerb{}, out{}; };
SpeedGainStep stepSpeedGain(SpeedGainDesire, const DriverBehaviour&, double comfortableDeceleration, double speed,
                            double desiredSpeed, const std::optional<SpeedGainSide>& out,
                            const std::optional<SpeedGainSide>& kerb, double dt);
}
