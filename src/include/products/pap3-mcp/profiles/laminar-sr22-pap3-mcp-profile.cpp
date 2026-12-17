#include "laminar-sr22-pap3-mcp-profile.h"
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
constexpr const char *fd = "sim/cockpit2/autopilot/flight_director_mode";
constexpr const char *hsi = "sim/cockpit2/radios/actuators/HSI_source_select_pilot";
constexpr const char *crs1 = "sim/cockpit/radios/nav1_obs_degm";
constexpr const char *crs2 = "sim/cockpit/radios/nav2_obs_degm";
constexpr const char *ias = "sim/cockpit2/autopilot/airspeed_dial_kts_mach";
constexpr const char *hdg = "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot";
constexpr const char *alt = "sim/cockpit2/autopilot/altitude_dial_ft";
constexpr const char *vs = "sim/cockpit2/autopilot/vvi_dial_fpm";

// Native X-Plane AP state bits; this is a read-only use of the state.
constexpr int headingBit = 2, flcBits = 8 | 64, vsBit = 16;
constexpr int navBits = 256 | 512, approachBits = 1024 | 2048;
constexpr int altHoldBit = 16384, vnavBits = 131072 | 262144, gpssBit = 524288;

void execute(const char *command) {
    Dataref::getInstance()->executeCommand(command);
}
int angle(float value) {
    int rounded = static_cast<int>(std::lround(value));
    return (rounded % 360 + 360) % 360;
}
}

bool LaminarSR22PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    // Avoid grabbing third-party SR22s or unrelated G1000 aircraft.
    return aircraft.find("/laminar research/cirrus sr22/") != std::string::npos;
}

LaminarSR22PAP3MCPProfile::LaminarSR22PAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    XPLMDebugString("[PAP3 Laminar SR22] Profile active\n");
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
        updateLeds();
    }, this);
    refs->monitorExistingDataref<bool>(servos, [this](bool) { updateLeds(); }, this);
    for (auto ref : {apState, fd, hsi}) {
        refs->monitorExistingDataref<int>(ref, [this](int) { updateLeds(); }, this);
    }
    updateBrightness(refs->get<bool>(power));
    updateLeds();
}

void LaminarSR22PAP3MCPProfile::updateBrightness(bool powered) {
    // Match FA A320: fixed powered brightness, with PAP3 menu override for backlight.
    const uint8_t brightness = powered ? 180 : 0;
    product->setLedBrightness(PAP3MCPLed::BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, brightness);
}

void LaminarSR22PAP3MCPProfile::updateLeds() {
    auto refs = Dataref::getInstance();
    bool powered = refs->get<bool>(power);
    int modes = refs->get<int>(apState);
    bool approach = (modes & approachBits) != 0;
    bool gps = refs->get<int>(hsi) >= 2;
    bool nav = (modes & (navBits | gpssBit)) != 0 && !approach;
    auto led = [this, powered](PAP3MCPLed id, bool on) {
        product->setLedBrightness(id, powered && on ? 1 : 0);
    };
    led(PAP3MCPLed::HDG_SEL, (modes & headingBit) != 0);
    led(PAP3MCPLed::LNAV, nav && (gps || (modes & gpssBit)));
    led(PAP3MCPLed::VORLOC, nav && !gps && !(modes & gpssBit));
    led(PAP3MCPLed::APP, approach);
    led(PAP3MCPLed::VNAV, (modes & vnavBits) != 0);
    led(PAP3MCPLed::LVL_CHG, (modes & flcBits) != 0);
    led(PAP3MCPLed::ALT_HLD, (modes & altHoldBit) != 0);
    led(PAP3MCPLed::VS, (modes & vsBit) != 0);
    led(PAP3MCPLed::CMD_A, refs->get<bool>(servos));
    led(PAP3MCPLed::MA_CAPT, refs->get<int>(fd) > 0);
    // Unsupported modes remain dark.
    for (auto id : {PAP3MCPLed::N1, PAP3MCPLed::SPEED, PAP3MCPLed::CWS_A,
                    PAP3MCPLed::CMD_B, PAP3MCPLed::CWS_B, PAP3MCPLed::AT_ARM,
                    PAP3MCPLed::MA_FO}) {
        led(id, false);
    }
}

const std::vector<std::string> &LaminarSR22PAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {power, crs1, crs2, ias, hdg, alt, vs};
    return refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &LaminarSR22PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {2, {"VNAV", "sim/autopilot/vnav"}},
        {3, {"LVL CHG / FLC", "sim/autopilot/level_change"}},
        {4, {"HDG SEL", "sim/autopilot/heading"}},
        {5, {"LNAV / NAV", "sim/autopilot/NAV"}},
        {6, {"VOR LOC / NAV", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},
        {8, {"ALT HLD", "sim/autopilot/altitude_hold"}},
        {9, {"V/S", "sim/autopilot/vertical_speed"}},
        {10, {"CMD A / AP", "sim/autopilot/servos_toggle"}},
        {17, {"CRS NAV1 DEC", "sim/radios/obs1_down"}},
        {18, {"CRS NAV1 INC", "sim/radios/obs1_up"}},
        {19, {"IAS DEC", "sim/autopilot/airspeed_down"}},
        {20, {"IAS INC", "sim/autopilot/airspeed_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {25, {"CRS NAV2 DEC", "sim/radios/obs2_down"}},
        {26, {"CRS NAV2 INC", "sim/radios/obs2_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &LaminarSR22PAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "NAV1 CRS", "sim/radios/obs1_up", "sim/radios/obs1_down"},
        {1, "IAS", "sim/autopilot/airspeed_up", "sim/autopilot/airspeed_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "VS", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
        {5, "NAV2 CRS", "sim/radios/obs2_up", "sim/radios/obs2_down"}
    };
    return encoders;
}

void LaminarSR22PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    data = PAP3MCPDisplayData{};
    data.displayEnabled = refs->getCached<bool>(power);
    data.speed = refs->getCached<float>(ias);
    data.speedVisible = data.speed > 0;
    data.heading = angle(refs->getCached<float>(hdg));
    data.altitude = static_cast<int>(std::lround(refs->getCached<float>(alt)));
    data.verticalSpeed = refs->getCached<float>(vs);
    data.crsCapt = angle(refs->getCached<float>(crs1));
    data.crsFo = angle(refs->getCached<float>(crs2));
    data.showCourse = true;
}

void LaminarSR22PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (button && phase == xplm_CommandBegin && !button->dataref.empty()) {
        execute(button->dataref.c_str());
    }
}

void LaminarSR22PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    const char *command = delta > 0 ? encoder->incCmd.c_str() : encoder->decCmd.c_str();
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i) execute(command);
}

void LaminarSR22PAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    // Left F/D switch controls the sole flight director. Right switch has no equivalent.
    if (byteOffset == 0x04 && bitMask == 0x08) {
        auto refs = Dataref::getInstance();
        if ((refs->get<int>(fd) > 0) != state)
            execute("sim/autopilot/fdir_toggle");
    } else if (byteOffset == 0x05 && bitMask == 0x01 && state) {
        execute("sim/autopilot/servos_off_any");
    }
}
