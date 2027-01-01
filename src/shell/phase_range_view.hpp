#pragma once
#include <QString>
#include <QStringList>
#include <QWidget>
#include <vector>

namespace multra {
// One actuated phase drawn to time: green that is certain (to its minimum), green that detectors may extend
// (to its maximum, hatched), amber and all-red. An unknown minimum is all hatched. Presentation only.
struct PhaseRange { QString name; double minGreen{}, maxGreen{}, amber{}, allRed{}; };
class PhaseRangeView final : public QWidget {
public:
    explicit PhaseRangeView(QWidget* parent);
    void setRanges(std::vector<PhaseRange> ranges);
    void setLegend(QStringList minimumExtensionAmberRed) { legend_=std::move(minimumExtensionAmberRed);update(); }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {260,sizeHint().height()}; }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    std::vector<PhaseRange> ranges_; QStringList legend_;
};
}
