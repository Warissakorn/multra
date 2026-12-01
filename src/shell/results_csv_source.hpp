#pragma once
#include <string>

namespace multra {
// D714: a Results tab that exports its own CSV. Results → Export and Copy ask the tab on show, so a
// tab with its own CSV needs no edit to EditorWindow: implement this on its page. Tabs that do not
// (the run's movements, Macro, Meso) keep the window's own export.
class ResultsCsvSource {
public:
    // The CSV Export writes and Copy turns into tab-separated values, exactly as the CLI writes it,
    // marker line first. Throws, with a translatable code, when there is nothing finished to export.
    virtual std::string csv() const = 0;
    // The refusal code when the chosen file is the open project or its recovery file.
    virtual const char* protectedExportCode() const { return "EDIT_EXPORT_PROJECT"; }
protected:
    ~ResultsCsvSource() = default; // owned as the page it is, never through this interface
};
}
