#include "xcrafts-free-ejets-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"
#include <cmath>
#include <XPLMPlanes.h>

namespace {
constexpr const char *apState = "sim/cockpit/autopilot/autopilot_state";
constexpr const char *fd1 = "sim/cockpit2/autopilot/flight_director_mode";
constexpr const char *bars1 = "sim/cockpit2/autopilot/flight_director_command_bars_pilot";
constexpr const char *bars2 = "sim/cockpit2/autopilot/flight_director_command_bars_copilot";
constexpr const char *atArm = "sim/cockpit2/autopilot/autothrottle_arm";
constexpr const char *atMode = "sim/cockpit2/autopilot/autothrottle_enabled";
constexpr const char *nav = "sim/cockpit2/autopilot/nav_status";
constexpr const char *gps = "sim/cockpit2/autopilot/gpss_status";
constexpr const char *approach = "sim/cockpit2/autopilot/approach_status";
constexpr const char *vnav = "sim/cockpit2/autopilot/vnav_status";
constexpr const char *hold = "sim/cockpit2/autopilot/altitude_hold_status";
constexpr const char *vertical = "sim/cockpit2/autopilot/vvi_status";
constexpr const char *headingStatus = "sim/cockpit2/autopilot/heading_status";
constexpr const char *power = "sim/cockpit2/autopilot/autopilot_has_power";
constexpr const char *mach = "sim/cockpit/autopilot/airspeed_is_mach";
constexpr const char *crs1 = "sim/cockpit/radios/nav1_obs_degm";
constexpr const char *crs2 = "sim/cockpit/radios/nav2_obs_degm";
constexpr const char *ias = "sim/cockpit2/autopilot/airspeed_dial_kts_mach";
constexpr const char *hdg = "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot";
constexpr const char *alt = "sim/cockpit2/autopilot/altitude_dial_ft";
constexpr const char *vs = "sim/cockpit2/autopilot/vvi_dial_fpm";
int angle(float value) {
    int rounded = static_cast<int>(std::lround(value));
    return (rounded % 360 + 360) % 360;
}
}


bool XCraftsFreeEjetsPAP3MCPProfile::IsEligible() {
    auto refs = Dataref::getInstance();
    const auto icao = refs->get<std::string>("sim/aircraft/view/acf_ICAO");
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(filename);
    if (icao != "E175" && icao != "E195" && icao != "E75L" && icao != "E75S" &&
        aircraft.find("175") == std::string::npos && aircraft.find("195") == std::string::npos)
        return false;

    // Commercial E-Jets and ERJ profiles take precedence in the product dispatcher.
    return XPLMFindCommand("X-Crafts/ERJ/pop_upgrade") ||
           (refs->exists("XCrafts/ERJ_175/VNAV_stat") && refs->exists("XCrafts/ERJ/avionics_timer"));
}

XCraftsFreeEjetsPAP3MCPProfile::XCraftsFreeEjetsPAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
        updateLeds();
    }, this);
    for (const char *ref : {headingStatus, apState, fd1, bars1, bars2, atArm,
                            atMode, nav, gps, approach, vnav, hold, vertical}) {
        refs->monitorExistingDataref<int>(ref, [this](int) { updateLeds(); }, this);
    }
    updateBrightness(refs->get<bool>(power));
    updateLeds();
}

void XCraftsFreeEjetsPAP3MCPProfile::updateLeds() {
    auto refs = Dataref::getInstance();
    const bool powered = refs->get<bool>(power);
    auto led = [this, powered](PAP3MCPLed id, bool on) {
        const bool next = powered && on;
        auto &current = lamps[static_cast<unsigned>(id)];
        if (current == next) return;
        current = next;
        product->setLedBrightness(id, next ? 1 : 0);
    };
    const int modes = refs->get<int>(apState);
    const bool app = refs->get<int>(approach) > 0;
    const bool lateral = refs->get<int>(gps) > 0;
    led(PAP3MCPLed::HDG_SEL, refs->get<int>(headingStatus) == 2);
    led(PAP3MCPLed::CMD_A, refs->get<int>(fd1) == 2);
    led(PAP3MCPLed::MA_CAPT, refs->get<int>(bars1) != 0);
    led(PAP3MCPLed::MA_FO, refs->get<int>(bars2) != 0);
    led(PAP3MCPLed::AT_ARM, refs->get<int>(atArm) > 0);
    led(PAP3MCPLed::SPEED, (modes & 1) != 0);
    led(PAP3MCPLed::LVL_CHG, (modes & (8 | 64)) != 0);
    led(PAP3MCPLed::VNAV, refs->get<int>(vnav) > 0);
    led(PAP3MCPLed::LNAV, lateral && !app);
    led(PAP3MCPLed::VORLOC, refs->get<int>(nav) > 0 && !lateral && !app);
    led(PAP3MCPLed::APP, app);
    led(PAP3MCPLed::ALT_HLD, refs->get<int>(hold) == 2);
    led(PAP3MCPLed::VS, refs->get<int>(vertical) == 2);
}

void XCraftsFreeEjetsPAP3MCPProfile::updateBrightness(bool powered) {
    const uint8_t brightness = powered ? 180 : 0;
    product->setLedBrightness(PAP3MCPLed::BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, brightness);
}

const std::vector<std::string> &XCraftsFreeEjetsPAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {power, crs1, crs2, ias, mach, hdg, alt, vs};
    return refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &XCraftsFreeEjetsPAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {1, {"SPEED", "sim/autopilot/autothrottle_on"}},
        {3, {"LVL CHG", "sim/autopilot/level_change"}},
        {4, {"HDG SEL", "sim/autopilot/heading"}},
        {5, {"LNAV", "sim/autopilot/gpss"}},
        {6, {"VOR LOC", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},
        {8, {"ALT HLD", "sim/autopilot/altitude_hold"}},
        {9, {"V/S", "sim/autopilot/vertical_speed"}},
        {10, {"CMD A", "sim/autopilot/servos_toggle"}},
        {14, {"C/O", "sim/autopilot/knots_mach_toggle"}},
        {17, {"CRS CAPT DEC", "sim/radios/obs1_down"}},
        {18, {"CRS CAPT INC", "sim/radios/obs1_up"}},
        {19, {"IAS DEC", "sim/autopilot/airspeed_down"}},
        {20, {"IAS INC", "sim/autopilot/airspeed_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {25, {"CRS FO DEC", "sim/radios/obs2_down"}},
        {26, {"CRS FO INC", "sim/radios/obs2_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &XCraftsFreeEjetsPAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CAPT CRS", "sim/radios/obs1_up", "sim/radios/obs1_down"},
        {1, "IAS", "sim/autopilot/airspeed_up", "sim/autopilot/airspeed_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "VS", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
        {5, "FO CRS", "sim/radios/obs2_up", "sim/radios/obs2_down"}
    };
    return encoders;
}

void XCraftsFreeEjetsPAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    data = PAP3MCPDisplayData{};
    data.displayEnabled = refs->getCached<bool>(power);
    data.speed = refs->getCached<float>(ias);
    data.speedVisible = data.speed > 0;
    data.spdMach = refs->getCached<bool>(mach);
    data.heading = angle(refs->getCached<float>(hdg));
    data.altitude = static_cast<int>(std::lround(refs->getCached<float>(alt)));
    data.verticalSpeed = refs->getCached<float>(vs);
    data.crsCapt = angle(refs->getCached<float>(crs1));
    data.crsFo = angle(refs->getCached<float>(crs2));
    data.showCourse = true;
}


void XCraftsFreeEjetsPAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    Dataref::getInstance()->executeCommand(button->dataref.c_str());
}

void XCraftsFreeEjetsPAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i)
        buttonPressed(&button, xplm_CommandBegin);
}


bool XCraftsFreeEjetsPAP3MCPProfile::handleMomentaryATPress() {
    auto refs = Dataref::getInstance();
    const bool engaged = refs->get<int>(atMode) > 0;
    refs->executeCommand(engaged ? "sim/autopilot/autothrottle_hard_off" : "sim/autopilot/autothrottle_on");
    return true;
}

void XCraftsFreeEjetsPAP3MCPProfile::handleSwitchChanged(uint8_t offset, uint8_t mask, bool state) {
    auto refs = Dataref::getInstance();
    if (offset == 0x04 && mask == 0x08) {
        refs->executeCommand(state ? "sim/autopilot/fdir_command_bars_on" : "sim/autopilot/fdir_command_bars_off");
    } else if (offset == 0x04 && mask == 0x20) {
        refs->executeCommand(state ? "sim/autopilot/fdir2_command_bars_on" : "sim/autopilot/fdir2_command_bars_off");
    } else if (offset == 0x05 && mask == 0x01 && state) {
        refs->executeCommand("sim/autopilot/servos_off_any");
    } else if (offset == 0x06 && state) {
        if (mask == 0x01 && !refs->get<bool>(atArm))
            refs->executeCommand("sim/autopilot/autothrottle_arm");
        if (mask == 0x02 && (refs->get<bool>(atArm) || refs->get<int>(atMode) > 0))
            refs->executeCommand("sim/autopilot/autothrottle_hard_off");
    }
}
