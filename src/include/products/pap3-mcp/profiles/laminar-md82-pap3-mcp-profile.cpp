#include "laminar-md82-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <XPLMProcessing.h>
#include <XPLMDataAccess.h>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

namespace {
constexpr const char *atSwitch = "laminar/md82/autopilot/autothrottle_switch";
constexpr const char *atToggle = "laminar/md82cmd/autopilot/autothrottle_switch";
constexpr const char *servos = "sim/cockpit2/autopilot/servos_on";
constexpr const char *apToggle = "laminar/md82cmd/autopilot/servos_toggle";
constexpr const char *power = "sim/cockpit2/autopilot/autopilot_has_power";
constexpr const char *apSource = "sim/cockpit2/autopilot/autopilot_source";
constexpr const char *hdg2 = "sim/cockpit2/autopilot/heading_dial_deg_mag_copilot";
constexpr const char *mach = "sim/cockpit/autopilot/airspeed_is_mach";
constexpr const char *crs1 = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_pilot";
constexpr const char *crs2 = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_copilot";
constexpr const char *ias = "sim/cockpit2/autopilot/airspeed_dial_kts_mach";
constexpr const char *hdg = "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot";
constexpr const char *alt = "sim/cockpit2/autopilot/altitude_dial_ft";
constexpr const char *vs = "sim/cockpit2/autopilot/vvi_dial_fpm";
int angle(float value) {
    int rounded = static_cast<int>(std::lround(value));
    return (rounded % 360 + 360) % 360;
}
}

bool LaminarMD82PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    aircraft.erase(std::remove_if(aircraft.begin(), aircraft.end(),
        [](char c) { return c == '-' || c == ' ' || c == '_'; }), aircraft.end());
    return aircraft.find("/laminarresearch/") != std::string::npos &&
        aircraft.find("md82", aircraft.find("/laminarresearch/")) != std::string::npos;
}

LaminarMD82PAP3MCPProfile::LaminarMD82PAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    XPLMDebugString("[PAP3 Laminar MD-82] Alpha 8 active\n");
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
    }, this);
    updateBrightness(refs->get<bool>(power));

    // Mode lamps follow the aircraft, including changes made with the mouse.
    auto lamp = [this, refs, product](PAP3MCPLed led, const char *ref, int minimum = 1) {
        auto apply = [product, led, minimum](int value) {
            product->setLedBrightness(led, value >= minimum ? 1 : 0);
        };
        refs->monitorExistingDataref<int>(ref, apply, this);
        apply(refs->get<int>(ref));
    };
    // Mirror the MD-82 cockpit switch, including mouse and disconnect changes.
    constexpr const char *apSwitch = "laminar/md82/autopilot/autopilot_switch";
    if (refs->exists(apSwitch)) {
        auto showAP = [product](float value) {
            product->setLedBrightness(PAP3MCPLed::CMD_A, value > 0.5f ? 1 : 0);
        };
        refs->monitorExistingDataref<float>(apSwitch, showAP, this);
        showAP(refs->get<float>(apSwitch));
    } else {
        lamp(PAP3MCPLed::CMD_A, servos);
    }
    lamp(PAP3MCPLed::HDG_SEL, "sim/cockpit2/autopilot/heading_status");
    lamp(PAP3MCPLed::ALT_HLD, "sim/cockpit2/autopilot/altitude_hold_status", 2);
    lamp(PAP3MCPLed::VS, "sim/cockpit2/autopilot/vvi_status");
    lamp(PAP3MCPLed::VNAV, "sim/cockpit2/autopilot/vnav_status");
    lamp(PAP3MCPLed::LNAV, "sim/cockpit2/autopilot/gpss_status");
    lamp(PAP3MCPLed::VORLOC, "sim/cockpit2/autopilot/nav_status");
    lamp(PAP3MCPLed::APP, "sim/cockpit2/autopilot/approach_status");
    lamp(PAP3MCPLed::SPEED, "sim/cockpit2/autopilot/speed_status");
    lamp(PAP3MCPLed::MA_CAPT, "sim/cockpit2/autopilot/flight_director_command_bars_pilot");
    lamp(PAP3MCPLed::MA_FO, "sim/cockpit2/autopilot/flight_director_command_bars_copilot");
    auto showAT = [product](float value) {
        product->setLedBrightness(PAP3MCPLed::AT_ARM, value > 0.5f ? 1 : 0);
    };
    refs->monitorExistingDataref<float>(atSwitch, showAT, this);
    showAT(refs->get<float>(atSwitch));
    XPLMCreateFlightLoop_t params{};
    params.structSize = sizeof(params);
    params.phase = xplm_FlightLoop_Phase_AfterFlightModel;
    params.callbackFunc = releaseHeading;
    params.refcon = this;
    releaseLoop = XPLMCreateFlightLoop(&params);
    if (releaseLoop) XPLMScheduleFlightLoop(releaseLoop, -1, 1);
    XPLMRegisterFlightLoopCallback(processHeading, -1, this);
}

LaminarMD82PAP3MCPProfile::~LaminarMD82PAP3MCPProfile() {
    XPLMUnregisterFlightLoopCallback(processHeading, this);
    if (releaseLoop) XPLMDestroyFlightLoop(releaseLoop);
    if (held) XPLMCommandEnd(held);
}

// Release after the physics pass, before the next frame can repeat the input.
float LaminarMD82PAP3MCPProfile::releaseHeading(float, float, int, void *context) {
    auto &profile = *static_cast<LaminarMD82PAP3MCPProfile *>(context);
    if (profile.held) {
        XPLMCommandEnd(profile.held);
        profile.held = nullptr;
    }
    return -1;
}

float LaminarMD82PAP3MCPProfile::processHeading(float, float, int, void *context) {
    auto &profile = *static_cast<LaminarMD82PAP3MCPProfile *>(context);
    // Fallback if the post-flight callback did not run.
    if (profile.held) return releaseHeading(0, 0, 0, context);

    // One begin/end pair per detent, across the two phases of one frame.
    int pending = profile.headingSteps.load();
    while (pending) {
        const int direction = pending > 0 ? 1 : -1;
        if (!profile.headingSteps.compare_exchange_weak(pending, pending - direction)) continue;
        const bool up = direction > 0;
        auto cmd = XPLMFindCommand(up ? "sim/autopilot/heading_up" : "sim/autopilot/heading_down");
        if (!cmd) {
            break;
        }
        profile.held = cmd;
        XPLMCommandBegin(cmd);
        break;
    }
    return -1;
}

void LaminarMD82PAP3MCPProfile::updateBrightness(bool powered) {
    const uint8_t brightness = powered ? 180 : 0;
    product->setLedBrightness(PAP3MCPLed::BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, brightness);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, brightness);
}

const std::vector<std::string> &LaminarMD82PAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {power, crs1, crs2, ias, mach, hdg, hdg2, apSource, alt, vs};
    return refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &LaminarMD82PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {0, {"N1 / EPR", "sim/autopilot/autothrottle_n1epr"}},
        {1, {"SPEED", "laminar/md82cmd/autopilot/ias_mach"}},
        {2, {"VNAV", "laminar/md82cmd/autopilot/vnav"}},
        {4, {"HDG SEL", "laminar/md82cmd/autopilot/heading_dial_pull"}},
        {5, {"LNAV", "sim/autopilot/gpss"}},
        {6, {"VOR LOC", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},
        {8, {"ALT HLD", "laminar/md82cmd/autopilot/alt_hold"}},
        {9, {"V/S", "laminar/md82cmd/autopilot/vert_spd"}},
        {10, {"CMD A", apToggle}},
        {14, {"C/O", "sim/autopilot/knots_mach_toggle"}},
        {16, {"ALT INTV", "laminar/md82cmd/autopilot/alt_dial_pull"}},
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

const std::vector<PAP3MCPEncoderDef> &LaminarMD82PAP3MCPProfile::encoderDefs() const {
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

void LaminarMD82PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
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

void LaminarMD82PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    auto refs = Dataref::getInstance();
    const auto &command = button->dataref;
    if (command == "sim/autopilot/heading_up" || command == "sim/autopilot/heading_down") {
        headingSteps.fetch_add(command == "sim/autopilot/heading_up" ? 1 : -1);
        return;
    }
    refs->executeCommand(command.c_str());
}

void LaminarMD82PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i)
        buttonPressed(&button, xplm_CommandBegin);
}

bool LaminarMD82PAP3MCPProfile::handleMomentaryATPress() {
    Dataref::getInstance()->executeCommand(atToggle);
    return true;
}

void LaminarMD82PAP3MCPProfile::handleSwitchChanged(uint8_t offset, uint8_t mask, bool state) {
    auto refs = Dataref::getInstance();
    if (offset == 0x04 && mask == 0x08) {
        refs->executeCommand(state ? "sim/autopilot/fdir_command_bars_on" : "sim/autopilot/fdir_command_bars_off");
    } else if (offset == 0x04 && mask == 0x20) {
        refs->executeCommand(state ? "sim/autopilot/fdir2_command_bars_on" : "sim/autopilot/fdir2_command_bars_off");
    } else if (offset == 0x05 && mask == 0x01 && state) {
        refs->executeCommand("sim/autopilot/servos_off_any");
    } else if (offset == 0x06 && state && (mask == 1 || mask == 2)) {
        if (refs->exists(atSwitch) && (refs->get<float>(atSwitch) > 0.5f) != (mask == 1))
            refs->executeCommand(atToggle);
    }
}
