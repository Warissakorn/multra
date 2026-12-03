# Driver-behaviour presets — not loaded into projects

The catalog loader reads only `*.json` directly in `data/driver-behaviour/`, so files here are
never part of a project's behaviours (D176). Copy one into a project's library to use it.

| File | Source | Status |
|---|---|---|
| `rider-lateral-cited.json` | LATERAL §9's keys from Wong, Lee and Chen (2016) and Agrawal et al. (2026) `reactionTime` and `filterStartGap` from Minh, Sano and Nguyen (2007), and `filterBelowSpeed` from Promraksa et al. (2022), on `w74-sumo-defaults`, mapped in [the evidence](../../../docs/evidence/motorcycle-sources.md#after-item-61-a-d757-the-cited-rider-preset) (D757) | Uncertain, uncalibrated, not validated; the longitudinal keys are a car's; no lane position |
| `w74-sumo-defaults.json` | Eclipse SUMO `MSCFModel_Wiedemann.cpp` defaults at `79e42b50`, mapped in [the evidence](../../../docs/evidence/w74-preset.md) | Uncalibrated, not validated, not equivalent to SUMO or Vissim results |
