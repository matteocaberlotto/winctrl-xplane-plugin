#include "laminar-citation-x-pap3-mcp-profile.h"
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
constexpr const char *fd = "sim/cockpit2/autopilot/flight_director_command_bars_pilot";
constexpr const char *fd2 = "sim/cockpit2/autopilot/flight_director_command_bars_copilot";
constexpr const char *apSource = "sim/cockpit2/autopilot/autopilot_source";
constexpr const char *hsi2 = "sim/cockpit2/radios/actuators/HSI_source_select_copilot";
constexpr const char *hdg2 = "sim/cockpit2/autopilot/heading_dial_deg_mag_copilot";
constexpr const char *mach = "sim/cockpit/autopilot/airspeed_is_mach";
constexpr const char *yd = "sim/cockpit2/switches/yaw_damper_on";
constexpr const char *bc = "sim/cockpit2/autopilot/backcourse_status";
constexpr const char *approachStatus = "sim/cockpit2/autopilot/approach_status";
constexpr const char *vnavStatus = "sim/cockpit2/autopilot/vnav_status";
constexpr const char *lowBankRef = "sim/cockpit2/annunciators/autopilot_bank_limit";
constexpr const char *citXApToggle = "laminar/CitX/autopilot/cmd_ap_toggle";
constexpr const char *hsi = "sim/cockpit2/radios/actuators/HSI_source_select_pilot";
constexpr const char *crs1 = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_pilot";
constexpr const char *crs2 = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_copilot";
constexpr const char *ias = "sim/cockpit2/autopilot/airspeed_dial_kts_mach";
constexpr const char *hdg = "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot";
constexpr const char *alt = "sim/cockpit2/autopilot/altitude_dial_ft";
constexpr const char *vs = "sim/cockpit2/autopilot/vvi_dial_fpm";

// Native X-Plane AP state bits; this is a read-only use of the state.
constexpr int headingBit = 2, flcBits = 8 | 64, vsBit = 16;
constexpr int navBits = 256 | 512, approachBits = 1024 | 2048;
constexpr int altHoldBit = 16384, vnavBits = 4096 | 8192 | 131072 | 262144, gpssBit = 524288;

void execute(const char *command) {
    Dataref::getInstance()->executeCommand(command);
}
int angle(float value) {
    int rounded = static_cast<int>(std::lround(value));
    return (rounded % 360 + 360) % 360;
}
}

bool LaminarCitationXPAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return aircraft.find("/laminar research/cessna citation x/") != std::string::npos;
}

LaminarCitationXPAP3MCPProfile::LaminarCitationXPAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    XPLMDebugString("[PAP3 Laminar Citation X] Profile active\n");
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
        updateLeds();
    }, this);
    refs->monitorExistingDataref<bool>(servos, [this](bool) { updateLeds(); }, this);
    for (auto ref : {apState, fd, fd2, hsi, hsi2, apSource, yd, bc, approachStatus, vnavStatus}) {
        refs->monitorExistingDataref<int>(ref, [this](int) { updateLeds(); }, this);
    }
    updateBrightness(refs->get<bool>(power));
    updateLeds();
}

void LaminarCitationXPAP3MCPProfile::updateBrightness(bool powered) {
    // Match FA A320: fixed powered brightness, with PAP3 menu override for backlight.
    const uint8_t brightness = powered ? 180 : 0;
    product->setLedBrightness(PAP3MCPLed::BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, brightness);
}

void LaminarCitationXPAP3MCPProfile::updateLeds() {
    auto refs = Dataref::getInstance();
    bool powered = refs->get<bool>(power);
    int modes = refs->get<int>(apState);
    bool backcourse = refs->get<int>(bc) > 0;
    bool approach = !backcourse && ((modes & approachBits) != 0 || refs->get<int>(approachStatus) > 0);
    bool gps = refs->get<int>(refs->get<int>(apSource) == 1 ? hsi2 : hsi) >= 2;
    bool nav = (modes & (navBits | gpssBit)) != 0 && !approach && !backcourse;
    auto led = [this, powered](PAP3MCPLed id, bool on) {
        product->setLedBrightness(id, powered && on ? 1 : 0);
    };
    led(PAP3MCPLed::HDG_SEL, (modes & headingBit) != 0);
    led(PAP3MCPLed::LNAV, nav && (gps || (modes & gpssBit)));
    led(PAP3MCPLed::VORLOC, nav && !gps && !(modes & gpssBit));
    led(PAP3MCPLed::APP, approach);
    led(PAP3MCPLed::VNAV, (modes & vnavBits) != 0 || refs->get<int>(vnavStatus) > 0);
    led(PAP3MCPLed::LVL_CHG, (modes & flcBits) != 0);
    led(PAP3MCPLed::ALT_HLD, (modes & altHoldBit) != 0);
    led(PAP3MCPLed::VS, (modes & vsBit) != 0);
    led(PAP3MCPLed::CMD_A, refs->get<bool>(servos));
    led(PAP3MCPLed::MA_CAPT, refs->get<int>(fd) > 0);
    led(PAP3MCPLed::MA_FO, refs->get<int>(fd2) > 0);
    led(PAP3MCPLed::CWS_A, refs->get<int>(yd) > 0);
    led(PAP3MCPLed::CWS_B, backcourse);
    // No autothrottle, N1/speed-by-thrust or second autopilot channel.
    for (auto id : {PAP3MCPLed::N1, PAP3MCPLed::SPEED,
                    PAP3MCPLed::CMD_B, PAP3MCPLed::AT_ARM}) {
        led(id, false);
    }
}

const std::vector<std::string> &LaminarCitationXPAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {power, crs1, crs2, ias, mach, hdg, hdg2, apSource, alt, vs};
    return refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &LaminarCitationXPAP3MCPProfile::buttonDefs() const {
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
        {11, {"CWS A / YD", "sim/systems/yaw_damper_toggle"}},
        {13, {"CWS B / BC", "sim/autopilot/back_course"}},
        {14, {"C/O", "sim/autopilot/knots_mach_toggle"}},
        {17, {"CRS CAPT DEC", "sim/radios/obs_HSI_down"}},
        {18, {"CRS CAPT INC", "sim/radios/obs_HSI_up"}},
        {19, {"IAS DEC", "sim/autopilot/airspeed_down"}},
        {20, {"IAS INC", "sim/autopilot/airspeed_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {25, {"CRS FO DEC", "sim/radios/copilot_obs_HSI_down"}},
        {26, {"CRS FO INC", "sim/radios/copilot_obs_HSI_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &LaminarCitationXPAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CAPT CRS", "sim/radios/obs_HSI_up", "sim/radios/obs_HSI_down"},
        {1, "IAS", "sim/autopilot/airspeed_up", "sim/autopilot/airspeed_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "VS", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
        {5, "FO CRS", "sim/radios/copilot_obs_HSI_up", "sim/radios/copilot_obs_HSI_down"}
    };
    return encoders;
}

void LaminarCitationXPAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    data = PAP3MCPDisplayData{};
    data.displayEnabled = refs->getCached<bool>(power);
    data.speed = refs->getCached<float>(ias);
    data.speedVisible = data.speed > 0;
    data.spdMach = refs->getCached<bool>(mach);
    data.heading = angle(refs->getCached<float>(refs->getCached<int>(apSource) == 1 ? hdg2 : hdg));
    data.altitude = static_cast<int>(std::lround(refs->getCached<float>(alt)));
    data.verticalSpeed = refs->getCached<float>(vs);
    data.crsCapt = angle(refs->getCached<float>(crs1));
    data.crsFo = angle(refs->getCached<float>(crs2));
    data.showCourse = true;
}

void LaminarCitationXPAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    auto refs = Dataref::getInstance();
    const auto &command = button->dataref;
    if (command == "sim/autopilot/servos_toggle" && XPLMFindCommand(citXApToggle)) {
        // Use the aircraft AP pushbutton when available; fall back to the generic command.
        execute(citXApToggle);
    } else if (refs->get<int>(apSource) == 1 && command == "sim/autopilot/heading_up") {
        execute("sim/autopilot/heading_copilot_up");
    } else if (refs->get<int>(apSource) == 1 && command == "sim/autopilot/heading_down") {
        execute("sim/autopilot/heading_copilot_down");
    } else {
        execute(command.c_str());
    }
}

void LaminarCitationXPAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i)
        buttonPressed(&button, xplm_CommandBegin);
}

void LaminarCitationXPAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    if (byteOffset == 0x04 && bitMask == 0x08) {
        execute(state ? "sim/autopilot/fdir_command_bars_on" : "sim/autopilot/fdir_command_bars_off");
    } else if (byteOffset == 0x04 && bitMask == 0x20) {
        execute(state ? "sim/autopilot/fdir2_command_bars_on" : "sim/autopilot/fdir2_command_bars_off");
    } else if (byteOffset == 0x05 && bitMask == 0x01 && state) {
        execute("sim/autopilot/servos_off_any");
    }
}

void LaminarCitationXPAP3MCPProfile::handleBankAngleSwitch(uint8_t switchByte) {
    // The Citation has a BANK mode, not a Boeing-style five-position limiter.
    // 10/15 degrees request low bank; 20/25/30 normal. Do not change at initial sync.
    const int lowBank = (switchByte & (0x02 | 0x04)) ? 1 : 0;
    if (hwLowBank == lowBank) return;
    const bool first = hwLowBank < 0;
    hwLowBank = lowBank;
    auto refs = Dataref::getInstance();
    if (!first && refs->exists(lowBankRef) && (refs->get<int>(lowBankRef) != 0) != (lowBank != 0))
        execute("sim/autopilot/bank_limit_toggle");
}
