
#include <web_transit/tls.h>

#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/sha.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>

namespace web_transit {

namespace {

using PKey = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using X509Cert = std::unique_ptr<X509, decltype(&X509_free)>;
using FileStream = std::unique_ptr<FILE, decltype(&fclose)>;
using X509Ext = std::unique_ptr<
  X509_EXTENSION,
  decltype(&X509_EXTENSION_free)
>;

}

std::string TlsUtilities::selfSignCertificate(
  const std::filesystem::path &certPath,
  const std::filesystem::path &keyPath,
  const std::string_view subjectName
  ) {
  const X509Cert cert{X509_new(), X509_free};
  const PKey key{EVP_EC_gen("P-256"), EVP_PKEY_free};

  if (!cert || !key)
    throw std::runtime_error("Failed to generate cert or key");

  X509_set_version(cert.get(), 2);
  ASN1_INTEGER_set(X509_get_serialNumber(cert.get()), 1);
  X509_gmtime_adj(X509_getm_notBefore(cert.get()), -300);
  X509_gmtime_adj(X509_getm_notAfter(cert.get()), 7 * 24 * 60 * 60);

  X509_NAME* name = X509_get_subject_name(cert.get());
  X509_NAME_add_entry_by_txt(
    name,
    "CN",
    MBSTRING_ASC,
    reinterpret_cast<const unsigned char*>(subjectName.data()), // doesn't need to be null terminated as size is provided
    static_cast<int>(subjectName.size()),
    -1,
    0);

  X509_set_issuer_name(cert.get(), name);
  X509_set_pubkey(cert.get(), key.get());

  X509V3_CTX extCtx{};

  X509V3_set_ctx(
    &extCtx,
    cert.get(),
    cert.get(),
    nullptr,
    nullptr,
    0
  );

  const auto addExtension = [&](const int nid, const char* value) {
    const X509Ext extension{
      X509V3_EXT_conf_nid(
        nullptr,
        &extCtx,
        nid,
        value
        ),
      X509_EXTENSION_free
    };

    if (!extension)
      throw std::runtime_error("Failed to create X.509 extension");

    if (X509_add_ext(cert.get(), extension.get(), -1) != 1)
      throw std::runtime_error("Failed to add X.509 extension");
  };

  addExtension(
      NID_basic_constraints,
      "critical,CA:FALSE"
  );

  addExtension(
      NID_subject_alt_name,
      "IP:192.168.0.21"
  );

  if (X509_sign(cert.get(), key.get(), EVP_sha256()) == 0)
    throw std::runtime_error("Failed to sign X.509 certificate");

  {
    const FileStream file{fopen(keyPath.c_str(), "wb"), fclose};
    if (!file)
      throw std::runtime_error("Failed to open server.key");

    if (PEM_write_PrivateKey(file.get(), key.get(),
      nullptr,
      nullptr,
      0,
      nullptr,
      nullptr) == 0
      )
      throw std::runtime_error("Failed to write server.key");
  }

  {
    const FileStream file{fopen(certPath.c_str(), "wb"), fclose};
    if (!file)
      throw std::runtime_error("Failed to open server.crt");

    if (PEM_write_X509(file.get(), cert.get()) == 0)
      throw std::runtime_error("Failed to write server.crt");
  }

  unsigned char* der = nullptr;
  const int len = i2d_X509(cert.get(), &der);
  if (len < 0 || !der)
    throw std::runtime_error("Failed to serialize certificate to DER");

  unsigned char hash[SHA256_DIGEST_LENGTH];
  SHA256(der, len, hash);
  OPENSSL_free(der);

  std::ostringstream out;
  for (const unsigned char byte : hash)
    out << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);

  return std::move(out).str();
}

}