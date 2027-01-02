// Writes studies/spring-hill-kedron/spring-hill-kedron.traffic.json from that folder's counts and image (D904).
// `kedronstudy` fails until the committed file matches.
#include "kedron_study_network.hpp"
#include "../src/project/json.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
using namespace multra;
int main(int argc, char** argv) {
    if (argc != 3) { std::cerr << "usage: multra-kedron-study <studies/spring-hill-kedron> <output.traffic.json>\n"; return 2; }
    try {
        const auto document = fixture::kedronStudy(argv[1]);
        std::ofstream out(argv[2], std::ios::binary);
        out << documentJson(document).dump(2) << "\n";
        if (!out) { std::cerr << "could not write " << argv[2] << "\n"; return 1; }
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
    return 0;
}
