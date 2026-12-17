#include "laminar-c172-analog-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

namespace {
constexpr const char *power = "sim/cockpit2/autopilot/autopilot_has_power";
constexpr const char *apState = "sim/cockpit/autopilot/autopilot_state";
constexpr const char *servos = "sim/cockpit2/autopilot/servos_on";
constexpr const char *hsi = "sim/cockpit2/radios/actuators/HSI_source_select_pilot";
constexpr const char *approachStatus = "sim/cockpit2/autopilot/approach_status";
constexpr const char *crs1 = "sim/cockpit/radios/nav1_obs_degm";
constexpr const char *crs2 = "sim/cockpit/radios/nav2_obs_degm";
constexpr const char *hdg = "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot";
constexpr const char *alt = "sim/cockpit2/autopilot/altitude_dial_ft";
constexpr const char *vs = "sim/cockpit2/autopilot/vvi_dial_fpm";

// Native X-Plane autopilot mode bits (read only).
constexpr int headingBit = 2, vsBit = 16, altHoldBit = 16384;
constexpr int navBits = 256 | 512, gsBits = 1024 | 2048, gpssBit = 524288;

void execute(const char *command) {
    Dataref::getInstance()->executeCommand(command);
}
int angle(float value) {
    int rounded = static_cast<int>(std::lround(value));
    return (rounded % 360 + 360) % 360;
}
}

bool LaminarC172AnalogPAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const bool laminarC172 =
        aircraft.find("/laminar research/cessna 172sp/") != std::string::npos ||
        aircraft.find("/laminar research/cessna 172 sp/") != std::string::npos;
    const auto slash = aircraft.find_last_of('/');
    const std::string acf = aircraft.substr(slash == std::string::npos ? 0 : slash + 1);
    // Exact analog, wheeled base model; do not capture G1000 or other variants.
    return laminarC172 && acf == "cessna_172sp.acf";
}

LaminarC172AnalogPAP3MCPProfile::LaminarC172AnalogPAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    XPLMDebugString("[PAP3 Laminar C172 Analog / S-TEC] Profile active\n");
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
        updateLeds();
    }, this);
    refs->monitorExistingDataref<bool>(servos, [this](bool) { updateLeds(); }, this);
    for (auto ref : {apState, hsi, approachStatus}) {
        refs->monitorExistingDataref<int>(ref, [this](int) { updateLeds(); }, this);
    }
    updateBrightness(refs->get<bool>(power));
    updateLeds();
}

void LaminarC172AnalogPAP3MCPProfile::updateBrightness(bool powered) {
    const uint8_t brightness = powered ? 180 : 0;
    product->setLedBrightness(PAP3MCPLed::BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, brightness);
}

void LaminarC172AnalogPAP3MCPProfile::updateLeds() {
    auto refs = Dataref::getInstance();
    const bool powered = refs->get<bool>(power);
    const int modes = refs->get<int>(apState);
    const bool approach = refs->get<int>(approachStatus) > 0 || (modes & gsBits);
    const bool gps = refs->get<int>(hsi) >= 2 || (modes & gpssBit);
    const bool nav = (modes & (navBits | gpssBit)) && !approach;
    auto led = [this, powered](PAP3MCPLed id, bool on) {
        product->setLedBrightness(id, powered && on ? 1 : 0);
    };
    led(PAP3MCPLed::HDG_SEL, (modes & headingBit) != 0);
    led(PAP3MCPLed::LNAV, nav && gps);
    led(PAP3MCPLed::VORLOC, nav && !gps);
    led(PAP3MCPLed::APP, approach);
    led(PAP3MCPLed::ALT_HLD, (modes & altHoldBit) != 0);
    led(PAP3MCPLed::VS, (modes & vsBit) != 0);
    led(PAP3MCPLed::CMD_A, refs->get<bool>(servos));
    for (auto id : {PAP3MCPLed::N1, PAP3MCPLed::SPEED, PAP3MCPLed::VNAV,
                    PAP3MCPLed::LVL_CHG, PAP3MCPLed::CWS_A, PAP3MCPLed::CMD_B,
                    PAP3MCPLed::CWS_B, PAP3MCPLed::AT_ARM,
                    PAP3MCPLed::MA_CAPT, PAP3MCPLed::MA_FO}) {
        led(id, false);
    }
}

const std::vector<std::string> &LaminarC172AnalogPAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {power, apState, crs1, crs2, hdg, alt, vs};
    return refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &LaminarC172AnalogPAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {4, {"HDG SEL", "sim/autopilot/heading"}},
        {5, {"LNAV / NAV", "sim/autopilot/NAV"}},
        {6, {"VOR LOC / NAV", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},
        {8, {"ALT HLD", "sim/autopilot/altitude_hold"}},
        {9, {"V/S", "sim/autopilot/vertical_speed"}},
        {10, {"CMD A / AP", "sim/autopilot/servos_toggle"}},
        {17, {"CRS NAV1 DEC", "sim/radios/obs1_down"}},
        {18, {"CRS NAV1 INC", "sim/radios/obs1_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT HOLD TRIM DEC", "sim/autopilot/nose_down"}},
        {24, {"ALT HOLD TRIM INC", "sim/autopilot/nose_up"}},
        {25, {"CRS NAV2 DEC", "sim/radios/obs2_down"}},
        {26, {"CRS NAV2 INC", "sim/radios/obs2_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &LaminarC172AnalogPAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "NAV1 CRS", "sim/radios/obs1_up", "sim/radios/obs1_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT HOLD TRIM", "sim/autopilot/nose_up", "sim/autopilot/nose_down"},
        {4, "VS", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
        {5, "NAV2 CRS", "sim/radios/obs2_up", "sim/radios/obs2_down"}
    };
    return encoders;
}

void LaminarC172AnalogPAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    const int modes = refs->getCached<int>(apState);
    data = PAP3MCPDisplayData{};
    data.displayEnabled = refs->getCached<bool>(power);
    data.speedVisible = false;  // No IAS/FLC reference on S-TEC 55.
    data.heading = angle(refs->getCached<float>(hdg));
    data.crsCapt = angle(refs->getCached<float>(crs1));
    data.crsFo = angle(refs->getCached<float>(crs2));
    data.showCourse = true;
    // Show held altitude rather than implying an altitude-preselect capability.
    data.altitudeVisible = (modes & altHoldBit) != 0;
    data.altitude = static_cast<int>(std::lround(refs->getCached<float>(alt)));
    data.verticalSpeedVisible = (modes & vsBit) != 0;
    data.verticalSpeed = refs->getCached<float>(vs);
}

void LaminarC172AnalogPAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    auto refs = Dataref::getInstance();
    const int modes = refs->get<int>(apState);
    // The analog AP has no preselect; only trim an already held altitude.
    if ((button->dataref == "sim/autopilot/nose_up" || button->dataref == "sim/autopilot/nose_down")
        && !(modes & altHoldBit)) return;
    if ((button->dataref == "sim/autopilot/vertical_speed_up" || button->dataref == "sim/autopilot/vertical_speed_down")
        && !(modes & vsBit)) return;
    execute(button->dataref.c_str());
}

void LaminarC172AnalogPAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i)
        buttonPressed(&button, xplm_CommandBegin);
}

void LaminarC172AnalogPAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    // No separate flight director controls on the analog C172.
    if (byteOffset == 0x05 && bitMask == 0x01 && state)
        execute("sim/autopilot/servos_off_any");
}
