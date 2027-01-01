#include "table_paste.hpp"
#include "table_grid.hpp"
#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QMimeData>
#include <QPointer>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTableView>
#include <QToolTip>
#include <QValidator>
#include <algorithm>
#include <cmath>
#include <optional>

namespace multra {
namespace {
using Block = std::vector<QStringList>;
const QString kCells = QStringLiteral("application/x-multra-cells");
constexpr int kMostNewRows = 1000; // a whole sheet copied by mistake
QPointer<QObject> textOwner;
std::function<QString(const std::string&)> texts;
QString text(const std::string& key) { return textOwner && texts ? texts(key) : QString::fromStdString(key); }

// What a table's dialog said about pasting; a child of the table, found by its type.
class PasteRules final : public QObject {
public:
    using QObject::QObject;
    QPointer<QAbstractButton> add;
    std::function<void(const std::vector<PastedCell>&)> commit;
    static PasteRules* of(QTableView* table, bool make) {
        for (auto* child : table->children()) if (auto* rules = dynamic_cast<PasteRules*>(child)) return rules;
        return make ? new PasteRules(table) : nullptr;
    }
};

// Excel's tab-separated text: a quoted value may hold tabs, line breaks and doubled quotes.
Block parse(const QString& source) {
    Block rows{QStringList{}}; QString value; bool quoted = false, start = true;
    const auto endCell = [&] { rows.back() << value; value.clear(); start = true; };
    for (qsizetype i = 0; i < source.size(); ++i) {
        const auto c = source[i];
        if (quoted) {
            if (c != QLatin1Char('"')) value += c;
            else if (i + 1 < source.size() && source[i + 1] == QLatin1Char('"')) { value += c; ++i; }
            else quoted = false;
        } else if (c == QLatin1Char('"') && start) { quoted = true; start = false; }
        else if (c == QLatin1Char('\t')) endCell();
        else if (c == QLatin1Char('\r') || c == QLatin1Char('\n')) {
            if (c == QLatin1Char('\r') && i + 1 < source.size() && source[i + 1] == QLatin1Char('\n')) ++i;
            endCell(); if (i + 1 < source.size()) rows.emplace_back();
        } else { value += c; start = false; }
    }
    if (!source.endsWith(QLatin1Char('\n')) && !source.endsWith(QLatin1Char('\r'))) endCell();
    qsizetype width = 0; for (const auto& row : rows) width = std::max(width, row.size());
    for (auto& row : rows) while (row.size() < width) row << QString();
    return rows;
}
// A number as Excel shows it: 1800, 1,800.5, -3e2. "0,5" is refused, not read as 5.
std::optional<double> figure(QString value) {
    static const QRegularExpression thousands(QStringLiteral("^[+-]?\\d{1,3}(,\\d{3})+(\\.\\d*)?$"));
    value = value.trimmed(); value.remove(QChar(0x00A0));
    if (thousands.match(value).hasMatch()) value.remove(QLatin1Char(','));
    bool ok = false; const double number = value.toDouble(&ok);
    return ok && std::isfinite(number) ? std::optional(number) : std::nullopt;
}
std::optional<bool> tick(const QString& value) {
    const auto v = value.trimmed().toUpper();
    if (v == QLatin1String("TRUE") || v == QLatin1String("1")) return true;
    if (v == QLatin1String("FALSE") || v == QLatin1String("0")) return false;
    return std::nullopt;
}
// A list's entry: as written, else ignoring case; -1 for none, or one that cannot be chosen.
int entry(const QComboBox* list, const QString& value) {
    int at = list->findText(value.trimmed(), Qt::MatchExactly | Qt::MatchCaseSensitive);
    if (at < 0) at = list->findText(value.trimmed(), Qt::MatchFixedString);
    return at >= 0 && (list->model()->flags(list->model()->index(at, list->modelColumn())) & Qt::ItemIsEnabled) ? at : -1;
}
// The field a cell holds, itself or inside a holder.
QWidget* fieldAt(const QTableView* table, const QModelIndex& index) {
    auto* widget = table->indexWidget(index); if (!widget) return nullptr;
    const auto is = [](QWidget* w) { return qobject_cast<QComboBox*>(w) || qobject_cast<QAbstractSpinBox*>(w) || qobject_cast<QLineEdit*>(w) || qobject_cast<QCheckBox*>(w); };
    if (is(widget)) return widget;
    for (auto* child : widget->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly)) if (is(child)) return child;
    return widget; // a button: not edited by value
}
bool spinValue(const QAbstractSpinBox* spin, QString value, double& number) {
    double least = 0, most = 0; QString before, after;
    if (const auto* d = qobject_cast<const QDoubleSpinBox*>(spin)) { least = d->minimum(); most = d->maximum(); before = d->prefix(); after = d->suffix(); }
    else if (const auto* i = qobject_cast<const QSpinBox*>(spin)) { least = i->minimum(); most = i->maximum(); before = i->prefix(); after = i->suffix(); }
    else return false;
    if (!spin->specialValueText().isEmpty() && value == spin->specialValueText()) { number = least; return true; }
    if (!before.isEmpty() && value.startsWith(before)) value.remove(0, before.size());
    if (!after.isEmpty() && value.endsWith(after)) value.chop(after.size());
    const auto read = figure(value);
    if (!read || *read < least || *read > most || (qobject_cast<const QSpinBox*>(spin) && *read != std::floor(*read))) return false;
    number = *read; return true;
}
QDateTime clock(const QDateTimeEdit* edit, const QString& value) {
    if (const auto at = QDateTime::fromString(value.trimmed(), edit->displayFormat()); at.isValid()) {
        const auto whole = qobject_cast<const QTimeEdit*>(edit) ? QDateTime(edit->date(), at.time()) : at;
        if (whole >= edit->minimumDateTime() && whole <= edit->maximumDateTime()) return whole;
    }
    return {};
}
// What a line edit takes: a figure written with thousands loses them where only a number may stand.
QString lineText(const QLineEdit* line, const QString& value) {
    const bool number = qobject_cast<const QDoubleValidator*>(line->validator()) || qobject_cast<const QIntValidator*>(line->validator());
    auto out = number ? value.trimmed() : value;
    if (number && out.contains(QLatin1Char(',')) && figure(out)) out.remove(QLatin1Char(','));
    return out;
}
enum class Take { refused, passed, taken }; // passed: nothing to put there, and nothing wrong with that
// Takes `value` into the cell; without `write`, only says whether it would.
Take take(QTableView* table, const QModelIndex& index, const QString& value, bool write) {
    if (value.isEmpty()) return Take::passed;
    const auto unlessSame = [&] { return tableCellText(table, index).trimmed() == value.trimmed() ? Take::passed : Take::refused; };
    if (auto* field = fieldAt(table, index)) {
        auto* spin = qobject_cast<QAbstractSpinBox*>(field); auto* line = qobject_cast<QLineEdit*>(field);
        auto* list = qobject_cast<QComboBox*>(field); auto* box = qobject_cast<QCheckBox*>(field);
        if (!field->isEnabled() || (spin && spin->isReadOnly()) || (line && line->isReadOnly()) || !(spin || line || list || box)) return unlessSame();
        if (auto* when = qobject_cast<QDateTimeEdit*>(field)) {
            const auto at = clock(when, value); if (!at.isValid()) return Take::refused;
            if (write) when->setDateTime(at);
        } else if (spin) {
            double number = 0; if (!spinValue(spin, value, number)) return Take::refused;
            if (write) { if (auto* d = qobject_cast<QDoubleSpinBox*>(spin)) d->setValue(number); else qobject_cast<QSpinBox*>(spin)->setValue(static_cast<int>(number)); }
        } else if (line) {
            auto out = lineText(line, value); int at = 0;
            if (out.size() > line->maxLength() || (line->validator() && line->validator()->validate(out, at) != QValidator::Acceptable)) return Take::refused;
            if (write) line->setText(out);
        } else if (list) {
            const int at = entry(list, value); if (at < 0 && !list->isEditable()) return Take::refused;
            if (write) { if (at >= 0) list->setCurrentIndex(at); else list->setCurrentText(value); }
        } else {
            const auto on = tick(value); if (!on) return Take::refused;
            if (write) box->setChecked(*on);
        }
        return Take::taken;
    }
    const bool edits = table->editTriggers() != QAbstractItemView::NoEditTriggers; const auto flags = index.flags(); const auto shown = index.data(Qt::DisplayRole).toString();
    // Every QTableWidgetItem says it can be ticked; only one with a state has a box. An empty name is not one.
    if (edits && (flags & Qt::ItemIsUserCheckable) && index.data(Qt::CheckStateRole).isValid() && shown.isEmpty()) {
        const auto on = tick(value); if (!on) return Take::refused;
        if (write) table->model()->setData(index, *on ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole);
        return Take::taken;
    }
    if (!edits || !(flags & Qt::ItemIsEditable)) return figure(shown) ? Take::passed : unlessSame();
    if (write) { // a figure stands where a figure stood: without Excel's thousands, which the dialogs do not read
        const bool number = value.contains(QLatin1Char(',')) && figure(value) && figure(shown);
        table->model()->setData(index, number ? value.trimmed().remove(QLatin1Char(',')) : value, Qt::EditRole);
    }
    return Take::taken;
}
void refuse(QTableView* table, const QModelIndex& index, const QString& why) {
    if (index.isValid()) { table->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect); table->scrollTo(index); }
    const auto cell = index.isValid() ? table->visualRect(index) : QRect(0, 0, 0, table->fontMetrics().height());
    QToolTip::showText(table->viewport()->mapToGlobal(cell.bottomLeft()), why, table->viewport(), {}, 10000);
}
// Whether every cell takes its value; the first that does not is selected and named.
bool fits(QTableView* table, const std::vector<PastedCell>& cells) {
    for (const auto& cell : cells) {
        const auto at = table->model()->index(cell.row, cell.column);
        if (take(table, at, cell.text, false) != Take::refused) continue;
        refuse(table, at, text("editorPasteBadValue").arg(cell.text, table->model()->headerData(cell.column, Qt::Horizontal).toString(), QString::number(cell.row + 1)));
        return false;
    }
    return true;
}
std::vector<int> shownFrom(const QTableView* table, int first, bool rows) {
    std::vector<int> out; const int count = rows ? table->model()->rowCount() : table->model()->columnCount();
    for (int i = first; i < count; ++i) if (!(rows ? table->isRowHidden(i) : table->isColumnHidden(i))) out.push_back(i);
    return out;
}
// Leaves out a first line of the table's column headers and a first column of its row headers.
void dropHeaders(const QTableView* table, Block& block, const std::vector<int>& rows, const std::vector<int>& columns) {
    const auto* model = table->model();
    const auto heads = [&](int from) {
        const auto& line = block.front(); if (line.size() <= from || line.size() - from > static_cast<qsizetype>(columns.size())) return false;
        for (qsizetype i = from; i < line.size(); ++i)
            if (line[i].isEmpty() || line[i] != model->headerData(columns[static_cast<std::size_t>(i - from)], Qt::Horizontal).toString()) return false;
        return true;
    };
    const auto names = [&](std::size_t from, bool numbers) {
        if (block.size() <= from || block.size() - from > rows.size() || block.front().size() < 2) return false;
        for (std::size_t i = from; i < block.size(); ++i) {
            const auto name = model->headerData(rows[i - from], Qt::Vertical).toString();
            if (block[i].front() != name || (!numbers && name == QString::number(rows[i - from] + 1))) return false;
        }
        return true;
    };
    // 1, 2, 3 are a row's name only beside the column headers (zones so named); alone they are a column of values.
    const bool corner = block.size() > 1 && heads(1) && names(1, true);
    const bool top = corner || (block.size() > 1 && heads(0)), left = corner || names(top ? 1 : 0, false);
    if (top) block.erase(block.begin());
    if (left) for (auto& row : block) row.removeFirst();
}
}
void setPasteTexts(QObject* owner, std::function<QString(const std::string&)> text) { textOwner = owner; texts = std::move(text); }
void pasteAddsRows(QTableView* table, QAbstractButton* add) { PasteRules::of(table, true)->add = add; }
void pasteCommits(QTableView* table, std::function<void(const std::vector<PastedCell>&)> commit) { PasteRules::of(table, true)->commit = std::move(commit); }
QMimeData* tableSelectionData(const QTableView* table) {
    auto* data = new QMimeData; data->setText(tableSelectionText(table));
    data->setData(kCells, tableSelectionText(table, false).toUtf8());
    return data;
}
void pasteIntoTable(QTableView* table, const QMimeData* data) {
    auto* model = table->model(); if (!model || !data || !table->selectionModel()) return;
    const bool own = data->hasFormat(kCells);
    const auto source = own ? QString::fromUtf8(data->data(kCells)) : data->text(); if (source.isEmpty()) return;
    auto block = parse(source);
    auto chosen = table->selectionModel()->selectedIndexes();
    if (chosen.isEmpty() && table->currentIndex().isValid()) chosen = {table->currentIndex()};
    chosen.removeIf([&](const auto& i) { return table->isRowHidden(i.row()) || table->isColumnHidden(i.column()); });
    int top = model->rowCount(), left = model->columnCount();
    for (const auto& i : chosen) { top = std::min(top, i.row()); left = std::min(left, i.column()); }
    if (chosen.isEmpty()) top = left = 0;
    auto rows = shownFrom(table, top, true); const auto columns = shownFrom(table, left, false);
    if (!own) dropHeaders(table, block, rows, columns);
    auto* rules = PasteRules::of(table, false);
    const int height = static_cast<int>(block.size()), width = static_cast<int>(block.front().size());
    const auto anchor = chosen.isEmpty() ? QModelIndex() : model->index(top, left);

    std::vector<PastedCell> cells;
    if (height == 1 && width == 1 && !chosen.isEmpty()) {
        std::sort(chosen.begin(), chosen.end());
        for (const auto& i : chosen) cells.push_back({i.row(), i.column(), block[0][0]});
    } else {
        auto* add = rules && rules->add && rules->add->isEnabled() ? rules->add.data() : nullptr;
        const int extra = height - static_cast<int>(rows.size());
        if (width > static_cast<int>(columns.size()) || extra > kMostNewRows || (extra > 0 && !add)) {
            refuse(table, anchor, text("editorPasteTooLarge").arg(height).arg(width).arg(rows.size()).arg(columns.size()));
            return;
        }
        // The Add buttons put a row after the current one, or last.
        const auto grow = [&] {
            const int before = model->rowCount();
            if (before) table->selectionModel()->setCurrentIndex(model->index(before - 1, columns.front()), QItemSelectionModel::NoUpdate);
            add->setProperty("multraPasting", true); add->click(); add->setProperty("multraPasting", false); rows = shownFrom(table, top, true);
            return model->rowCount() == before + 1;
        };
        if (rows.empty() && !grow()) return; // an empty table needs a row to know its cells
        // A row to come is checked against the last one there is.
        const auto lay = [&] {
            cells.clear();
            for (int r = 0; r < height; ++r) for (int c = 0; c < width; ++c)
                cells.push_back({rows[std::min(static_cast<std::size_t>(r), rows.size() - 1)], columns[static_cast<std::size_t>(c)], block[static_cast<std::size_t>(r)][c]});
        };
        lay();
        if (!fits(table, cells)) return;
        while (static_cast<int>(rows.size()) < height) if (!grow()) return;
        lay();
    }
    if (!fits(table, cells)) return;
    if (std::none_of(cells.begin(), cells.end(), [&](const auto& cell) { return take(table, model->index(cell.row, cell.column), cell.text, false) == Take::taken; })) {
        refuse(table, anchor, text("editorPasteReadOnly")); return;
    }
    if (rules && rules->commit) rules->commit(cells);
    else for (const auto& cell : cells) take(table, model->index(cell.row, cell.column), cell.text, true);
    QItemSelection pasted;
    for (const auto& cell : cells) if (const auto at = model->index(cell.row, cell.column); at.isValid()) pasted.select(at, at);
    table->selectionModel()->setCurrentIndex(model->index(cells.front().row, cells.front().column), QItemSelectionModel::NoUpdate);
    table->selectionModel()->select(pasted, QItemSelectionModel::ClearAndSelect);
}
std::optional<double> cellFigure(const QString& text) { return figure(text); }
}
