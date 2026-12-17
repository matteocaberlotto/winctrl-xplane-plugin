#include "laminar-737-pap3-mcp-profile.h"

#include "appstate.h"
#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <XPLMUtilities.h>

Laminar737PAP3MCPProfile::Laminar737PAP3MCPProfile(ProductPAP3MCP *product) : PAP3MCPAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<std::vector<float>>("sim/cockpit2/electrical/instrument_brightness_ratio_manual", [product](const std::vector<float> &brightness) {
        if (brightness.size() >= 16) {
            bool hasPower = Dataref::getInstance()->get<bool>("sim/cockpit2/autopilot/autopilot_has_power");
            uint8_t target = hasPower ? brightness[15] * 255 : 0;
            product->setLedBrightness(PAP3MCPLed::BACKLIGHT, target);
            product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, target);
            product->forceStateSync();
        }
    },
        this);

    // The device starts with the general annunciator brightness at zero.
    // Keep this separate from panel/LCD backlighting: a dark MCP can still
    // have illuminated mode annunciators.
    auto dataref = Dataref::getInstance();
    dataref->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autopilot_has_power", [product](bool poweredOn) {
        product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, poweredOn ? 180 : 0);
        Dataref::getInstance()->executeChangedCallbacksForDataref("sim/cockpit2/electrical/instrument_brightness_ratio_manual");
    },
        this);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS,
        dataref->get<bool>("sim/cockpit2/autopilot/autopilot_has_power") ? 180 : 0);

    // Read the aircraft's own MCP annunciator states, not the last button
    // pressed: the lights also follow mouse commands and automatic mode changes.
    // Some B738 variants expose the same annunciator with a different suffix.
    struct LedMapping {
        PAP3MCPLed led;
        const char *primary;
        const char *alternate = nullptr;
    };
    static const LedMapping mappings[] = {
        {PAP3MCPLed::N1,      "laminar/B738/autopilot/n1_status",           "laminar/B738/autopilot/n1_status1"},
        {PAP3MCPLed::SPEED,   "laminar/B738/autopilot/speed_status1",       "laminar/B738/autopilot/speed_status"},
        {PAP3MCPLed::VNAV,    "laminar/B738/autopilot/vnav_status1",        "laminar/B738/autopilot/vnav_status"},
        {PAP3MCPLed::LVL_CHG, "laminar/B738/autopilot/lvl_chg_status"},
        {PAP3MCPLed::HDG_SEL, "laminar/B738/autopilot/hdg_sel_status"},
        {PAP3MCPLed::LNAV,    "laminar/B738/autopilot/lnav_status"},
        {PAP3MCPLed::VORLOC,  "laminar/B738/autopilot/vorloc_status"},
        {PAP3MCPLed::APP,     "laminar/B738/autopilot/app_status"},
        {PAP3MCPLed::ALT_HLD, "laminar/B738/autopilot/alt_hld_status"},
        {PAP3MCPLed::VS,      "laminar/B738/autopilot/vs_status"},
        {PAP3MCPLed::CMD_A,   "laminar/B738/autopilot/cmd_a_status"},
        {PAP3MCPLed::CWS_A,   "laminar/B738/autopilot/cws_a_status"},
        {PAP3MCPLed::CMD_B,   "laminar/B738/autopilot/cmd_b_status"},
        {PAP3MCPLed::CWS_B,   "laminar/B738/autopilot/cws_b_status"},
        {PAP3MCPLed::AT_ARM,  "laminar/B738/autopilot/autothrottle_status", "laminar/B738/autopilot/autothrottle_status1"},
        {PAP3MCPLed::MA_CAPT, "laminar/B738/autopilot/master_capt_status"},
        {PAP3MCPLed::MA_FO,   "laminar/B738/autopilot/master_fo_status"},
    };

    for (const auto &mapping : mappings) {
        const char *ref = mapping.primary;
        if (!dataref->exists(ref) && mapping.alternate && dataref->exists(mapping.alternate)) {
            ref = mapping.alternate;
        }

        // Register even a not-yet-present DataRef: the monitor can resolve it
        // later if aircraft initialization is still in progress.
        std::string message = "[PAP3 Laminar 737] LED DataRef ";
        message += ref;
        message += dataref->exists(ref) ? " found\n" : " not found\n";
        XPLMDebugString(message.c_str());

        auto updateLed = [product, led = mapping.led](int status) {
            product->setLedBrightness(led, status > 0 ? 1 : 0);
        };
        dataref->monitorExistingDataref<int>(ref, updateLed, this);
        updateLed(dataref->get<int>(ref));
    }
}

bool Laminar737PAP3MCPProfile::IsEligible() {
    return Dataref::getInstance()->exists("laminar/B738/autopilot/cmd_a_status") && Dataref::getInstance()->exists("zibomod/Aircraft_Path") == false;
}

const std::vector<std::string> &Laminar737PAP3MCPProfile::displayDatarefs() const {
    static std::vector<std::string> datarefs = {
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit/autopilot/heading_mag",
        "sim/cockpit2/autopilot/altitude_dial_ft",
        "sim/cockpit2/autopilot/vvi_dial_fpm",
        "sim/cockpit/radios/nav1_obs_degm",
        "sim/cockpit/radios/nav2_obs_degm",
        "sim/cockpit2/autopilot/autopilot_has_power"};
    return datarefs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &Laminar737PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {0, {"N1", "sim/autopilot/FMS"}}, // N1 equivalent
        {1, {"SPEED", "sim/autopilot/autothrottle_on"}},
        {2, {"VNAV", "sim/autopilot/FMS"}}, // VNAV equivalent
        {3, {"LVL CHG", "sim/autopilot/level_change"}},
        {4, {"HDG SEL", "sim/autopilot/heading"}},
        {5, {"LNAV", "sim/autopilot/gpss"}}, // LNAV equivalent
        {6, {"VOR LOC", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},

        {8, {"ALT HLD", "sim/autopilot/altitude_hold"}},
        {9, {"V/S", "sim/autopilot/vertical_speed"}},
        {10, {"CMD A", "sim/autopilot/servos_on"}},
        {11, {"CWS A", "sim/autopilot/cwsa"}},
        {12, {"CMD B", "sim/autopilot/servos2_on"}},
        {13, {"CWS B", "sim/autopilot/cwsb"}},

        // Encoder rotations (exposed as button pairs by the hardware)
        {17, {"CRS CAPT DEC", "sim/radios/obs1_down"}},
        {18, {"CRS CAPT INC", "sim/radios/obs1_up"}},
        {19, {"SPD DEC", "sim/autopilot/airspeed_down"}},
        {20, {"SPD INC", "sim/autopilot/airspeed_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {25, {"CRS FO DEC", "sim/radios/obs2_down"}},
        {26, {"CRS FO INC", "sim/radios/obs2_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}};
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &Laminar737PAP3MCPProfile::encoderDefs() const {
    static std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CRS CAPT", "sim/radios/obs1_up", "sim/radios/obs1_down"},
        {1, "SPD", "sim/autopilot/airspeed_up", "sim/autopilot/airspeed_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "V/S", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
        {5, "CRS FO", "sim/radios/obs2_up", "sim/radios/obs2_down"}};
    return encoders;
}

void Laminar737PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    // Use getCached() for performance
    auto dataref = Dataref::getInstance();
    data.speed = dataref->getCached<float>("sim/cockpit2/autopilot/airspeed_dial_kts_mach");
    data.heading = static_cast<int>(dataref->getCached<float>("sim/cockpit/autopilot/heading_mag"));
    data.altitude = static_cast<int>(dataref->getCached<float>("sim/cockpit2/autopilot/altitude_dial_ft"));
    data.verticalSpeed = dataref->getCached<float>("sim/cockpit2/autopilot/vvi_dial_fpm");
    data.verticalSpeedVisible = true; // Always show for Laminar
    data.crsCapt = static_cast<int>(dataref->getCached<float>("sim/cockpit/radios/nav1_obs_degm"));
    data.crsFo = static_cast<int>(dataref->getCached<float>("sim/cockpit/radios/nav2_obs_degm"));

    data.digitA = false;
    data.digitB = false;

    // Check if displays should be enabled based on power
    data.displayEnabled = dataref->getCached<bool>("sim/cockpit2/autopilot/autopilot_has_power");
}

void Laminar737PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty()) {
        return;
    }

    if (button->datarefType == PAP3MCPDatarefType::EXECUTE_CMD_ONCE) {
        if (phase == xplm_CommandBegin) {
            Dataref::getInstance()->executeCommand(button->dataref.c_str());
        }
    }
}

void Laminar737PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || delta == 0) {
        return;
    }

    const char *cmd = (delta > 0) ? encoder->incCmd.c_str() : encoder->decCmd.c_str();
    int steps = std::abs(static_cast<int>(delta));

    for (int i = 0; i < steps; i++) {
        Dataref::getInstance()->executeCommand(cmd);
    }
}
