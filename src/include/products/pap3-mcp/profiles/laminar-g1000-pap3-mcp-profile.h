#ifndef LAMINAR_G1000_PAP3MCP_PROFILE_H
#define LAMINAR_G1000_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

class LaminarG1000PAP3MCPProfile : public PAP3MCPAircraftProfile {
public:
    explicit LaminarG1000PAP3MCPProfile(ProductPAP3MCP *product);

    const std::vector<std::string> &displayDatarefs() const override;
    const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
    const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
    void updateDisplayData(PAP3MCPDisplayData &data) override;
    void buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) override;
    void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;
    void handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) override;
    bool handleMomentaryATPress() override { return true; } // No autothrottle.
private:
    void updateLeds();
    void updateBrightness(bool powered);
};
#endif
