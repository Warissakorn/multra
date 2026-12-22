# src/model/control

Holds no code. Authored right-of-way controls are in `../network/control.hpp` and their meaning in
`../network/right_of_way.*` ([model map](../README.md)); fixed-time Signal Controllers and signal
groups are in `../demand/definition.hpp` and `../demand/signal_control.*`
([demand map](../demand/README.md)). Detectors and actuated control run
in the engine only ([SIGNAL_ACTUATION](../../../docs/reference/SIGNAL_ACTUATION.md)); nothing authors them yet.
