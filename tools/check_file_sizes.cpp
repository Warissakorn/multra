#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "Usage: multra-check-file-sizes <repository>\n"; return 2; }
    // Docs may pass 500 lines when a contract needs them in one place; a decision record only grows (D884).
    constexpr unsigned kCode = 500, kDocs = 800;
    const std::set<std::string> extensions{".cpp", ".hpp", ".h", ".md", ".cmake"};
    bool valid = true;
    for (auto it = std::filesystem::recursive_directory_iterator(argv[1]); it != std::filesystem::recursive_directory_iterator(); ++it) {
        const auto name = it->path().filename().string();
        if (it->is_directory()) {
            if (name.starts_with('.') || name.starts_with("build") || name == "node_modules" || name == "dist" || name == "out")
                it.disable_recursion_pending();
            continue;
        }
        if (!extensions.contains(it->path().extension().string()) && name != "CMakeLists.txt") continue;
        std::ifstream file(it->path());
        std::string line; unsigned count = 0;
        while (std::getline(file, line)) ++count;
        const bool doc = it->path().extension() == ".md";
        if (doc && name.starts_with("RECORD")) continue;
        const unsigned limit = doc ? kDocs : kCode;
        if (count > limit) { std::cerr << it->path() << ": " << count << " lines (limit " << limit << ")\n"; valid = false; }
        else if (count > kCode && it->path().parent_path().filename() != "archive") std::cout << "warning: " << it->path() << ": " << count << " lines; is it still one subject?\n";
    }
    return valid ? 0 : 1;
}
