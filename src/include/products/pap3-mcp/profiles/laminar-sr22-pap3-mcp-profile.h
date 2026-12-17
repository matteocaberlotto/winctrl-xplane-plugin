#ifndef LAMINAR_SR22_PAP3MCP_PROFILE_H
#define LAMINAR_SR22_PAP3MCP_PROFILE_H

#include "laminar-g1000-pap3-mcp-profile.h"

class LaminarSR22PAP3MCPProfile : public LaminarG1000PAP3MCPProfile {
public:
    explicit LaminarSR22PAP3MCPProfile(ProductPAP3MCP *product);
    static bool IsEligible();
};
#endif
