#pragma once

#include <string>
#include <utility>
#include <vector>
#include "lss/writer.h"

namespace vscode {

    struct File {
        const std::string path;
        const std::string content;
    };

    typedef std::vector<File> Files;

    struct res_t {
        const enum Code {
            OK = 0x00,
            INVALID_LANGNAME
        } code;
        const Files files;
    };

    const std::string extension_id(const std::string& langname);

    res_t write_extension(const std::string& langname, const lss::Schema& style, const std::string& theme);

}
