
#pragma once

#include <string>
#include <string_view>
#include <filesystem>

namespace web_transit {

class TlsUtilities {
public:
  static std::string selfSignCertificate(
    const std::filesystem::path& certPath,
    const std::filesystem::path& keyPath,
    std::string_view subjectName
    );

};

}