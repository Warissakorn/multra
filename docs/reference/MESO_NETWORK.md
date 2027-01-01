# Meso network and link-transmission loading (M11)

**Implemented:** the graph and settings (D293), demand and paths (D295, D296), the node model (D297), the link model and engine (D298),
signals as averaged green (D299), outputs, CLI and editor (D300) and the turn time (D301). Not modelled: priority at a Node (§5), parking
lots and actuated controllers. M11's gate waits on its benchmark (§10). It says how one drawn project compiles into a Meso network, and how a
link-transmission model (LTM, D158) loads the run's demand onto it, with spill-back. Every Meso result carries the not-validated marker until
M6's Meso benchmark passes ([MULTI_LEVEL_MODELLING](../plans/MULTI_LEVEL_MODELLING.md) §5).

Section numbers are those the code and decisions cite; what they cite as §14–§21 is now in §3–§7. The options the owner chose between (D292,
D299) and the slice histories are in [the version of 2026-12-27](../archive/MESO_NETWORK-2026-12-27.md) and
[its as-implemented record](../archive/MESO_NETWORK_IMPLEMENTED.md).

## 1. Scope

- **In:** the drawn Links, Connectors and Nodes as a Meso graph; a jam density per link type; the loading engine; signals; spill-back; link and
  node outputs by time slice; the CLI and the editor.
- **Elsewhere:** dynamic assignment ([MESO_ASSIGNMENT](MESO_ASSIGNMENT.md)); direct Street segment demand
  ([MESO_STREET_SEGMENT_DEMAND](MESO_STREET_SEGMENT_DEMAND.md)); the study-area cut ([STUDY_AREA](STUDY_AREA.md) §7).
- **Out:** a hybrid Meso–Micro run (only §9's boundary interface exists), parking lots, and zone connectors in the middle of a Link.
- **Modules:** `src/meso/` is pure and imports nothing; `src/model/demand/meso_compile.*` and `meso_paths.*` fill it; `src/project/` calls it.

## 3. The Meso graph

`compileMesoNetwork` builds it from the document.

- **Stations** are Macro's, plus the crossings of every valid Node's legs. **Links** are the pieces between them, with length, lanes, capacity and
  free speed; pieces inside a valid Node are left out.
- **A valid Node** (membership without an issue) is one Meso node with `nodeMembership`'s turns. A turn's free-flow time is its path's length over
  the in-leg's free speed (§5). A Node whose membership has an issue is `MESO_NODE_REFUSED`, and its interior compiles as simple nodes.
- **A simple node** is any other group of stations joined by Connectors. A Link that continues through a station gives a through turn with
  time 0. Several lane Connectors between the same two links give one turn, timed by the first Connector by id.
- **A Node without detail** is a Meso node with its coarse turns (time 0, g/C from its stages), and Link-less Street segments are links per
  template direction ([STREET_SEGMENTS](STREET_SEGMENTS.md) §9).
- **Signals:** each valid Node's turns take the one program their heads show and its g/C (`mesoGreenShares`). A turn whose heads show two
  programs is advised `MESO_SIGNAL_AMBIGUOUS` and left unsignalised. An actuated controller is refused, `MESO_ACTUATED_SIGNAL`: its green is not known
  before the run ([SIGNAL_ACTUATION](SIGNAL_ACTUATION.md) §10.5).
- **Ends:** demand enters a source link at its upstream end, and a sink link takes everything its downstream end sends.
- **Other refusals:** `MACRO_LINK_TYPE_MISSING` and `MACRO_LINK_TYPE_UNKNOWN` as Macro; `MESO_JAM_DENSITY_MISSING` at the type;
  `MESO_STEP_TOO_LONG` (§4).

## 4. The link model

Checked against Yperman's thesis ([evidence](../evidence/yperman-ltm.md), D298).

- **Fundamental diagram:** triangular, per lane. Free speed `v` and capacity `q_max` come from the
  link type. Jam density `k_jam` is the type's `jamDensity`, in pcu/km/lane like the capacity's pcu/h. It
  must exceed the critical density `k_c = q_max / v` (v in km/h), and
  the backward wave speed is `w = q_max / (k_jam − k_c)`.
- **State:** the cumulative vehicle numbers `N_up(t)` and `N_down(t)` at the link's two ends, per
  Newell's simplified kinematic-wave theory (Newell 1993, Part I: the cumulative count at any point
  follows from the boundary counts, with a triangular relation).
- **Per step `[t, t + Δt]`** (Yperman 2007, §4.6; the thesis writes w signed negative, so its
  `t + Δt + L/w` is the `t + Δt − L/w` below):
  - **sending volume (Eq. 4.31):** `S = min(N_up(t + Δt − L/v) − N_down(t), q_max·lanes·Δt)`;
  - **receiving volume (Eq. 4.35):** `R = min(N_down(t + Δt − L/w) + k_jam·lanes·L − N_up(t), q_max·lanes·Δt)`;
  - **cumulative values between steps:** interpolated linearly (Eq. 3.2–3.3);
  - **the three steps (§3.2):** volumes, then the node model at every node, then the counts, all
    from the state at t, so the order of nodes changes nothing.
- **Origins and destinations:** an origin is a point queue, `G = min(N_r(t + Δt) − N_up(t), R)`
  (Eq. 5.4); a destination receives without limit, `G = S` (Eq. 5.5). An origin whose first link
  also receives turns joins that node as a demand-constrained row (ours; it reduces to Eq. 5.4 on an
  entry link).
- **Step:**
  - a fixed `Δt` for the whole run, reported in the output;
  - **the limit:** `Δt ≤ min(L/v, L/w)` over links. The thesis prints only `L/v` (Eq. 3.4); `L/w` is
    derived (D298), because the receiving volume reads the downstream count at `t + Δt − L/w`, which
    is known only when it is not later than t. It binds only when `k_jam < 2·k_c`;
  - a step above the limit is `MESO_STEP_TOO_LONG` at `definition.mesoSettings.step`;
    `mesoShortestLink` names the link.
- **Storage:** `k_jam · lanes · L`. A full link's receiving volume is 0, which blocks its upstream
  node: spill-back.
- **Units:** veh/h per class; capacity in PCU/h, shared by `Σ pcu · flow` as in Macro (D272).

## 5. The node model

Checked against the paper ([evidence](../evidence/tampere-node-model.md), D297).

- **Per step, at each node:** the in-links' sending volumes split by turn (`S_ij`, from the turn
  shares of §6), the in-links' capacities `C_i`, and the out-links' receiving volumes `R_j` go in;
  each turn's transfer `q_ij` comes out. Each in-link is first in, first out, so a blocked turn
  holds the turns behind it: conservation of turning fractions (CTF).
- **The model:** Tampère et al. (2011), §5.1, the unsignalised instance of their generic class
  (Eq. 15). It meets the paper's requirements (§3.1): general n × m, flow maximisation,
  non-negativity, conservation, demand and supply constraints, CTF, and the invariance principle.
  - **Supply interaction rule:** oriented capacity proportional. `C_ij = (S_ij / S_i) · C_i` (Eq. 19)
    is in-link i's claim on out-link j's supply.
  - **Solution:** `q_ij = min(S_ij, a_{j*(i)} · C_ij)` (Eq. 28), with `a_j` the level of reduction of
    out-link j (Eqs. 25–27), solved exactly by the paper's algorithm (§5.1.2, Eqs. 29–32) in at most
    n iterations. The solution is unique (App. A).
- **Conflicts and priority inside a Node are not modelled (D297).** The
  paper gives no instance of node supply constraints for conflict points. Its Eq. 17,
  `Σ q_ij t_ij ≤ 1` after Brilon and Wu (2001), is "provisionally suggested", and the paper leaves
  the subject to future research.
  - A valid Node with conflicts is advised `MESO_PRIORITY_IGNORED` at `network.nodes[i]`.
  - Adding them needs Brilon and Wu (2001) read, a cited `t_ij`, and a new decision.
- **Signals (owner, D299): averaged green,** the paper's own option (§5.2).
  - Each in-link's turns under one program form an internal supply, `Σ q ≤ N = (g/C) b C_i` (Eq. 33),
    with `b = S_p / S_i` by Yperman's shared-lane split (Eq. 5.15), so its level is g/C (Eq. 34).
  - Under CTF a supply holds the whole in-link, so the in-link enters the algorithm with capacity
    `min (g/C) · C_i`, and a demand above it is capped with the same fractions (invariance). This is
    the paper's solution where an in-link's turns share one phase, and keeps CTF across phases. (Eq. 35 read literally, per movement,
    broke `q_j ≤ R_j` when an in-link's turns sat in different phases.)
  - g is the displayed green: HCM 7th ed. Eq. 19-1 with its defaults l1 = e = 2.0 s gives
    `g = G + e − l1 = G`.
  - Explicit green is not built: under FIFO a red turn would hold its whole in-link. Queue
    cycles within a cycle are Micro's.
- **A turn's free-flow time τ (owner, D301; ours: Yperman §3.1 gives nodes no length, and
  no source found gives a rule):**
  - the node model decides at t against the out-link's `R_j` as above;
  - a transferred vehicle enters the out-link τ later, its admitted count shifted by τ under the
    linear interpolation of Eq. 3.2;
  - until then it counts against the out-link's storage, so the receiving volume (Eq. 4.35) reads
    the admitted count, not the entrance count, and spill-back holds;
  - it needs no step limit (the shift reads only the past) and no turn capacity. With τ = 0 it is
    the thesis's node.
- **A path's first link has τ = 0,** and an in-link without capacity sends nothing. Evidence for signals: [meso-signals](../evidence/meso-signals.md).

## 6. Demand and paths

`mesoDemand` (`src/project/meso_input.*`) expands the document as the Micro compile does, so Meso and Micro load the same paths.

- **The whole run:** demand covers `[0, definition.duration]`, by interval where the source has them. Loading is fluid and has no seed, so the same
  input gives the same bytes.
- **Sources:** authored routes, static routing decisions with interval and type weights, OD matrices, and placed decisions and routeless inputs
  through Micro's own expansion (`RoutelessDemand`). Lane splits, slice shares and typed routing are therefore Micro's. With a direct Street segment
  target, every matrix takes compiled-graph minimum free-flow-time paths instead ([MESO_STREET_SEGMENT_DEMAND](MESO_STREET_SEGMENT_DEMAND.md)).
- **Classes:** one per composition (`composition:<id>`) or lone vehicle type (`type:<id>`), with a composition's type parts summed back. A class
  without a PCU is `MODE_PCU_MISSING` at its input or matrix.
- **Paths:** `mesoObjectChain` maps lane sections to Links and connector paths to Connectors, and `mesoPath` takes the Meso links in the range each
  Link is driven over, so a Node's interior drops out. A route that does not join is `MESO_PATH_UNMAPPED`. Inputs on one route and class share a
  path; classes and paths are ordered by id.
- **Stubs:** a route that ends at a lane's dead end hands its flow to the full routes its lane changes lead to, equally in id order: a stub does not
  end the trip. A free-walk lane end is an exit, as in Micro (D44).
- **The engine splits by route composition** (Yperman Eq. 5.2, D298): `S_ij` is the routes of the vehicles at the link's exit, read from
  per-commodity counts at its entrance, so vehicles already on a link keep their routes when a share changes. `mesoTurnShares` (shares at a time t) is
  only a summary of the demand.
- **Exact FIFO at a diverge** (the thesis's sub-flow procedure, §5.1.4) is not built; the thesis allows skipping it.

## 7. The run and its outputs

- **The run:** `runMeso` reports the stages graph, demand and loading, over the whole Micro run rather than a study period, so that levels are
  compared like with like (D300). Vehicles still inside at the end are reported as stored. A path the engine refuses (no PCU, a repeated link, turns
  that do not join) is advised `MESO_PATH_NOT_LOADED`.
- **Units:** PCU, since capacity is shared in PCU (D272). Per-class vehicles appear in the class rows.
- **Link rows by time slice `[t0, t1)`:**
  - inflow and outflow, pcu/h;
  - mean density over the slice's steps, pcu/km;
  - the mean travel time of the PCU entering in the slice, from the cumulative curves' horizontal
    distance, integrated exactly over the piecewise-linear curves; null when none entered, or not all
    have left by the end;
  - the mean queue, the vertical queue `up(t − L/v) − down(t)` (the vehicles stored above the
    free-flow number);
  - a spill-back flag when the receiving volume was 0 in any step of the slice.
- **Turn rows by time slice:** the PCU transferred, with the turn's signal and g/C.
  - **No turn delay:** a turn takes exactly its free-flow time τ (§5, D301), so all delay is on the
    links. Each turn row carries τ as `freeTime`.
- **Totals, over the PCU that completed each link and turn:**
  - VKT `Σ L·down(T)`, on links only;
  - VHT `Σ ∫(t_down − t_up) dN` plus `Σ τ·turned(T − τ)`;
  - delay: VHT less the free time (`Σ down(T)·L/v` plus the same turn term);
  - the PCU stored on links at the end, and `inNodesAtEnd`, `Σ turned(T) − turned(T − τ)`.
- **Class rows:** vehicles demanded, entered, arrived, and waiting at their origins.
- **JSON and CSV** carry the marker line first. The CSV holds the link slice rows only; turns are in
  the JSON. The JSON also holds the run's step, slice, duration and input manifest.
- **CLI:** `--meso` (no PERIOD), with `--project`, taking only `--csv` and `--data-dir`.
- **The slice length** is a setting (default 300 s). A reporting interval is a choice of output, not
  a model value, so it needs no citation.
- **Editor** (`src/shell/meso_panel.*`): Run Meso and Cancel on the Results toolbar, and the Meso links tab with one row per link and the marker,
  stages, step and stale notice in its note. Freshness and refusals behave as Macro's ([MACRO_NETWORK](MACRO_NETWORK.md) §9). Export and Copy give the
  Meso CSV.

## 8. Settings and data

- **`definition.mesoSettings{step, slice}`:** written only when set, at schema 52; absent means
  step 1 s and slice 300 s. `INVALID_MESO_SETTING` at `.step` outside (0, 60] s, and at `.slice`
  when it is not a whole number (≥ 1) of steps.
- **Link type field:** `jamDensity: {value, source}` (pcu/km/lane), written only when used, at
  schema 52. `INVALID_LINK_TYPE` at `.jamDensity.value` at or below the critical density, and at
  `.jamDensity.source` when blank. A Meso run with a link type lacking it gives `MESO_JAM_DENSITY_MISSING` at
  that type.
- **No value ships.** A study enters its own measured or cited value, as for capacity (D272 2a).
  The contract names no default, because a typical figure in a text is not a source for a Thai
  road.

## 9. The other levels

- **Micro** is unchanged: Meso reads the same objects and writes nothing to them. **Macro** shares the link types and never reads `jamDensity`.
- **The boundary interface:** the engine keeps the sending and receiving volume of every link per step, so a later hybrid could couple a Micro area.
  Nothing else is built for it.

## 10. Sources

- G. F. Newell (1993) (as reported; not opened from the session), "A simplified theory of kinematic waves in highway traffic, Part I: General
  theory", *Transportation Research Part B* 27(4), 281–287; Parts II (bottlenecks) and III
  (multi-destination flows). Bibliographic details from TRID and IDEAS; the content from search
  summaries.
- I. Yperman (2007), *The Link Transmission Model for Dynamic Network Loading*, KU Leuven doctoral
  thesis. **Read on 2026-10-22** from the owner's Markdown edition (D298,
  [evidence](../evidence/yperman-ltm.md)).
- C. M. J. Tampère, R. Corthout, D. Cattrysse, L. H. Immers (2011), "A generic class of first order
  node models for dynamic macroscopic simulation of traffic flows", *Transportation Research
  Part B* 45(1), 289–309, doi:10.1016/j.trb.2010.06.004. **Read in full on 2026-10-22** from the
  owner's PDF (D297, [evidence](../evidence/tampere-node-model.md)).
- C. F. Daganzo (1994, 1995), the cell transmission model: the alternative D158 did not choose.
- **The benchmark for the gate** is Boyles et al. (2025), which waits on the owner's copy (D315); the options weighed are in
  [meso-benchmark-options](../evidence/meso-benchmark-options.md).

## 13. Acceptance rows

Each row first asserts that its forcing worked. The analytic rows use hand-built networks, so their numbers follow from the formulas alone.
ME1–ME2 are in `mesonetwork`, ME12–ME19 in `mesodemand`, ME20–ME23 and ME27 in `mesonode`, ME3–ME9, ME24–ME26 and ME28 in `mesoloading`, ME10 in
`mesooutput`, ME11 in `meso-ui`.

| Row | Case | Asserts |
|---|---|---|
| ME1 | Compile the four-leg and the T-junction with a Node | One Meso node per Node with membership's turns; links as the Macro graph's pieces; a refused Node gives `MESO_NODE_REFUSED` |
| ME2 | A link type without `jamDensity`; a step above the limit | `MESO_JAM_DENSITY_MISSING` at the type; `MESO_STEP_TOO_LONG` naming the shortest link; a project without Meso fields keeps its bytes |
| ME3 | One link, inflow below capacity | Travel time = L/v within one step; outflow equals inflow after L/v; the link stays below critical density |
| ME4 | A bottleneck (downstream capacity below inflow) | The queue grows at inflow − capacity and clears at capacity − inflow after the demand drops; conservation: `N_up − N_down` = stored, every step |
| ME5 | A queue's back moving upstream | On a chain of 500 m links behind a bottleneck, the back of the queue reaches each link's entrance at the shockwave speed `(q₂ − q₁)/(k₂ − k₁)` of the triangular diagram, within one step per link |
| ME6 | Spill-back | Yperman's Example 4.5 (10 km, 3600 veh/h, 120 km/h, 225 veh/km, Δt = 5 min, blocked downstream): the entrance count is 300 veh per step until 35 min (the restriction 2.5 min early, as the thesis states), reaches `k_jam·L` = 2250 at 40 min, and R = 0 after; a chain A → B → C with C narrower: A's transfer equals `R_B` while B is full, and the flow resumes when B drains (the ROADMAP gate) |
| ME7 | A signalised turn (D299) | An approach of 2 × 1800 veh/h whose group is green 30 s of 120 s: at 1800 veh/h demand the throughput is `s·g/C` = 900 veh/h once the queue forms and the vertical queue grows at 900 veh/h; at 600 veh/h the throughput equals the demand; two turns of one approach in groups green 30 s and 60 s pass 900 veh/h in all, held by the shorter under FIFO with `b = S_p/S_i`; a green wrapping past the cycle's end and a legacy program give their g/C. (The queue cycle of choice 4a is dropped with 4b: a Micro result) |
| ME8 | A merge and a diverge | Yperman §7.1's diverge network (Table 7.1, links split at 500 m, Δt = 15 s, 90 min): the congested density on nm ≈ 167 veh/km (Fig. 7.5) and 2000 veh/h into m from each in-link; r2m clears by about 46 min and the queue on r1n lasts from about 28 to 82 min, each within Fig. 7.4's 6-minute spacing; the node model alone is ME21 |
| ME9 | Determinism | The same input gives the same numbers; a permuted link order gives the same per-link numbers |
| ME10 | Outputs | `runMeso` reports exactly the stages graph, demand, loading; every JSON key with `validated` false and a manifest; the CSV marker line first and one row per link and slice; Σ slices of inflow × slice = the link's entrance count; vehicles demanded = waiting + entered and PCU entered = arrived + stored; Example 4.5 flags spill-back exactly in the slices whose steps had R = 0; a free link's travel time is its L/v and its delay 0, a bottleneck's delay positive; a cancel gives `cancelled`; a missing jam density refuses at stage graph; a refused path is advised `MESO_PATH_NOT_LOADED` |
| ME11 | Editor | Run Meso on its own worker with Cancel adds no Undo step; the Meso links table has one row per link and the marker in its note; every stage done; stale after an edit, cleared by Undo; a refused run keeps the previous result; Export gives the Meso CSV |
| ME12 | Route mapping | A route over Links and an outside Connector gives its Link pieces in order and the simple node's turn; through a Node, the Node's membership turn and no interior link; a Link split at a station, its through turn. Every path's turn k joins its links k and k + 1 |
| ME13 | Refusals | A route whose Connector does not join its Links gives `MESO_PATH_UNMAPPED` at `definition.routes[j]`, and the other routes still map; the walk's blocking issues (a placed decision's destination no chain reaches) at `definition.inputs[i].…`; a class without PCU gives `MODE_PCU_MISSING` at its input, or at `odMatrices[k]` for a matrix's |
| ME14 | Turn shares | A static decision with two routes 3:1, then 1:1 in its second interval, gives turn shares 0.75/0.25, then 0.5/0.5 at the diverge; two compositions keep their own shares |
| ME15 | Demand per class | A class's entry veh/h at each time equals its inputs' (by `inputPeriods`); an OD matrix gives a `composition:` class at trips ÷ hours by connector share; PCU from `modePcu` |
| ME16 | Determinism | The same demand twice; reversed Links, Connectors and inputs give the same demand |
| ME17 | Free walk | A routeless 900 veh/h input on a 2-lane Link whose lane 1 leads to b and lane 2 to c: paths to b and c at 450 each, shares 0.5/0.5, entry 900, no refusal |
| ME18 | Placed decision with stubs | The same Link with a placed decision to b and c at 3:1, then 1:1 by interval: object-level turn shares 0.75/0.25, then 0.5/0.5; the stub lanes' flow joins the full paths (forcing: Micro's expansion has dead ends), and none ends on the decision's Link |
| ME19 | The M2.6 template | With owned types and PCUs, no issue; at several times Σ entry flows over classes equals Σ the authored inputs' volumes; every path's turns join its links |
| ME20 | Tampère Table 8 | The paper's 4×4 example (its Table 1, `C_i` of Table 5) gives Table 8's `q_ij` within 0.5 veh/h (the paper prints a rounded `a_7`), and `a_7` = 0.685 ± 0.001 |
| ME21 | Merge and diverge (§5.1.3 of the paper) | A merge with both in-links supply-constrained gives `q_i = C_i/ΣC·R`; with one demand-constrained, the other gets `R − S_i`. A diverge with a blocked branch holds the in-link: `q = min(S, R_j/f_j)` (FIFO) |
| ME22 | Requirements (§3.1 of the paper) | On generated cases: `q_ij ≥ 0`, `q_i ≤ S_i`, `q_j ≤ R_j`, CTF `q_ij = (S_ij/S_i)·q_i`, and every flow actively constrained (its demand met, or its `j*` supply used up); invariance: `S_i` replaced by `C_i` for a supply-constrained i leaves `q_i` unchanged |
| ME23 | Priority advisory | A valid Node with conflicts gives `MESO_PRIORITY_IGNORED` at `network.nodes[i]` among the compile's advisories; a project without Nodes gives none |
| ME24 | Step limit and destinations | A link whose `L/w` is below its `L/v` sets the limit: `MESO_STEP_TOO_LONG` above it, and `mesoShortestLink` names it; an out-link with infinite receiving volume (a destination, Yperman Eq. 5.5) takes the whole sending volume |
| ME25 | Route composition by Eq. 5.2 | A diverge whose routes switch from 1:0 to 0:1 at T changes its turn flows only one free-flow link time after T, because vehicles already on the link keep their routes (time-t shares would switch at T); each commodity's entered and arrived vehicles sum to its demand once the network empties |
| ME26 | Signals to turns | The four-leg with its suggested Node: every turn carries its approach's group and g/C (West and East 30/120, South and North 20/120), and no `MESO_SIGNAL_IGNORED`; one West head moved to group 2 gives `MESO_SIGNAL_AMBIGUOUS` at `network.nodes[0]`; the T-junction's turns carry no signal |
| ME28 | A turn's free-flow time (D301) | A free chain whose turn takes 20 s arrives 20 s later than with τ = 0; with τ = 0.4 s below the step, the out-link's entrance count is its admitted count 0.4 s earlier at every step; an out-link blocked at its exit never holds more than `k_jam·L` admitted, counting the vehicles still inside the node, and spill-back reaches the origin; entered = arrived + stored on links + inside nodes at every step; ME10's totals carry `inNodesAtEnd` and a free timed chain's VHT includes τ with delay 0 |
| ME27 | Internal node supplies (Tampère §5.2) | On generated cases with green supplies: `q ≥ 0`, `q_i ≤ S_i`, `q_j ≤ R_j`, each supply's turns `Σ q ≤ N`, CTF, and every in-link demand-met or held by a full out-link or supply; a supply alone with infinite R gives `Σ q = N`; a green in-link's claim on a shared out-link is reduced by its level (Eq. 35) |
