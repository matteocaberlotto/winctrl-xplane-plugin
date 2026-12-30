#ifndef XCRAFTSFREEEJETS_PAP3MCP_PROFILE_H
#define XCRAFTSFREEEJETS_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <unordered_map>
#include <XPLMUtilities.h>
#include <string>
#include <vector>

class XCraftsFreeEjetsPAP3MCPProfile : public PAP3MCPAircraftProfile {
    public:
        XCraftsFreeEjetsPAP3MCPProfile(ProductPAP3MCP *product);

        static bool IsEligible();

        // Override base class methods
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
        const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
        void updateDisplayData(PAP3MCPDisplayData &data) override;
        void buttonPressed(const PAP3MCPButtonDef *, XPLMCommandPhase) override;
        void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;

        bool handleMomentaryATPress() override;
        void handleSwitchChanged(uint8_t offset, uint8_t mask, bool state) override;

    private:
        bool lamps[static_cast<unsigned>(PAP3MCPLed::_END) + 1]{};
        void updateLeds();
        void updateBrightness(bool powered);
};
#endif
