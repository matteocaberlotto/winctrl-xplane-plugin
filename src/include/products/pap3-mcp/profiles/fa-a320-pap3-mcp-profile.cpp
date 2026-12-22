#include "fa-a320-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <XPLMPlanes.h>
#include <XPLMUtilities.h>

namespace {
constexpr const char *powerRef = "sim/cockpit2/autopilot/autopilot_has_power";
constexpr const char *speedWindow = "sim/cockpit2/autopilot/vnav_speed_window_open";
constexpr const char *headingWindow = "laminar/A333/autopilot/hdg_window_open";
constexpr const char *vsWindow = "laminar/A333/autopilot/vvi_fpa_window_open";
constexpr const char *navDot = "laminar/A333/autopilot/hdg_nav_dot";
// Match the FA FCU: -1 = off, 0 = armed, positive = active.
constexpr const char *athrRef = "sim/cockpit2/autopilot/autothrottle_enabled";
constexpr const char *athrCommand = "laminar/A333/autopilot/a_thr_toggle";
constexpr const char *trkRef = "sim/cockpit2/autopilot/trk_fpa";
constexpr const char *altMode = "sim/cockpit2/autopilot/altitude_mode";

void execute(const char *command) {
    Dataref::getInstance()->executeCommand(command);
}
}

bool FAA320PAP3MCPProfile::IsEligible() {
    // The A320 reuses A333 DataRefs; do not capture the stock A330.
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const bool faFolder = aircraft.find("/fa_a320/") != std::string::npos ||
                          aircraft.find("/mad_a320/") != std::string::npos;
    return faFolder && Dataref::getInstance()->exists(headingWindow);
}

FAA320PAP3MCPProfile::FAA320PAP3MCPProfile(ProductPAP3MCP *product)
    : FAA320PAP3MCPProfile(product, Aircraft::FA320) {}

FAA320PAP3MCPProfile::FAA320PAP3MCPProfile(ProductPAP3MCP *product, Aircraft aircraft)
    : PAP3MCPAircraftProfile(product), stockA333(aircraft == Aircraft::LaminarA333) {
    auto refs = Dataref::getInstance();
    XPLMDebugString(stockA333 ? "[PAP3 Laminar A333] Profile active\n" : "[PAP3 FA A320] Profile active\n");

    // Fixed powered brightness for the initial hardware test; a subsequent
    // version can link the panel and LCD to the cockpit rheostats.
    auto power = [product](bool on) {
        product->setLedBrightness(PAP3MCPLed::BACKLIGHT, on ? 180 : 0);
        product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, on ? 180 : 0);
        product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, on ? 180 : 0);
    };
    refs->monitorExistingDataref<bool>(powerRef, power, this);
    power(refs->get<bool>(powerRef));
    product->setAllLedsEnabled(false);

    auto monitor = [this, refs](const char *name, auto callback) {
        if (!refs->exists(name)) {
            std::string log = stockA333 ? "[PAP3 Laminar A333] DataRef not found: " : "[PAP3 FA A320] DataRef not found: ";
            log += name;
            log += "\n";
            XPLMDebugString(log.c_str());
        }
        refs->monitorExistingDataref<bool>(name, callback, this);
        callback(refs->get<bool>(name));
    };
    auto led = [product, monitor](const char *ref, PAP3MCPLed id) {
        monitor(ref, [product, id](bool on) { product->setLedBrightness(id, on ? 1 : 0); });
    };

    if (stockA333) {
        auto annunciator = [this, refs, product](const char *name, PAP3MCPLed id) {
            auto apply = [product, id](float brightness) {
                product->setLedBrightness(id, brightness > 0.001f ? 1 : 0);
            };
            refs->monitorExistingDataref<float>(name, apply, this);
            apply(refs->get<float>(name));
        };
        annunciator("laminar/A333/annun/autopilot/ap1_mode", PAP3MCPLed::CMD_A);
        annunciator("laminar/A333/annun/autopilot/ap2_mode", PAP3MCPLed::CMD_B);
        annunciator("laminar/A333/annun/autopilot/a_thr_mode", PAP3MCPLed::AT_ARM);
        annunciator("laminar/A333/annun/autopilot/loc_mode", PAP3MCPLed::VORLOC);
        annunciator("laminar/A333/annun/autopilot/appr_mode", PAP3MCPLed::APP);
    } else {
        // FA's AP1/AP2 are independently modelled, even when both use XP's AP1.
        led(refs->exists("laminar/A333/autopilot/ap1_on") ?
            "laminar/A333/autopilot/ap1_on" : "laminar/A333/annun/autopilot/ap1_mode", PAP3MCPLed::CMD_A);
        led(refs->exists("laminar/A333/autopilot/ap2_on") ?
            "laminar/A333/autopilot/ap2_on" : "laminar/A333/annun/autopilot/ap2_mode", PAP3MCPLed::CMD_B);
        if (refs->exists(athrRef)) {
            auto athrLed = [product](int mode) {
                product->setLedBrightness(PAP3MCPLed::AT_ARM, mode >= 0 ? 1 : 0);
            };
            refs->monitorExistingDataref<int>(athrRef, athrLed, this);
            athrLed(refs->get<int>(athrRef));
        }
        led("laminar/A333/annun/autopilot/loc_mode", PAP3MCPLed::VORLOC);
        led("laminar/A333/annun/autopilot/appr_mode", PAP3MCPLed::APP);
    }
    led("sim/cockpit2/autopilot/fms_vnav", PAP3MCPLed::VNAV);
    led(trkRef, PAP3MCPLed::CWS_A);
    led("sim/cockpit2/autopilot/flight_director_command_bars_pilot", PAP3MCPLed::MA_CAPT);
    led("sim/cockpit2/autopilot/flight_director_command_bars_copilot", PAP3MCPLed::MA_FO);

    monitor(speedWindow, [product](bool selected) {
        product->setLedBrightness(PAP3MCPLed::SPEED, selected ? 1 : 0);
        product->setLedBrightness(PAP3MCPLed::N1, selected ? 0 : 1);
    });
    if (refs->exists(navDot)) {
        monitor(navDot, [product](bool managed) {
            product->setLedBrightness(PAP3MCPLed::HDG_SEL, managed ? 0 : 1);
            product->setLedBrightness(PAP3MCPLed::LNAV, managed ? 1 : 0);
        });
    } else {
        monitor(headingWindow, [product](bool selected) {
            product->setLedBrightness(PAP3MCPLed::HDG_SEL, selected ? 1 : 0);
            product->setLedBrightness(PAP3MCPLed::LNAV, selected ? 0 : 1);
        });
    }

    auto vertical = [product](int mode) {
        product->setLedBrightness(PAP3MCPLed::LVL_CHG, mode == 5 ? 1 : 0);
        product->setLedBrightness(PAP3MCPLed::ALT_HLD, mode == 6 ? 1 : 0);
        product->setLedBrightness(PAP3MCPLed::VS, mode == 4 || mode == 19 ? 1 : 0);
    };
    refs->monitorExistingDataref<int>(altMode, vertical, this);
    vertical(refs->get<int>(altMode));
}

const std::vector<std::string> &FAA320PAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> refs = {
        powerRef, speedWindow, headingWindow, vsWindow, trkRef,
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit/autopilot/airspeed_is_mach",
        "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot",
        "sim/cockpit2/autopilot/altitude_dial_ft",
        "sim/cockpit2/autopilot/vvi_dial_fpm",
        "sim/cockpit2/autopilot/fpa"
    };
    static const std::vector<std::string> laminarRefs = {
        powerRef, speedWindow, headingWindow, vsWindow, trkRef,
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit/autopilot/airspeed_is_mach",
        "sim/cockpit/autopilot/heading_mag",
        "sim/cockpit/autopilot/altitude",
        "sim/cockpit/autopilot/vertical_velocity",
        "sim/cockpit2/autopilot/fpa"
    };
    return stockA333 ? laminarRefs : refs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &FAA320PAP3MCPProfile::buttonDefs() const {
    // Reuse the FlightGear Airbus mapping: N1 = managed speed, SPEED = selected.
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {0, {"N1 / managed SPD", "laminar/A333/autopilot/speed_knob_push"}},
        {1, {"SPEED / selected SPD", "laminar/A333/autopilot/speed_knob_pull"}},
        {2, {"VNAV / managed ALT", "laminar/A333/autopilot/altitude_knob_push"}},
        {3, {"LVL CHG / selected ALT", "laminar/A333/autopilot/altitude_knob_pull"}},
        {4, {"HDG SEL / selected HDG", "laminar/A333/autopilot/heading_knob_pull"}},
        {5, {"LNAV / managed HDG", "laminar/A333/autopilot/heading_knob_push"}},
        {6, {"VOR LOC", "sim/autopilot/NAV"}},
        {7, {"APP", "sim/autopilot/approach"}},
        {8, {"ALT HLD / managed ALT", "laminar/A333/autopilot/altitude_knob_push"}},
        {9, {"V/S / selected V/S", "laminar/A333/autopilot/vertical_knob_pull"}},
        {10, {"CMD A / AP1", "sim/autopilot/servos_toggle"}},
        {11, {"CWS A / TRK FPA", "sim/autopilot/trkfpa"}},
        {12, {"CMD B / AP2", "sim/autopilot/servos2_toggle"}},
        {13, {"CWS B / level off", "laminar/A333/autopilot/vertical_knob_push"}},
        {14, {"C/O", "sim/autopilot/knots_mach_toggle"}},
        {15, {"SPD INTV", "laminar/A333/autopilot/speed_knob_push"}},
        {16, {"ALT INTV / EXPED", "laminar/A333/autopilot/exped_push"}},
        {19, {"SPD DEC", "sim/autopilot/airspeed_down"}},
        {20, {"SPD INC", "sim/autopilot/airspeed_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}}
    };
    if (!stockA333) return buttons;
    static const auto laminarButtons = [] {
        auto result = buttons;
        result.at(8) = {"ALT HLD / level off", "sim/autopilot/altitude_hold"};
        result.at(16) = {"ALT INTV / 100-1000 ft", "sim/aircraft/autopilot/alt_step_ft"};
        return result;
    }();
    return laminarButtons;
}

const std::vector<PAP3MCPEncoderDef> &FAA320PAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {1, "SPD", "sim/autopilot/airspeed_up", "sim/autopilot/airspeed_down"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "V/S", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"}
    };
    return encoders;
}

void FAA320PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    data.displayEnabled = refs->getCached<bool>(powerRef);
    data.showCourse = false; // The Airbus FCU has no CRS windows.
    data.showLabels = true;
    data.showLabelsWhenInactive = true;
    data.showDashesWhenInactive = true;
    data.machDigits = 2;
    data.spdMach = refs->getCached<bool>("sim/cockpit/autopilot/airspeed_is_mach");
    data.speed = refs->getCached<float>("sim/cockpit2/autopilot/airspeed_dial_kts_mach");
    data.speedVisible = refs->getCached<bool>(speedWindow);
    data.heading = static_cast<int>(std::round(refs->getCached<float>((stockA333 ? "sim/cockpit/autopilot/heading_mag" : "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot")))) % 360;
    data.headingVisible = refs->getCached<bool>(headingWindow);
    data.altitude = static_cast<int>(refs->getCached<float>((stockA333 ? "sim/cockpit/autopilot/altitude" : "sim/cockpit2/autopilot/altitude_dial_ft")));
    data.altitudeVisible = true;
    data.headingTrk = refs->getCached<bool>(trkRef);
    data.vsFpa = data.headingTrk;
    data.verticalSpeed = refs->getCached<float>(data.vsFpa ?
        "sim/cockpit2/autopilot/fpa" : (stockA333 ? "sim/cockpit/autopilot/vertical_velocity" : "sim/cockpit2/autopilot/vvi_dial_fpm"));
    data.verticalSpeedVisible = refs->getCached<bool>(vsWindow);
}

void FAA320PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    auto refs = Dataref::getInstance();
    if (stockA333 && button->dataref == "sim/aircraft/autopilot/alt_step_ft") {
        // Read the selector on each press, including changes made in the cockpit.
        const auto *step = button->dataref.c_str();
        const float feet = refs->exists(step) ? refs->get<float>(step) : 0.0f;
        const bool coarse = feet == 1000.0f ? true : (feet == 100.0f ? false : lastCoarseStep);
        const char *command = coarse ? "laminar/A333/autopilot/alt_step_left"
                                     : "laminar/A333/autopilot/alt_step_right";
        if (auto handle = XPLMFindCommand(command)) {
            XPLMCommandOnce(handle);
            lastCoarseStep = !coarse;
        } else {
            XPLMDebugString("[PAP3 Laminar A333] ALT INTV step command unavailable\n");
        }
        return;
    }
    if (refs->get<bool>(trkRef)) {
        if (button->dataref == "sim/autopilot/vertical_speed_up") {
            execute("laminar/A333/autopilot/fpa_increase");
            return;
        }
        if (button->dataref == "sim/autopilot/vertical_speed_down") {
            execute("laminar/A333/autopilot/fpa_decrease");
            return;
        }
    }
    execute(button->dataref.c_str());
}

void FAA320PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || delta == 0) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i) {
        buttonPressed(&button, xplm_CommandBegin);
    }
}

bool FAA320PAP3MCPProfile::handleMomentaryATPress() {
    // One physical upward movement is one native Airbus FCU button press.
    // No synthetic switch state: the aircraft owns A/THR state.
    execute(athrCommand);
    return true;
}

void FAA320PAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    if (byteOffset == 0x04 && bitMask == 0x08) {
        execute(state ? "sim/autopilot/fdir_command_bars_on" : "sim/autopilot/fdir_command_bars_off");
    } else if (byteOffset == 0x04 && bitMask == 0x20) {
        execute(state ? "sim/autopilot/fdir2_command_bars_on" : "sim/autopilot/fdir2_command_bars_off");
    } else if (state && byteOffset == 0x05 && bitMask == 0x01) {
        // Same physical down line validated on Matteo's PAP3 with the 737.
        execute("laminar/A333/buttons/capt_sidestick_pb");
    } else if (state && byteOffset == 0x06 && (bitMask == 0x01 || bitMask == 0x02)) {
        // Magnetic/maintained switch: use the same state test as FA's FCU.
        auto refs = Dataref::getInstance();
        if (stockA333) {
            const char *indicator = "laminar/A333/annun/autopilot/a_thr_mode";
            if (refs->exists(indicator) && (refs->get<float>(indicator) > 0.001f) != (bitMask == 0x01)) {
                execute(athrCommand);
            }
            return;
        }
        if (refs->exists(athrRef) &&
            (refs->get<int>(athrRef) >= 0) != (bitMask == 0x01)) {
            execute(athrCommand);
        }
    }
}

bool LaminarA333PAP3MCPProfile::IsEligible() {
    char filename[256] = {};
    char path[2048] = {};
    XPLMGetNthAircraftModel(0, filename, path);
    std::string aircraft(path);
    std::replace(aircraft.begin(), aircraft.end(), '\\', '/');
    std::transform(aircraft.begin(), aircraft.end(), aircraft.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    // The FA A320 and third-party A330s may expose the same A333 namespace.
    return aircraft.ends_with("/laminar research/airbus a330-300/a330.acf");
}
