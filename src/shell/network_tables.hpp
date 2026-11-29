#pragma once
#include "object_tab_context.hpp"
#include <QObject>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class QTableWidget;
class QWidget;
namespace multra {
// D701 (EDITOR_WORKFLOW): the three network object tables -- Links, Connectors and Signal heads -- and
// the selection they share with the canvas. A row chosen in any of them selects its object on the
// canvas (`select`: the window selects and frames it); with Ctrl or Shift held, the other tables' part of
// the canvas selection is kept. refresh() follows the canvas back: each table selects the rows whose
// objects are selected, and while it does so syncing() is true, so a table change it causes is not
// taken for the author's. The window adds each table as an Objects page.
class NetworkTables final : public QObject {
public:
    NetworkTables(QWidget* parent, ObjectTabContext, std::function<void(const std::vector<std::string>& ids)> select);
    QTableWidget* links() const { return links_; }
    QTableWidget* connectors() const { return connectors_; }
    QTableWidget* heads() const { return heads_; }
    void translate();
    // Rebuilds the rows when the document moved (or `modelChanged`), then follows the canvas selection.
    void refresh(bool modelChanged);
    void invalidate() { revision_ = UINT64_MAX; } // another document: rebuild on the next refresh
    bool syncing() const { return syncing_; }
    // The id of the selected Signal heads row, or empty.
    std::string selectedHead() const;
private:
    ObjectTabContext context_;
    std::function<void(const std::vector<std::string>&)> select_;
    QTableWidget *links_{}, *connectors_{}, *heads_{};
    std::uint64_t revision_{UINT64_MAX};
    bool syncing_{};
};
}
