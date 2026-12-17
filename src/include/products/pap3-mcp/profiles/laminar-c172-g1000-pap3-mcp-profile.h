#ifndef LAMINAR_C172_G1000_PAP3MCP_PROFILE_H
#define LAMINAR_C172_G1000_PAP3MCP_PROFILE_H

#include "laminar-g1000-pap3-mcp-profile.h"

class LaminarC172G1000PAP3MCPProfile : public LaminarG1000PAP3MCPProfile {
public:
    explicit LaminarC172G1000PAP3MCPProfile(ProductPAP3MCP *product);
    static bool IsEligible();
};
#endif
