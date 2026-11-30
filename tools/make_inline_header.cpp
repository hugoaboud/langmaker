#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

/*
    Bundles the headers listed on the command line into a single generated
    header of string macros, so generated languages always inline the exact
    implementation langmaker was built with.

    Usage: make-inline <output> <path>=<macro> [<path>=<macro> ...]
*/

const std::string read(const std::string& path) {
    std::cout << " - Reading '" << path << "'" << std::endl;

    std::ifstream file(path);
    std::ostringstream buf;
    buf << file.rdbuf();
    std::string str = buf.str();
    file.close();
    std::cout << "   - size: " << str.size() << " bytes" << std::endl;

    if (str.size() == 0) {
        std::cout << "   ERROR: File empty or not found." << std::endl;
        return "";
    }

    return str;
}

void replace(
    std::string& str,
    const std::string& from,
    const std::string& to)
{
    auto&& pos = str.find(from, size_t{});
    while (pos != std::string::npos)
    {
        str.replace(pos, from.length(), to);
        pos = str.find(from, pos + to.length());
    }
}

const std::string encode(const std::string& str) {
    auto out = std::string(str);
    replace(out, "\\", "\\\\");
    replace(out, "\"", "\\\"");
    replace(out, "\n", "\\n\" \\\n\"");
    return "\"" + out + "\"";
}

struct Asset {
    const std::string path;
    const std::string macro;
};

int main(int argc, char* argv[]) {

    if (argc < 3) {
        std::cout << "ERROR: Usage: make-inline <output> <path>=<macro> [<path>=<macro> ...]" << std::endl;
        return 1;
    }

    const std::string output = argv[1];

    std::vector<Asset> assets;
    for (int i = 2; i < argc; i++) {
        const std::string arg = argv[i];
        const auto pos = arg.rfind('=');
        if (pos == std::string::npos) {
            std::cout << "ERROR: Invalid asset '" << arg << "', expected <path>=<macro>." << std::endl;
            return 1;
        }
        assets.push_back({ .path = arg.substr(0, pos), .macro = arg.substr(pos + 1) });
    }

    std::ofstream file(output);
    if (!file.is_open()) {
        std::cout << "ERROR: Cannot write inline header at '" << output << "'." << std::endl;
        return 1;
    }

    for (const auto& asset : assets) {
        auto content = read(asset.path);
        if (content.size() == 0) {
            std::cout << "ERROR: Cannot inline '" << asset.path << "'." << std::endl;
            return 1;
        }
        std::cout << " - Inlining '" << asset.path << "' as " << asset.macro << std::endl;
        file << "#define " << asset.macro << ' ' << encode(content) << std::endl;
    }

    file.close();
    std::cout << " - Writing inline header at '" << output << "'" << std::endl;

    return 0;
}
