#include "aerobask-dr401-pap3-mcp-profile.h"
#include "dataref.h"
#include <algorithm>
#include <cctype>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

bool AerobaskDR401PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    // Match only the ACF and its containing directory.
    const auto slash = aircraft.find_last_of('/');
    if (slash != std::string::npos && slash > 0) {
        const auto parent = aircraft.find_last_of('/', slash - 1);
        if (parent != std::string::npos) aircraft.erase(0, parent + 1);
    }
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    aircraft.erase(std::remove_if(aircraft.begin(), aircraft.end(),
        [](char c) { return c == '-' || c == '_' || c == ' '; }), aircraft.end());
    if (aircraft.find("dr401") == std::string::npos) return false;

    // Allow standard Robin installations before aircraft scripts finish loading.
    return aircraft.find("aerobask") != std::string::npos ||
           aircraft.find("robin") != std::string::npos ||
           Dataref::getInstance()->exists("aerobask/dr401/annun_fadecA");
}

AerobaskDR401PAP3MCPProfile::AerobaskDR401PAP3MCPProfile(ProductPAP3MCP *product)
    : LaminarG1000PAP3MCPProfile(product) {
    XPLMDebugString("[PAP3 Aerobask DR401] G1000 profile active\n");
}
