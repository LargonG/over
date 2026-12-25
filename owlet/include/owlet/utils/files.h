#pragma once

#include <filesystem>
#include <string>

#include <owlet/types.h>

namespace owlet::utils {
struct Image {
  public:
    int32 width;
    int32 height;
    int32 channels;
    std::vector<std::byte> data;
};

std::string ReadFile(std::filesystem::path path);
Image ReadImage(std::filesystem::path path, int32 channels = 0);

}    // namespace owlet::utils
