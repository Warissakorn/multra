// Writes data/projects/study-area-consistency.traffic.json from tools/study_area_example_network.hpp, its one
// source. `studyarea.example_matches_builder` fails until the committed file matches, so the two cannot drift.
//
//   multra-study-area-example <data-dir> <output.traffic.json>
#include "study_area_example_network.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
using namespace multra;
int main(int argc, char** argv) {
    if (argc != 3) { std::cerr << "usage: multra-study-area-example <data-dir> <output.traffic.json>\n"; return 2; }
    try {
        const auto document = studyexample::studyAreaExample(argv[1]);
        std::ofstream out(argv[2], std::ios::binary);
        out << documentJson(document).dump(2) << "\n";
        if (!out) { std::cerr << "could not write " << argv[2] << "\n"; return 1; }
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
    return 0;
}
