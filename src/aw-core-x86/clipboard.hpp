#pragma once

#include <string>
#include <string_view>

namespace aw::nt {

bool CopyFromClipboard(std::string& outText);
bool CopyToClipboard(std::string_view text);

} // namespace aw::nt
