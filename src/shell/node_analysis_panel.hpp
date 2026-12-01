#pragma once
#include "results_csv_source.hpp"
#include "demand_catalog_dialog.hpp"
#include "../project/document.hpp"
#include <QWidget>
#include <memory>
namespace multra {
struct BatchReport;struct MovementReport;
struct NodeAnalysisMicroBatchView {
    const BatchReport* report{};const MovementReport* evaluation{};std::uint64_t generation{};
};
struct NodeAnalysisContext {
    std::function<const ProjectDocument&()> document;
    std::function<std::uint64_t()> generation;
    std::function<QString()> file;
    std::filesystem::path data;
    CatalogText text;
    std::function<NodeAnalysisMicroBatchView()> microBatch;
    std::function<void()> presentationChanged;
};
// Self-owned Results page; no EditorWindow state or method is added for a dialog.
class NodeAnalysisPanel final : public QWidget, public ResultsCsvSource { // D714
public:
    NodeAnalysisPanel(QWidget*,NodeAnalysisContext);
    ~NodeAnalysisPanel();
    void analyse();
    void refresh();
    void translate();
    bool hasResult() const;
    bool exportable() const;
    void captureMicroSource(const ProjectDocument&,const Network&,std::uint64_t batchGeneration);
    std::string csv() const override;
    // Analytical results have their own refusal for writing over the project (D714 keeps it).
    const char* protectedExportCode() const override { return "EDIT_ANALYSIS_EXPORT_PROTECTED"; }
    std::string json() const; // full CLI-equivalent bytes, including source/build provenance
private:
    struct Data;std::unique_ptr<Data> d_;
};
}
