#ifndef AEROBASK_DR401_PAP3MCP_PROFILE_H
#define AEROBASK_DR401_PAP3MCP_PROFILE_H

#include "laminar-g1000-pap3-mcp-profile.h"

class AerobaskDR401PAP3MCPProfile : public LaminarG1000PAP3MCPProfile {
public:
    explicit AerobaskDR401PAP3MCPProfile(ProductPAP3MCP *product);
    static bool IsEligible();
};
#endif
