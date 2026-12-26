
#pragma once

#include <string>
#include <string_view>
#include <filesystem>

namespace web_transit::tls {

std::string selfSignCertificate(
  std::string_view subjectName,
  const std::filesystem::path& certPath,
  const std::filesystem::path& keyPath
);

}