#include <owlet/utils/files.h>

#include <fstream>
#include <sstream>

namespace owlet::utils {

std::string ReadFile(std::filesystem::path path) {
    std::ifstream file(path, std::ios_base::in);

    std::stringstream buf;
    buf << file.rdbuf();

    return buf.str();
}

}    // namespace owlet::utils
