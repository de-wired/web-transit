# WebTransit

![Static Badge](https://img.shields.io/badge/release-v.1.0.0-red)
[![Codacy Badge](https://app.codacy.com/project/badge/Grade/bc7a98a0666f40daa9dd751e582d7342)](https://app.codacy.com?utm_source=gh&utm_medium=referral&utm_content=&utm_campaign=Badge_grade)
![Static Badge](https://img.shields.io/badge/license-MIT-blue)

An RPC-oriented WebTransport server networking library for C++

**samples/basic_server.cpp**
```cpp
#include <web_transit.h>
#include <web_transit/tls.h>

#include <format>
#include <iostream>
#include <string>

using namespace web_transit::types;
using namespace web_transit::data_sizes;

enum class ClientMethods : MethodId {
  SendMessage = 0,
  AskServerQuestion = 1,
  GetServerTimeZone = 2
};

int main() {
  web_transit::ServerSocket socket;

  // set a flush threshold of 128 bytes to prevent memory overflow from oversized client streams
  socket.setMethodStreamLimit(ClientMethods::SendMessage, 128);
  //socket.setMethodStreamLimit(ClientMethods::SendMessage, 4 * MiB);

  // bind a lambda function synchronously over reliable transport (WebTransport bidirectional streams)
  socket.onClientEvent(TransportType::Reliable, ExecutionModel::Sync, ClientMethods::SendMessage, [](const web_transit::ClientEvent &event) {
    const std::string message{event.stream.begin(), event.stream.end()};
    const std::string client{event.getClientAddress()};

    std::cout << client << " said: " << message << '\n';

    return std::format("Hello {}!", client);
  });

  const std::filesystem::path key{"server.key"};
  const std::filesystem::path cert{"server.crt"};

  // self sign a certificate and use the derived hash to allow secure authentication without a CA
  // https://www.w3.org/TR/webtransport/#dom-webtransportoptions-servercertificatehashes
  const std::string hash =
    web_transit::TlsUtilities::selfSignCertificate(
      cert,
      key,
      "WebTransit Server"
      );

  socket.applyCertificate(cert, key);
  socket.listen(8080, "0.0.0.0");

  std::cout << "Certificate hash: " << hash << "\n";
  std::cout << "Server socket listening on port 8080 on host 0.0.0.0\n";

  std::cin.get(); // yield until further console input

  std::cout << "Closing server socket\n";

  socket.close();

  return 0;
}
```
![#f08650](https://placehold.co/4x4/f08650/f08650.png)
**Server**
```terminaloutput
$ ./basic_server
Certificate hash: ea57ae83a0a53cd45c9a2ec0f89bfdeaccf2ffeb47a0b01a290f2bd435b0450f
Server socket listening on port 8080 on host 0.0.0.0
192.168.0.4 said: Hello Server!
```

![#3580bb](https://placehold.co/4x4/3580bb/3580bb.png)
**Client**
```terminaloutput
Connecting...
Promise {<pending>}[[Prototype]]: Promise[[PromiseState]]: "fulfilled"[[PromiseResult]]: undefined
VM146:25 Connected: supports-unreliable
VM146:47 Sending reliable message: {methodId: 0, message: 'Hello Server!', bytes: Uint8Array(18)}bytes: Uint8Array(18) [0, 0, 0, 0, 72, 101, 108, 108, 111, 32, 83, 101, 114, 118, 101, 114, 33, 0, buffer: ArrayBuffer(18), byteLength: 18, byteOffset: 0, length: 18, Symbol(Symbol.toStringTag): 'Uint8Array']message: "Hello Server!"methodId: 0[[Prototype]]: Object
VM146:57 Message sent, waiting for server response
VM146:87 Received response: {message: 'Hello 192.168.0.4!', bytes: Uint8Array(18)}
VM146:92 Test completed successfully
```

*WebTransit is currently very new and may lack documentation in areas,
if there are any lacking QoL features and bugs please report it in issues.*

# Features

- WebTransport bidirectional/unidirectional streams and datagrams
- Lambda-based client method binding
- Synchronous and asynchronous execution models
- Progressively disclosed API library model
- Doxygen documentation

# Extensions
- `#include <web_methods/tls.h>` **Addons for TLS encryption and self-signing certificates with derived hashes**

# Building

**[Linux]**

1. Install OpenSSL
    - Use a suitable package manager available in your distro to install OpenSSL
    ```bash
    sudo apt update
    sudo apt install libssl-dev
    ```
    ```bash
    sudo pacman -Syu
    sudo pacman -S base-devel openssl
    ```
2. Git clone the library into your project
    ```bash
    git clone --recurse-submodules https://github.com/de-wired/web-transit.git
    ```
3. Configure CMakeLists.txt
    ```cmake
    add_subdirectory(web-transit)
    ```
    ```cmake
    target_link_libraries(my-project PRIVATE web_transit)
    ```