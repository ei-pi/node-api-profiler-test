#include "styler.h"
#include <map>
#include <regex>


static const std::map<std::string, unsigned short> color_map{
    {"black", 30},         {"red", 31},          {"green", 32},
    {"yellow", 33},        {"blue", 34},         {"magenta", 35},
    {"cyan", 36},          {"white", 37},        {"normal", 39},

    {"black_bright", 90},  {"red_bright", 91},   {"green_bright", 92},
    {"yellow_bright", 93}, {"blue_bright", 94},  {"magenta_bright", 95},
    {"cyan_bright", 96},   {"white_bright", 97}, {"normal_bright", 39},
};

inline constexpr char CSI = '\x1b';
inline constexpr std::string CODE_START{CSI, '['};
inline constexpr std::string CODE_REGEX_START{CSI, '\\', '['};
inline constexpr std::string CLOSING_CODE = CODE_START + "39m";

static const std::regex CLOSING_REGEX {CODE_REGEX_START + "39m"};

std::string style_text(const std::string &color_name, const std::string& target) {
    // return target;
    const unsigned short code = color_map.at(color_name);

    const std::string opening{CODE_START + std::to_string(code) + 'm'};
    const std::string body{std::regex_replace(target, CLOSING_REGEX, opening)};

    return opening + body + CLOSING_CODE;
}
