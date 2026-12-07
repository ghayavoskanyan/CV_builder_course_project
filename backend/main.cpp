#include "CVEngine.h"
#include "ApiController.h"
#include <iostream>
#include <string>

namespace {

void printUsage() {
    std::cout << "CV Builder\n"
              << "Usage:\n"
              << "  cv_builder              Run interactive CLI mode\n"
              << "  cv_builder --server     Start JSON API server on port 8080\n"
              << "  cv_builder --server PORT  Start JSON API server on custom port\n"
              << "  cv_builder --server [PORT] --data DIR   Store accounts/CVs in DIR (default: ./data)\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        CVEngine engine;
        engine.run();
        return 0;
    }

    std::string arg1 = argv[1];
    if (arg1 == "--help" || arg1 == "-h") {
        printUsage();
        return 0;
    }

    if (arg1 == "--server" || arg1 == "--api") {
        int port = 8080;
        std::string dataDir = "data";
        for (int i = 2; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--data" && i + 1 < argc) {
                dataDir = argv[++i];
            } else {
                try {
                    port = std::stoi(a);
                } catch (const std::exception&) {
                    std::cerr << "Invalid argument: " << a << "\n";
                    return 1;
                }
            }
        }

        std::cout << "[CV Builder] Data directory: " << dataDir << "\n";
        ApiController controller(dataDir);
        controller.startServer(port);
        return 0;
    }

    if (arg1 == "--cli") {
        CVEngine engine;
        engine.run();
        return 0;
    }

    std::cerr << "Unknown option: " << arg1 << "\n";
    printUsage();
    return 1;
}
