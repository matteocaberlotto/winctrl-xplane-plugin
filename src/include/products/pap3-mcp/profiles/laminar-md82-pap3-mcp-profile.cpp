#include "laminar-md82-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <XPLMProcessing.h>
#include <XPLMDataAccess.h>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

namespace {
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
    XPLMDebugString("[PAP3 Laminar MD-82] Alpha 6 active\n");
    auto refs = Dataref::getInstance();
    product->setAllLedsEnabled(false);
    refs->monitorExistingDataref<bool>(power, [this](bool on) {
        updateBrightness(on);
    }, this);
    updateBrightness(refs->get<bool>(power));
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

void LaminarMD82PAP3MCPProfile::traceHeading(const char *phase) {
    auto read = [](const char *name) {
        auto ref = XPLMFindDataRef(name);
        return ref ? XPLMGetDataf(ref) : -1.0f;
    };
    char msg[180];
    std::snprintf(msg, sizeof(msg),
        "[PAP3 MD82 HDG] A6 %s capt=%.2f fo=%.2f dial=%.2f\n",
        phase, read(hdg), read(hdg2), read("laminar/md82/autopilot/heading_dial"));
    XPLMDebugString(msg);
}

// Release after the physics pass, before the next frame can repeat the input.
float LaminarMD82PAP3MCPProfile::releaseHeading(float, float, int, void *context) {
    auto &profile = *static_cast<LaminarMD82PAP3MCPProfile *>(context);
    if (profile.held) {
        if (profile.trace) profile.traceHeading("held");
        XPLMCommandEnd(profile.held);
        profile.held = nullptr;
        if (profile.trace) {
            profile.traceHeading("released");
            profile.settle = 3;
        }
    }
    return -1;
}

float LaminarMD82PAP3MCPProfile::processHeading(float, float, int, void *context) {
    auto &profile = *static_cast<LaminarMD82PAP3MCPProfile *>(context);
    // Fallback if the post-flight callback did not run.
    if (profile.held) return releaseHeading(0, 0, 0, context);
    if (profile.settle && --profile.settle == 0) profile.traceHeading("settled");

    // One begin/end pair per detent, across the two phases of one frame.
    int pending = profile.headingSteps.load();
    while (pending) {
        const int direction = pending > 0 ? 1 : -1;
        if (!profile.headingSteps.compare_exchange_weak(pending, pending - direction)) continue;
        const bool up = direction > 0;
        auto cmd = XPLMFindCommand(up ? "sim/autopilot/heading_up" : "sim/autopilot/heading_down");
        profile.settle = 0;
        profile.trace = profile.logBudget > 0;
        if (profile.trace) --profile.logBudget;
        if (!cmd) {
            if (profile.trace) profile.traceHeading("command-missing");
            break;
        }
        if (profile.trace) profile.traceHeading(up ? "before-up" : "before-down");
        profile.held = cmd;
        XPLMCommandBegin(cmd);
        if (profile.trace) profile.traceHeading("begin");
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
        {4, {"HDG SEL", "laminar/md82cmd/autopilot/heading_dial_pull"}},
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
