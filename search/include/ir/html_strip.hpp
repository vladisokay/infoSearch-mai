#pragma once
#include <string>
#include <string_view>

namespace ir {


std::string html_to_text(std::string_view html);

std::string html_extract_title(std::string_view html);

}
