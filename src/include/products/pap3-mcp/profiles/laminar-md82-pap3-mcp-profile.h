#ifndef LAMINARMD82_PAP3MCP_PROFILE_H
#define LAMINARMD82_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <atomic>
#include <string>
#include <vector>

class LaminarMD82PAP3MCPProfile : public PAP3MCPAircraftProfile {
    public:
        LaminarMD82PAP3MCPProfile(ProductPAP3MCP *product);

        ~LaminarMD82PAP3MCPProfile() override;
        static bool IsEligible();

        // Override base class methods
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
        const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
        void updateDisplayData(PAP3MCPDisplayData &data) override;
        void buttonPressed(const PAP3MCPButtonDef *, XPLMCommandPhase) override;
        void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;

    private:
        std::atomic<int> headingSteps{0};
        int logBudget = 6;
        static float processHeading(float, float, int, void *);
        void updateBrightness(bool powered);
};
#endif
