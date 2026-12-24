// Writes the urban corridor example from tools/urban_corridor_network.hpp, its one source. Its measurements
// come next, so the file is not in data/projects/ yet (D876, D877).
//
//   multra-urban-corridor <data-dir> <output.traffic.json>
#include "urban_corridor_traffic.hpp"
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
