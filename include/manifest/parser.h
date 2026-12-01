#pragma once

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>
#include "cst.h"
#include "diag.h"

namespace manifest {

    /** One language of a project, as declared in the manifest. */
    struct Language {
        /** Display name, e.g. `Langmaker Manifest`. */
        const std::string name;
        /** File extension the language claims, without the dot, e.g. `lss`. */
        const std::string file_ext;
        /** Path of the EBNF, relative to the project root; empty when it has none. */
        const std::string syntax;
        /** Path of the GSF, relative to the project root; empty when it has none. */
        const std::string semantics;
        /** Path of the LSS, relative to the project root; empty when it has none. */
        const std::string style;

        /** A syntax parser can be generated for this language. */
        bool has_syntax() const { return this->syntax.size() > 0; }
        /** An AST parser can be generated for this language. */
        bool has_semantics() const { return this->semantics.size() > 0; }
        /** The language has a style sheet, so it can be highlighted. */
        bool has_style() const { return this->style.size() > 0; }
        /** The language is read by a parser, not by regular expressions only. */
        bool is_parsed() const { return this->has_syntax(); }

        /** The identifier of the language: its name, lowercased and dashed. */
        const std::string id() const;

        /** The C++ namespace of the language: its id, with underscores. */
        const std::string ns() const;

        const std::string to_str() const {
            std::ostringstream ss;
            ss << this->name << ' ' << this->file_ext << ": syntax '" << this->syntax << "', semantics '" << this->semantics << "', style '" << this->style << "'";
            return ss.str();
        }
    };

    struct Schema {
        const std::string name;
        const std::string version;
        const std::string author;
        const std::vector<Language> languages;

        /** The language declared with that name or id, or nullptr. */
        const Language* find_language(const std::string& name) const;
        /** The language that claims a file extension, or nullptr. */
        const Language* find_language_by_ext(const std::string& ext) const;

        const std::string to_str() const {
            std::ostringstream ss;
            ss << this->name << ' ' << this->version << " by " << this->author << std::endl;
            for (const auto& it : this->languages) ss << it.to_str() << std::endl;
            return ss.str();
        }
    };

    struct res_t {
        const enum Code {
            OK = 0x00,
            SYNTAX_ERROR,
            MISSING_NAME,
            MISSING_VERSION,
            MISSING_AUTHOR,
            NO_LANGUAGE,
            DUPLICATE_LANGUAGE,
            DUPLICATE_FILE_EXT,
            MISSING_FILE_EXT,
            SEMANTICS_WITHOUT_SYNTAX,
            UNKNOWN_FIELD
        } code;
        const Schema* schema = nullptr;
        const diag::Errors errors;
    };

    const CSTNode parse(std::string def);
    const res_t build(const std::string& def);

}
