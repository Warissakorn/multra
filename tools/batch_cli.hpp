#pragma once
// The multi-seed CLI runs: --seeds (M5.2), --compare (M5.8a) and --report (M5.1 R2). Moved out of
// run_simulation.cpp (D901) to keep both files under the size limit.
#include "../src/project/json.hpp"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace multra {
// Every CLI run's CSV and build stamp. An empty file name writes nothing.
void writeCsv(const std::filesystem::path& csvFile, const std::string& text);
void stamp(Json& result);
int runBatch(const std::filesystem::path& file, const std::filesystem::path& csvFile, const std::filesystem::path& reportFile,
             const std::filesystem::path& routeCostsFile, const std::filesystem::path& data, const std::vector<std::uint32_t>& seeds, unsigned threads);
int runComparison(const std::filesystem::path& baseFile, const std::filesystem::path& alternativeFile, const std::filesystem::path& csvFile,
                  const std::filesystem::path& data, const std::vector<std::uint32_t>& seeds, unsigned threads);
}
