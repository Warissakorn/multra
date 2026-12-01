#pragma once

class QLabel;
class QLineEdit;
class QTableWidget;
class QWidget;
namespace multra {
// M5.6 / M5.8b (BATCH §6-§7), D514: the batch and comparison widgets, moved out of EditorWindow as
// the first step of its split (D505). D717: the worker, its generation and the results are
// SeedBatches (seed_batches.hpp); the functions that fill these stay EditorWindow members
// (editor_batch.cpp, editor_compare.cpp).
struct BatchSession {
    QLineEdit* seeds{};
    QLabel* note{};
    QWidget* view{};
    QTableWidget *movementTable{}, *sectionTable{}, *queueTable{};
    QWidget* compareView{};
    QLabel* compareNote{};
    QTableWidget *compareMovementTable{}, *compareSectionTable{}, *compareQueueTable{};
};
}
