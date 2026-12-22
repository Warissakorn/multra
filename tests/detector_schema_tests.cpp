#include "test.hpp"
#include "detector_schema_cases.hpp"

using namespace multra;
TEST(project, detector_schema_structural_refusals_are_also_refused_by_native_codec) { // D854, ACT17
    (void)parseDocument(detectorCases::minimal()); // forcing: the base document opens
    for(const auto& c:detectorCases::cases()) {
        if(c.schemaAccepts)continue;
        bool accepted=true;
        try {(void)parseDocument(c.document);}catch(const std::exception&) {accepted=false;}
        if(accepted)throw std::runtime_error("Codec accepted detector structural refusal: "+c.name);
    }
}
