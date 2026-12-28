#ifndef CREMONASOFTA310_PAP3MCP_PROFILE_H
#define CREMONASOFTA310_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <unordered_map>
#include <atomic>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>
#include <string>
#include <vector>

class CremonaSoftA310PAP3MCPProfile : public PAP3MCPAircraftProfile {
    public:
        CremonaSoftA310PAP3MCPProfile(ProductPAP3MCP *product);

        ~CremonaSoftA310PAP3MCPProfile() override;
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
        struct Dial {
            std::atomic<int> steps{0};
        };
        Dial speedDial, headingDial;
        static float pressDials(float, float, int, void *);
        int displayHeading = -1;
        int previousDial = -1;
        int readHeading() const;
        bool lamps[static_cast<unsigned>(PAP3MCPLed::_END) + 1]{};
        void updateLeds();
        void updateBrightness(bool powered);
};
#endif
