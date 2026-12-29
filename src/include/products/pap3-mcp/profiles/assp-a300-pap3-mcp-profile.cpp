#include "assp-a300-pap3-mcp-profile.h"
#include "dataref.h"
#include "product-pap3-mcp.h"
#include <algorithm>
#include <cmath>
#include <XPLMDataAccess.h>

namespace {
constexpr auto vs = "poshah/A300/sys/afcs/control/selected_vspd_fpm";
constexpr auto light = "poshah/A300/lights/afcs_panel";
constexpr const char *drums[][3] = {
    {"poshah/A300/sys/afcs/display/course1_100_anim", "poshah/A300/sys/afcs/display/course1_10_anim", "poshah/A300/sys/afcs/display/course1_1_anim"},
    {"poshah/A300/sys/afcs/display/speed_100_anim", "poshah/A300/sys/afcs/display/speed_10_anim", "poshah/A300/sys/afcs/display/speed_1_anim"},
    {"poshah/A300/sys/afcs/display/heading_100_anim", "poshah/A300/sys/afcs/display/heading_10_anim", "poshah/A300/sys/afcs/display/heading_1_anim"},
    {"poshah/A300/sys/afcs/display/altitude_10000_anim", "poshah/A300/sys/afcs/display/altitude_1000_anim", "poshah/A300/sys/afcs/display/altitude_100_anim"},
    {"poshah/A300/sys/afcs/display/course2_100_anim", "poshah/A300/sys/afcs/display/course2_10_anim", "poshah/A300/sys/afcs/display/course2_1_anim"},
};
struct Lamp { PAP3MCPLed id; const char *ref; };
constexpr Lamp indicators[] = {
    {PAP3MCPLed::CMD_A, "poshah/A300/sys/afcs/fpi/cmd"},
    {PAP3MCPLed::HDG_SEL, "poshah/A300/sys/afcs/fpi/hdg_sel"},
    {PAP3MCPLed::SPEED, "poshah/A300/sys/afcs/fpi/spd_sel"},
    {PAP3MCPLed::N1, "poshah/A300/sys/afcs/fpi/n1"},
    {PAP3MCPLed::ALT_HLD, "poshah/A300/sys/afcs/fpi/alt"},
    {PAP3MCPLed::VS, "poshah/A300/sys/afcs/fpi/vspd"},
    {PAP3MCPLed::LNAV, "poshah/A300/sys/afcs/fpi/nav"},
    {PAP3MCPLed::VORLOC, "poshah/A300/sys/afcs/fpi/vl_green"},
    {PAP3MCPLed::APP, "poshah/A300/sys/afcs/fpi/gs_green"},
};
}

bool ASSPA300PAP3MCPProfile::IsEligible() {
    return XPLMFindCommand("poshah/A300/commands/afcs/hdg_up") ||
           XPLMFindCommand("poshah/A300/hotas/06_fmc/c/ir");
}

ASSPA300PAP3MCPProfile::ASSPA300PAP3MCPProfile(ProductPAP3MCP *product)
    : PAP3MCPAircraftProfile(product) {
    product->setAllLedsEnabled(false);
    product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, 180);
    product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, 180);
    XPLMRegisterFlightLoopCallback(applyVS, -1, this);
}

ASSPA300PAP3MCPProfile::~ASSPA300PAP3MCPProfile() {
    XPLMUnregisterFlightLoopCallback(applyVS, this);
}

float ASSPA300PAP3MCPProfile::applyVS(float, float, int, void *ctx) {
    const int steps = static_cast<ASSPA300PAP3MCPProfile *>(ctx)->vsSteps.exchange(0);
    if (!steps) return -1;
    auto ref = XPLMFindDataRef(vs);
    if (!ref || !XPLMCanWriteDataRef(ref)) return -1;
    auto types = XPLMGetDataRefTypes(ref);
    auto change = [steps](double value) {
        return std::clamp(value + steps * 100.0, -6000.0, 6000.0);
    };
    if (types & xplmType_Float) XPLMSetDataf(ref, change(XPLMGetDataf(ref)));
    else if (types & xplmType_Double) XPLMSetDatad(ref, change(XPLMGetDatad(ref)));
    else if (types & xplmType_Int) XPLMSetDatai(ref, change(XPLMGetDatai(ref)));
    return -1;
}

const std::vector<std::string> &ASSPA300PAP3MCPProfile::displayDatarefs() const {
    static const auto refs = [] {
        std::vector<std::string> names{vs, light};
        for (auto &row : drums)
            for (auto ref : row) names.emplace_back(ref);
        for (auto &lamp : indicators) names.emplace_back(lamp.ref);
        return names;
    }();
    return refs;
}

void ASSPA300PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto refs = Dataref::getInstance();
    auto read = [refs](const char *name) { return refs->getCached<float>(name); };
    // Read the aircraft's mechanical windows, including preselected values.
    auto window = [&](int row) {
        int value = 0;
        for (auto name : drums[row]) {
            const int digit = static_cast<int>(std::floor(read(name) + 0.001f));
            value = value * 10 + (digit % 10 + 10) % 10;
        }
        return value;
    };
    data = PAP3MCPDisplayData{};
    data.displayEnabled = true;
    data.showCourse = true;
    data.crsCapt = window(0);
    data.speed = window(1);
    data.heading = window(2);
    data.altitude = window(3) * 100;
    data.crsFo = window(4);
    data.verticalSpeed = read(vs);
    data.verticalSpeedVisible = refs->exists(vs);

    for (auto &lamp : indicators) {
        const bool on = read(lamp.ref) > 0.5f;
        auto &old = lamps[static_cast<unsigned>(lamp.id)];
        if (old != on) product->setLedBrightness(lamp.id, on ? 1 : 0);
        old = on;
    }
    const int level = std::lround(180 * std::clamp(read(light), 0.0f, 1.0f));
    if (level != panelBrightness) product->setLedBrightness(PAP3MCPLed::BACKLIGHT, level);
    panelBrightness = level;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &ASSPA300PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {17, {"CRS CAPT DEC", "poshah/A300/commands/afcs/crs1_down"}},
        {18, {"CRS CAPT INC", "poshah/A300/commands/afcs/crs1_up"}},
        {19, {"IAS DEC", "poshah/A300/commands/afcs/spd_down"}},
        {20, {"IAS INC", "poshah/A300/commands/afcs/spd_up"}},
        {21, {"HDG DEC", "poshah/A300/commands/afcs/hdg_down"}},
        {22, {"HDG INC", "poshah/A300/commands/afcs/hdg_up"}},
        {23, {"ALT DEC", "poshah/A300/commands/afcs/alt_down"}},
        {24, {"ALT INC", "poshah/A300/commands/afcs/alt_up"}},
        {25, {"CRS FO DEC", "poshah/A300/commands/afcs/crs2_down"}},
        {26, {"CRS FO INC", "poshah/A300/commands/afcs/crs2_up"}},
        {38, {"VS DEC", "vs_down"}},
        {39, {"VS INC", "vs_up"}}
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &ASSPA300PAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CAPT CRS", "poshah/A300/commands/afcs/crs1_up", "poshah/A300/commands/afcs/crs1_down"},
        {1, "IAS", "poshah/A300/commands/afcs/spd_up", "poshah/A300/commands/afcs/spd_down"},
        {2, "HDG", "poshah/A300/commands/afcs/hdg_up", "poshah/A300/commands/afcs/hdg_down"},
        {3, "ALT", "poshah/A300/commands/afcs/alt_up", "poshah/A300/commands/afcs/alt_down"},
        {4, "VS", "vs_up", "vs_down"},
        {5, "FO CRS", "poshah/A300/commands/afcs/crs2_up", "poshah/A300/commands/afcs/crs2_down"}
    };
    return encoders;
}

void ASSPA300PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || phase != xplm_CommandBegin || button->dataref.empty()) return;
    if (button->dataref == "vs_up") ++vsSteps;
    else if (button->dataref == "vs_down") --vsSteps;
    else Dataref::getInstance()->executeCommand(button->dataref.c_str());
}

void ASSPA300PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || !delta) return;
    PAP3MCPButtonDef button{encoder->name, delta > 0 ? encoder->incCmd : encoder->decCmd};
    for (int i = 0; i < std::abs(static_cast<int>(delta)); ++i)
        buttonPressed(&button, xplm_CommandBegin);
}
