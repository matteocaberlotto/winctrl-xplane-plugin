#ifndef FA_A320_PAP3MCP_PROFILE_H
#define FA_A320_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

class FAA320PAP3MCPProfile : public PAP3MCPAircraftProfile {
    public:
        explicit FAA320PAP3MCPProfile(ProductPAP3MCP *product);
        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
        const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
        void updateDisplayData(PAP3MCPDisplayData &data) override;
        void buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) override;
        void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;
        bool handleMomentaryATPress() override;
        void handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) override;
    protected:
        enum class Aircraft { FA320, LaminarA333 };
        FAA320PAP3MCPProfile(ProductPAP3MCP *product, Aircraft aircraft);

    private:
        const bool stockA333;
        bool lastCoarseStep = false;
};

class LaminarA333PAP3MCPProfile final : public FAA320PAP3MCPProfile {
    public:
        explicit LaminarA333PAP3MCPProfile(ProductPAP3MCP *product)
            : FAA320PAP3MCPProfile(product, Aircraft::LaminarA333) {}
        static bool IsEligible();
};

#endif
