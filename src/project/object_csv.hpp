#pragma once
#include <string>
namespace multra {
struct ProjectDocument;
enum class CsvTable { links,connectors,inputs,routes,decisions };
const char* objectTableName(CsvTable);
// One authored object per row, in document order. UTF-8 BOM, CRLF, quoted text/JSON cells.
// No compilation, catalog resolution or document mutation. Missing values are empty cells.
std::string objectTableCsv(const ProjectDocument&,CsvTable);
}
