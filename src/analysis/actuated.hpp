#pragma once
#include <cstdint>
#include <functional>
#include <vector>

// M13 A8.1 (docs/reference/NODE_ANALYSIS_A8.md, D872): the average duration of each phase under fully actuated,
// isolated control, HCM 7 Ch. 31 §2 (Steps A-R, PDF p. 2913-2948), and the incremental delay factor of Ch. 19 Step 8C.
// No pedestrians. HCM's left turn is the far turn, its right turn the kerb turn. Pure; US units inside, as the book.
namespace multra {
// l_1 and e: 2.0 s each (Eq. 31-1's list, PDF p. 2914-2915).
inline constexpr double kPhaseStartUpLost = 2.0, kPhaseGreenExtension = 2.0;

// Maximum allowable headway (PDF p. 2922-2932), s.
// Eq. 31-11: L_v = 25 (1 - 0.01 P_HV) + 0.01 · 45 P_HV - 8, ft.
double detectedLength(double heavyPercent);
// Eqs. 31-10 and 31-13: MAH_th = PT + (L_ds + L_v)/(1.47 S_a), presence mode; S_a in mi/h (approachSpeed, queue.hpp).
double allowableHeadway(double passage, double zoneFeet, double heavyPercent, double approachSpeedMph);
// What a turn adds to it: (E - 1)/(s_o/3600) for a protected far turn (E_L 1.05, Eqs. 31-14 and 31-15) or a kerb turn
// (E_R 1.18, over f_Rpb when permitted, Eqs. 31-17 and 31-19) ...
double turnHeadway(double equivalent, double baseSaturation);
// ... and 3600/s_l - t_fh for a permitted far turn (Eqs. 31-16 and 31-18).
double permittedTurnHeadway(double saturation);

// One lane group a phase serves. A shared lane's headway is the mean of its movements' by their share, which with the
// weights below is Eqs. 31-20 to 31-25.
struct ExtensionGroup { double flowRate{}; int lanes{1}; double headway{}; }; // v, veh/h; N; MAH, s
struct ExtensionRate {
    double flow{};      // q*, veh/s (Eq. 31-8)
    double rate{};      // λ*, veh/s (Eqs. 31-3 and 31-4)
    double free{1};     // φ*, the share of unbunched vehicles (Eqs. 31-5 and 31-6)
    double bunched{};   // Δ*, s (Eq. 31-7)
    double headway{};   // MAH*, s: the λ-weighted mean (Eqs. 31-20 to 31-26)
    bool dense{};       // some Δq >= 1: a stream with no gap to find (MULTRA's: the limit of Eq. 31-4)
};
// Lane groups of one phase, or of the two that end at a barrier together.
ExtensionRate extensionRate(const std::vector<ExtensionGroup>&);
struct GreenExtension {
    double probability{}; // p, that a call comes within MAH* (Eq. 31-29), at least 0
    double duration{};    // g_e, s (Eqs. 31-28 and 31-30)
    double maxOut{};      // p_x (Eqs. 31-43 to 31-45)
};
GreenExtension greenExtension(const ExtensionRate&, double maxGreen, double serviceTime);
// Eq. 31-32 (PDF p. 2940): 1 - e^(-q_v* C), with q_v* in veh/s.
double callProbability(double callRate, double cycle);

enum class AverageRecall { none, minimum, maximum };
// A phase, in its controller's order. `ring` and `side` are 0 in a controller of one ring.
struct AveragePhaseInput {
    double minGreen{}, maxGreen{}, amber{}, allRed{}; // s
    AverageRecall recall{};
    int ring{}, side{};           // the side of the barrier
    bool dualEntry{}, simultaneousGapOut{true};
    double callFlow{};            // the phase vehicular flow rate, veh/h (PDF p. 2920-2921)
};
// What depends on the plan found so far: the longest queue service time of the phase's lane groups (g_s, Eq. 31-9 or a
// polygon) and the lane groups themselves (a permitted turn's MAH moves with its saturation flow).
struct PhaseLoad { double serviceTime{}; std::vector<ExtensionGroup> groups; };
struct AveragePhase {
    double start{};                    // of its green, s from the cycle's start
    double green{}, duration{};        // G and D_p, s (Eqs. 31-38, 31-39 and 31-41)
    double unbalanced{};               // D_up, s (Eq. 31-37)
    double headway{}, serviceTime{}, extension{}; // MAH*, g_s and g_e (Step J's), s
    double called{}, maxOut{};         // p_c and p_x
};
struct AveragePlan {
    double cycle{};                    // C_e, s (Eq. 31-42)
    std::vector<AveragePhase> phases;  // as the input
    int iterations{};
    bool converged{};
};
// Steps B-R: from every green at its maximum, repeated until none moves by 0.1 s or more; at most 100 times.
// `twoRings` false: every phase keeps its own length and the cycle is their sum (the book's rule for split phasing).
// A phase nothing ever calls takes no time; both of these are MULTRA's own (NODE_ANALYSIS_A8 §3).
AveragePlan averagePlan(const std::vector<AveragePhaseInput>&, bool twoRings,
                        const std::function<PhaseLoad(std::size_t phase, const AveragePlan&)>& load);

// g_a = G_max + Y + R_c - l_1 - l_2 = G_max - l_1 + e (Eq. 19-25, PDF p. 1477).
double availableGreen(double maxGreen);
// Eqs. 19-22 and 19-23 (PDF p. 1476): k from the passage time and v/c_a, within k_min and 0.50. A phase on maximum
// recall has 0.50 and does not ask.
double actuatedDelayFactor(double passage, double availableRatio);
}
