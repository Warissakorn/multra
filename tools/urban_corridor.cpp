// Writes data/projects/urban-corridor.traffic.json from tools/urban_corridor_measures.hpp and the two headers it
// builds on, its one source. `urbancorridor` fails until the committed file matches (D878).
//
//   multra-urban-corridor <data-dir> <output.traffic.json>
#include "urban_corridor_measures.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
using namespace multra;
int main(int argc, char** argv) {
    if (argc != 3) { std::cerr << "usage: multra-urban-corridor <data-dir> <output.traffic.json>\n"; return 2; }
    std::ofstream out(argv[2], std::ios::binary);
    out << documentJson(fixture::urbanCorridor(argv[1])).dump(2) << "\n";
    if (!out) { std::cerr << "could not write " << argv[2] << "\n"; return 1; }
    return 0;
}
