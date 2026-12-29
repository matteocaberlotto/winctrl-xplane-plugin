#ifndef ASSPA300_PAP3MCP_PROFILE_H
#define ASSPA300_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <unordered_map>
#include <atomic>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>
#include <string>
#include <vector>

class ASSPA300PAP3MCPProfile : public PAP3MCPAircraftProfile {
    public:
        ASSPA300PAP3MCPProfile(ProductPAP3MCP *product);

        ~ASSPA300PAP3MCPProfile() override;
        static bool IsEligible();

        // Override base class methods
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
        const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
        void updateDisplayData(PAP3MCPDisplayData &data) override;
        void buttonPressed(const PAP3MCPButtonDef *, XPLMCommandPhase) override;
        void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;

        bool handleMomentaryATPress() override { return true; }

    private:
        std::atomic<int> vsSteps{0};
        static float applyVS(float, float, int, void *);
        bool lamps[static_cast<unsigned>(PAP3MCPLed::_END) + 1]{};
        int panelBrightness = -1;
};
#endif
