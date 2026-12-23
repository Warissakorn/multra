// Writes data/projects/four-leg-eight-phase.traffic.json from tools/eight_phase_network.hpp, its one source (SIGNAL_RINGS
// row RNG15, D861). `signalrings` fails until the committed file matches.
//
//   multra-eight-phase-fixture <output.traffic.json>
#include "eight_phase_network.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
using namespace multra;
int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "usage: multra-eight-phase-fixture <output.traffic.json>\n"; return 2; }
    std::ofstream out(argv[1], std::ios::binary);
    out << documentJson(fixture::eightPhaseFourLeg()).dump(2) << "\n";
    if (!out) { std::cerr << "could not write " << argv[1] << "\n"; return 1; }
    return 0;
}
