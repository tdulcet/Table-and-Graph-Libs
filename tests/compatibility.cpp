#include "graphs.hpp"
#include "tables.hpp"
#include <iostream>
#include <sstream>
#include <vector>

int main() {
    if (tglib_platform::display_width(L"ABC", 3) != 3 ||
        graphs::strcol("ABC") != 3 || tables::strcol("ABC") != 3 ||
        tglib_platform::display_width(L"\n", 1) != -1) return 1;
#ifdef _WIN32
    if (tglib_platform::display_width(L"a\u0301", 2) != 1 ||
        tglib_platform::display_width(L"\u4e2d", 1) != 2 ||
        tglib_platform::display_width(L"\U0001f600", 2) != 2) return 4;
#endif
    auto dimensions = tglib_platform::terminal_size();
    if (!dimensions.ws_col || !dimensions.ws_row ||
        graphs::outputcolor(graphs::color_red).front() != '\x1b') return 2;

    std::ostringstream result;
    graphs::options options{.ostr = result, .check = false};
    options.color = graphs::color_default;
    options.xunits = graphs::units_number;
    options.yunits = graphs::units_number;
    const std::vector<std::vector<double>> points{{0, 0.6}, {1, 0.9}, {2, 1.2}};
    if (graphs::plot(10, 40, 0, 2, 0, 2, points, options) || result.str().empty()) return 3;
    std::cout << "Compatibility checks passed\n";
}
