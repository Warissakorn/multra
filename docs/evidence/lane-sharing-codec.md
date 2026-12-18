# M3.8 slice 1: lane-sharing keys and codec (BA289, BA288) — 2026-12-03

Branch `claude/vibrant-cerf-8nf4pu` on `56e6828` (D747) plus the slice. Local host: Linux, GCC 13.3.0, CMake 3.28.3,
Qt 6.4.2 (offscreen platform). Contract: [MOTORCYCLES §6, §9, §11](../reference/MOTORCYCLES.md#11-slice-1s-interface-d747);
decision D748. Nothing in the run reads the keys yet (slice 2), so this evidence is about storage and refusal only.

## Forcing first

`tests/lane_sharing_codec_tests.cpp` (group `lanesharingcodec`) was written against stubs: the declarations of
§11 with empty bodies (`laneSharingIssues` returning nothing, the names returning `""`, no read, no write, no schema
row). Output on the stubs:

```
FAIL lanesharingcodec.ba289_names_of_the_positions_exist_once_and_round_trip: ...lane_sharing_codec_tests.cpp:62
PASS lanesharingcodec.ba289_a_valid_set_and_the_position_alone_pass
FAIL lanesharingcodec.ba289_one_filtering_key_without_the_other_is_refused_at_the_missing_one: ...:82
FAIL lanesharingcodec.ba289_any_key_without_the_lateral_keys_is_refused_at_the_first_missing_lateral_key: ...:94
FAIL lanesharingcodec.ba289_out_of_range_numbers_are_refused_at_their_key: ...:103
FAIL lanesharingcodec.ba289_schema89_round_trips_byte_identically_only_when_a_key_is_carried: ...:119
FAIL lanesharingcodec.ba289_wrong_types_unknown_names_and_older_schemas_are_refused_with_their_path: ...:133
PASS lanesharingcodec.ba288_no_shipped_project_carries_a_key_and_the_four_leg_compiles_unchanged
2 passed, 6 failed
```

The two that passed on stubs say what must not change: a valid set raises no issue, and no shipped project carries a key.
After the implementation: 8 of 8 pass.

**Mutation.** `filterBelowSpeed <= 13.8889` changed to `<`: `ba289_a_valid_set_and_the_position_alone_pass` fails
(the 50 km/h edge is refused), so the inclusive bound is held by a test.

**The dialog (BA289's last clause).** A case in `tests/behaviour_library_ui_tests.cpp` opens a project whose behaviour
carries the lateral keys and all three lane-sharing keys, edits `maxLateralSpeed` through the dialog and checks the edit
is applied and the three keys are unchanged. With the carry-through in `keepShared` removed
(`to.lateral = {}` alone, as before), the test fails:

```
1/1 Test #332: behaviour-library-ui .............***Failed    1.88 sec
FAIL: An edit dropped the lane-sharing keys
```

With it restored, it passes. Without this line every edit in the dialog would have deleted the keys silently.

## What it checks

| Case | Rows |
|---|---|
| The four names round-trip; `left`, `""` and `Kerb` are not names | BA289 |
| A valid set, the position alone, the edges (13.8889 m/s, 0 m) pass | BA289 |
| One filtering key without the other: one issue, at the missing key | BA289 |
| Any key without the lateral keys: refused at `lateralMinDistanceStanding` first | BA289 |
| `filterBelowSpeed` 0, −1, 13.89, NaN, ∞ and `filterStartGap` −0.1, NaN, ±∞: one issue at the key; through `compileDocument` too | BA289 |
| A set writes schema 89 and round-trips byte-identically; without one the schema stays below 89 | BA289 |
| A text number, a number as the position, an unknown name: `INVALID_BEHAVIOUR_PARAMETER` at the key; each key under schema 88, even null: `EDIT_UNSUPPORTED_FIELD` | BA289 |
| No shipped project carries a key; the four-leg scenario compiles with none | BA288 |
| The dialog keeps the keys through an unrelated edit | BA289 |

## BA288 kept

- `multra-cli 42`: completed 45, meanDelay 31.75870154816726, as before the slice.
- Headless suite: all tests pass (262/262), the frozen baselines among them.
- Sanitizer (ASan and UBSan) on `lanesharingcodec` and `lateralcodec`: both pass (the dialog test is a desktop target and is not in the sanitizer build).
- Desktop suite (offscreen): 390 of 390 pass, `behaviour-library-ui` among them.
- `tools/check_no_pch.py build/desktop`: 718 units, 0 failed.
