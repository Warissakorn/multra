#pragma once
#include "../core/types.hpp"
#include <QString>
#include <QStringList>
#include <QWidget>
#include <array>
#include <optional>
#include <vector>

namespace multra {
// M4.1 B1.3 (SIGNAL_RINGS §4.2): how a two-ring plan is drawn. Presentation only.
// A phase's place is its number, 1-8: ring (number-1)/4, side of the barrier ((number-1)%4)/2.
struct RingPhase { int number{}; QString name; double minGreen{}, maxGreen{}, amber{}, allRed{}; };
// The rings one above the other with every phase at its maximum green; the ring that would end first waits, still in green.
class RingPlanView final : public QWidget {
public:
    struct Words { QString ring, side, none, minimum, extension, amber, red, waits, barrier; }; // ring "%1", side "%1 %2"
    RingPlanView(QWidget* parent, Words);
    void setPhases(std::vector<RingPhase>, int chosen); // in serving order; `chosen` is outlined, 0 none
    // Per ring and side, the seconds its last green waits for the other ring; none where the ring has no phase there.
    std::array<std::array<std::optional<double>, 2>, 2> waits() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {420, sizeHint().height()}; }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    std::vector<const RingPhase*> at(int ring, int side) const;
    double greenEnd(int side) const, length(int side) const;
    Words words_; std::vector<RingPhase> phases_; int chosen_{};
};
// The same places during a run: a cell a phase, two rows, the barrier between the sides.
class RingPhaseGrid final : public QWidget {
public:
    struct Cell { int number{}; QString name, state, occupied; SignalColor color{SignalColor::red}; bool next{}; bool operator==(const Cell&) const = default; };
    explicit RingPhaseGrid(QWidget* parent);
    void setCells(std::vector<Cell>); // in serving order
    const std::vector<Cell>& cells() const { return cells_; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {200, sizeHint().height()}; }
protected:
    void paintEvent(QPaintEvent*) override;
    bool event(QEvent*) override; // a cell's whole text as its tooltip: a narrow panel cuts names
private:
    QRectF place(std::size_t cell) const;
    std::vector<Cell> cells_;
};
}
