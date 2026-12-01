#include <cctype>
#include <string>
#include <unordered_set>
#include <vector>
#include "manifest/parser.h"
#include "manifest/nodes.h"
#include "util/string.h"

/*
    AST Parsers
*/

const std::string manifest::Language::id() const {
    std::string out;
    for (const auto it : this->name) {
        const unsigned char ch = (unsigned char) it;
        if (std::islower(ch) || std::isdigit(ch)) out += (char) ch;
        else if (std::isupper(ch)) out += (char) std::tolower(ch);
        else if (out.size() > 0 && out.back() != '-') out += '-';
    }
    while (out.size() > 0 && out.back() == '-') out.pop_back();
    if (out.size() == 0) return "";
    if (!std::islower((unsigned char) out.front()) && !std::isdigit((unsigned char) out.front())) out = "lang-" + out;
    return out;
}

const std::string manifest::Language::ns() const {
    std::string out = this->id();
    for (auto& it : out) {
        if (it == '-') it = '_';
    }
    return out;
}

const manifest::Language* manifest::Schema::find_language(const std::string& name) const {
    for (const auto& it : this->languages) {
        if (it.name == name) return &it;
        if (it.id() == name) return &it;
    }
    return nullptr;
}

const manifest::Language* manifest::Schema::find_language_by_ext(const std::string& ext) const {
    for (const auto& it : this->languages) {
        if (it.file_ext == ext) return &it;
    }
    return nullptr;
}

/*
    Validation
*/

static void ast_error(diag::Errors& errors, const std::string& message) {
    errors.push_back({ .kind = diag::Error::Kind::AST, .message = message });
}

static manifest::res_t::Code check_languages(diag::Errors& errors, const std::vector<manifest::Language>& languages) {
    std::unordered_set<std::string> names;
    std::unordered_set<std::string> extensions;

    for (const auto& it : languages) {
        if (it.id().size() == 0) {
            ast_error(errors, "A language of the manifest has no usable name");
            return manifest::res_t::Code::NO_LANGUAGE;
        }

        if (names.count(it.id()) > 0) {
            ast_error(errors, "Duplicate language '" + it.name + "' in the manifest");
            return manifest::res_t::Code::DUPLICATE_LANGUAGE;
        }
        names.insert(it.id());

        if (it.file_ext.size() == 0) {
            ast_error(errors, "Language '" + it.name + "' has no 'file_ext'");
            return manifest::res_t::Code::MISSING_FILE_EXT;
        }

        if (extensions.count(it.file_ext) > 0) {
            ast_error(errors, "Duplicate file extension '" + it.file_ext + "' of language '" + it.name + "'");
            return manifest::res_t::Code::DUPLICATE_FILE_EXT;
        }
        extensions.insert(it.file_ext);

        // a semantics needs a syntax: the CST it reads has to come from somewhere
        if (it.has_semantics() && !it.has_syntax()) {
            ast_error(errors, "Language '" + it.name + "' has a semantics but no syntax");
            return manifest::res_t::Code::SEMANTICS_WITHOUT_SYNTAX;
        }
    }

    return manifest::res_t::Code::OK;
}

/*
    Build
*/

const manifest::res_t manifest::build(const std::string& def) {
    auto cst = manifest::parse(def);
    cst_set_parents(cst);
    if (cst.has_errors()) {
        std::vector<CSTError> cst_errors;
        cst.collect_errors(cst_errors);

        diag::Errors errors;
        for (const auto& it : cst_errors) {
            errors.push_back({ .kind = diag::Error::Kind::CST, .pos = it.pos, .message = it.message });
        }
        const uint32_t stop = cst.end > 0 ? cst.end : (uint32_t) def.size();
        errors.push_back({ .kind = diag::Error::Kind::CST, .pos = stop, .message = "Parsing stopped here, the manifest is incomplete" });
        return {
            .code = manifest::res_t::Code::SYNTAX_ERROR,
            .errors = errors
        };
    }

    const manifest_ast::Manifest ast(cst, def);

    diag::Errors errors;
    if (ast.has_errors()) {
        for (const auto& it : ast.errors) errors.push_back({ .kind = diag::Error::Kind::AST, .pos = it.pos, .message = it.message });
        return {
            .code = manifest::res_t::Code::SYNTAX_ERROR,
            .errors = errors
        };
    }

    std::string name = "";
    std::string version = "";
    std::string author = "";

    for (const auto* field : ast.fields) {
        if (field == nullptr) continue;
        if (field->key == "name") { name = field->value; continue; }
        if (field->key == "version") { version = field->value; continue; }
        if (field->key == "author") { author = field->value; continue; }
        ast_error(errors, "Unknown field '" + field->key + "' in the manifest");
        return { .code = manifest::res_t::Code::UNKNOWN_FIELD, .errors = errors };
    }

    if (name.size() == 0) {
        ast_error(errors, "Missing 'name' in the manifest");
        return { .code = manifest::res_t::Code::MISSING_NAME, .errors = errors };
    }
    if (version.size() == 0) {
        ast_error(errors, "Missing 'version' in the manifest");
        return { .code = manifest::res_t::Code::MISSING_VERSION, .errors = errors };
    }
    if (author.size() == 0) {
        ast_error(errors, "Missing 'author' in the manifest");
        return { .code = manifest::res_t::Code::MISSING_AUTHOR, .errors = errors };
    }

    std::vector<manifest::Language> languages;
    for (const auto* it : ast.languages) {
        if (it == nullptr) continue;

        std::string file_ext = "";
        std::string syntax = "";
        std::string semantics = "";
        std::string style = "";

        for (const auto* field : it->fields) {
            if (field == nullptr) continue;
            if (field->key == "file_ext") { file_ext = field->value; continue; }
            if (field->key == "syntax") { syntax = field->value; continue; }
            if (field->key == "semantics") { semantics = field->value; continue; }
            if (field->key == "style") { style = field->value; continue; }
            ast_error(errors, "Unknown field '" + field->key + "' of language '" + it->name + "'");
            return { .code = manifest::res_t::Code::UNKNOWN_FIELD, .errors = errors };
        }

        languages.push_back({
            .name = it->name,
            .file_ext = file_ext,
            .syntax = syntax,
            .semantics = semantics,
            .style = style
        });
    }

    if (languages.size() == 0) {
        ast_error(errors, "The manifest declares no language");
        return { .code = manifest::res_t::Code::NO_LANGUAGE, .errors = errors };
    }

    auto code = check_languages(errors, languages);
    if (code != manifest::res_t::Code::OK) {
        return { .code = code, .errors = errors };
    }

    auto schema = new manifest::Schema{
        .name = name,
        .version = version,
        .author = author,
        .languages = languages
    };

    return {
        .code = manifest::res_t::Code::OK,
        .schema = schema
    };
}
