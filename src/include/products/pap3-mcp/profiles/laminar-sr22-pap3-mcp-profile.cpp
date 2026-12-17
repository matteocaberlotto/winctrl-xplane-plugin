#include "laminar-sr22-pap3-mcp-profile.h"
#include <algorithm>
#include <cctype>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

bool LaminarSR22PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    // Avoid grabbing third-party SR22s or unrelated G1000 aircraft.
    return aircraft.find("/laminar research/cirrus sr22/") != std::string::npos;
}

LaminarSR22PAP3MCPProfile::LaminarSR22PAP3MCPProfile(ProductPAP3MCP *product)
    : LaminarG1000PAP3MCPProfile(product) {
    XPLMDebugString("[PAP3 Laminar SR22] Profile active\n");
}
