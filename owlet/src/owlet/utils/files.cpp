#include <owlet/utils/defer.h>
#include <owlet/utils/files.h>

#include <owlet/types.h>
#include <cstddef>
#include <fstream>
#include <sstream>

#include <stb_image.h>

namespace owlet::utils {

struct StbImage {
  public:
    StbImage(std::string filename, int32 force_channels) : width(0), height(0), channels(0), data(nullptr) {
        data = stbi_load(filename.c_str(),    //
                         &width,              //
                         &height,             //
                         &channels,           //
                         force_channels);
    }

    ~StbImage() { stbi_image_free(data); }

    int32 width;
    int32 height;
    int32 channels;
    unsigned char* data;
};

std::string ReadFile(std::filesystem::path path) {
    std::ifstream file(path, std::ios_base::in);

    std::stringstream buf;
    buf << file.rdbuf();

    return buf.str();
}

Image ReadImage(std::filesystem::path path, int32 channels) {
    StbImage img(path.string(), channels);

    Image result = {
        .width = img.width,
        .height = img.height,
        .channels = img.channels,
        .data = std::vector<std::byte>(img.width * img.height * img.channels),
    };

    for (usize i = 0; i < result.data.size(); i++) {
        result.data[i] = std::byte(img.data[i]);
    }

    return result;
}

}    // namespace owlet::utils
