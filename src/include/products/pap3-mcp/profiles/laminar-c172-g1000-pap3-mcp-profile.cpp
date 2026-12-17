#include "laminar-c172-g1000-pap3-mcp-profile.h"
#include <algorithm>
#include <cctype>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

bool LaminarC172G1000PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const bool laminarC172 =
        aircraft.find("/laminar research/cessna 172sp/") != std::string::npos ||
        aircraft.find("/laminar research/cessna 172 sp/") != std::string::npos;
    const auto slash = aircraft.find_last_of('/');
    const std::string acf = aircraft.substr(slash == std::string::npos ? 0 : slash + 1);
    // The analog C172 is in the same folder; identify the G1000 ACF explicitly.
    return laminarC172 && acf == "cessna_172sp_g1000.acf";
}

LaminarC172G1000PAP3MCPProfile::LaminarC172G1000PAP3MCPProfile(ProductPAP3MCP *product)
    : LaminarG1000PAP3MCPProfile(product) {
    XPLMDebugString("[PAP3 Laminar C172 G1000] Profile active\n");
}
