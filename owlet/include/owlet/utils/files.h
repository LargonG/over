#pragma once

#include <filesystem>
#include <string>

namespace owlet::utils {
std::string ReadFile(std::filesystem::path path);

}    // namespace owlet::utils
