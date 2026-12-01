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

static manifest::res_t::Code check_languages(diag::Errors& errors, const std::vector<manifest::Language>& languages) {
    std::unordered_set<std::string> names;
    std::unordered_set<std::string> extensions;

    for (const auto& it : languages) {
        if (it.id().size() == 0) {
            errors.push_back(diag::ast_error(err::Code::LMNFT_NO_LANGUAGE_NAME));
            return err::Code::LMNFT_NO_LANGUAGE;
        }

        if (names.count(it.id()) > 0) {
            errors.push_back(diag::ast_error(err::Code::LMNFT_DUPLICATE_LANGUAGE, { it.name }));
            return err::Code::LMNFT_DUPLICATE_LANGUAGE;
        }
        names.insert(it.id());

        if (it.file_ext.size() == 0) {
            errors.push_back(diag::ast_error(err::Code::LMNFT_MISSING_FILE_EXT, { it.name }));
            return err::Code::LMNFT_MISSING_FILE_EXT;
        }

        if (extensions.count(it.file_ext) > 0) {
            errors.push_back(diag::ast_error(err::Code::LMNFT_DUPLICATE_FILE_EXT, { it.file_ext, it.name }));
            return err::Code::LMNFT_DUPLICATE_FILE_EXT;
        }
        extensions.insert(it.file_ext);

        // a semantics needs a syntax: the CST it reads has to come from somewhere
        if (it.has_semantics() && !it.has_syntax()) {
            errors.push_back(diag::ast_error(err::Code::LMNFT_SEMANTICS_WITHOUT_SYNTAX, { it.name }));
            return err::Code::LMNFT_SEMANTICS_WITHOUT_SYNTAX;
        }
    }

    return err::Code::OK;
}

/*
    Build
*/

const manifest::res_t manifest::build(const std::string& def) {
    auto cst = manifest::parse(def);
    cst_set_parents(cst);
    if (cst.has_errors()) {
        return {
            .code = err::Code::LMNFT_SYNTAX_ERROR,
            .errors = diag::from_cst(cst, (uint32_t) def.size(), "manifest")
        };
    }

    const manifest_ast::Manifest ast(cst, def);

    diag::Errors errors;
    if (ast.has_errors()) {
        for (const auto& it : reported_errors(ast.errors())) errors.push_back(it);
        return {
            .code = err::Code::LMNFT_SYNTAX_ERROR,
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
        errors.push_back(diag::ast_error(err::Code::LMNFT_UNKNOWN_FIELD, { field->key }));
        return { .code = err::Code::LMNFT_UNKNOWN_FIELD, .errors = errors };
    }

    if (name.size() == 0) {
        errors.push_back(diag::ast_error(err::Code::LMNFT_MISSING_NAME));
        return { .code = err::Code::LMNFT_MISSING_NAME, .errors = errors };
    }
    if (version.size() == 0) {
        errors.push_back(diag::ast_error(err::Code::LMNFT_MISSING_VERSION));
        return { .code = err::Code::LMNFT_MISSING_VERSION, .errors = errors };
    }
    if (author.size() == 0) {
        errors.push_back(diag::ast_error(err::Code::LMNFT_MISSING_AUTHOR));
        return { .code = err::Code::LMNFT_MISSING_AUTHOR, .errors = errors };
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
            errors.push_back(diag::ast_error(err::Code::LMNFT_UNKNOWN_LANGUAGE_FIELD, { field->key, it->name }));
            return { .code = err::Code::LMNFT_UNKNOWN_FIELD, .errors = errors };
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
        errors.push_back(diag::ast_error(err::Code::LMNFT_NO_LANGUAGE));
        return { .code = err::Code::LMNFT_NO_LANGUAGE, .errors = errors };
    }

    auto code = check_languages(errors, languages);
    if (code != err::Code::OK) {
        return { .code = code, .errors = errors };
    }

    auto schema = new manifest::Schema{
        .name = name,
        .version = version,
        .author = author,
        .languages = languages
    };

    return {
        .code = err::Code::OK,
        .schema = schema
    };
}
