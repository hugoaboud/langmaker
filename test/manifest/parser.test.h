#pragma once
#include "../lib/test.h"
#include "manifest/parser.h"

#define MANIFEST_DEF \
    "name: Langmaker\n" \
    "version: 1.0.0\n" \
    "author: Hugo Aboud\n" \
    "\n" \
    "languages:\n" \
    "  Langmaker Manifest:\n" \
    "    file_ext: langmaker\n" \
    "    syntax: lmnft.ebnf\n" \
    "    semantics: lmnft.gsf\n" \
    "    style: style/lmnft.lss\n" \
    "  EBNF:\n" \
    "    file_ext: ebnf\n" \
    "    style: style/ebnf.lss\n"

qb_suite(test_manifest_parser, "manifest > parser", {

    qb_describe("Build", {

        qb_test("name, version, author and languages", {
            auto res = manifest::build(MANIFEST_DEF);
            qb_assert(res.code == manifest::res_t::Code::OK)
            qb_assert(res.schema->name == "Langmaker")
            qb_assert(res.schema->version == "1.0.0")
            qb_assert(res.schema->author == "Hugo Aboud")
            qb_assert(res.schema->languages.size() == 2)
            delete res.schema;
        })

        qb_test("a language and its files", {
            auto res = manifest::build(MANIFEST_DEF);
            const auto& language = res.schema->languages[0];
            qb_assert(language.name == "Langmaker Manifest")
            qb_assert(language.file_ext == "langmaker")
            qb_assert(language.syntax == "lmnft.ebnf")
            qb_assert(language.semantics == "lmnft.gsf")
            qb_assert(language.style == "style/lmnft.lss")
            qb_assert(language.has_syntax())
            qb_assert(language.has_semantics())
            qb_assert(language.has_style())
            delete res.schema;
        })

        qb_test("a language without a parser", {
            auto res = manifest::build(MANIFEST_DEF);
            const auto& language = res.schema->languages[1];
            qb_assert(language.name == "EBNF")
            qb_assert(!language.has_syntax())
            qb_assert(!language.has_semantics())
            qb_assert(language.has_style())
            delete res.schema;
        })

        qb_test("the id and the namespace of a language", {
            auto res = manifest::build(MANIFEST_DEF);
            qb_assert(res.schema->languages[0].id() == "langmaker-manifest")
            qb_assert(res.schema->languages[0].ns() == "langmaker_manifest")
            qb_assert(res.schema->languages[1].id() == "ebnf")
            delete res.schema;
        })

        qb_test("lookup by name, id and file extension", {
            auto res = manifest::build(MANIFEST_DEF);
            qb_assert(res.schema->find_language("EBNF") != nullptr)
            qb_assert(res.schema->find_language("ebnf") != nullptr)
            qb_assert(res.schema->find_language("missing") == nullptr)
            qb_assert(res.schema->find_language_by_ext("langmaker") != nullptr)
            qb_assert(res.schema->find_language_by_ext("lss") == nullptr)
            delete res.schema;
        })

        qb_test("blank lines and a field at any place", {
            auto res = manifest::build(
                "version: 2.0.0\n"
                "name: Tiny\n"
                "author: Someone\n"
                "\n"
                "languages:\n"
                "\n"
                "  Tiny:\n"
                "\n"
                "    file_ext: tiny\n"
            );
            qb_assert(res.code == manifest::res_t::Code::OK)
            qb_assert(res.schema->version == "2.0.0")
            qb_assert(res.schema->languages[0].file_ext == "tiny")
            delete res.schema;
        })

        qb_test("to_str", {
            auto res = manifest::build(MANIFEST_DEF);
            qb_assert(res.schema->to_str().find("Langmaker 1.0.0 by Hugo Aboud") != std::string::npos)
            delete res.schema;
        })
    })

    qb_describe("Errors", {

        qb_test("missing name, must fail", {
            auto res = manifest::build("version: 1.0.0\nauthor: A\nlanguages:\n  X:\n    file_ext: x\n");
            qb_assert(res.code == manifest::res_t::Code::MISSING_NAME)
            qb_assert(res.schema == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].message == "Missing 'name' in the manifest")
        })

        qb_test("missing version, must fail", {
            auto res = manifest::build("name: X\nauthor: A\nlanguages:\n  X:\n    file_ext: x\n");
            qb_assert(res.code == manifest::res_t::Code::MISSING_VERSION)
            qb_assert(res.errors[0].message == "Missing 'version' in the manifest")
        })

        qb_test("missing author, must fail", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nlanguages:\n  X:\n    file_ext: x\n");
            qb_assert(res.code == manifest::res_t::Code::MISSING_AUTHOR)
            qb_assert(res.errors[0].message == "Missing 'author' in the manifest")
        })

        qb_test("unknown top level field, must fail", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nauthor: A\nlicense: MIT\nlanguages:\n  X:\n    file_ext: x\n");
            qb_assert(res.code == manifest::res_t::Code::UNKNOWN_FIELD)
            qb_assert(res.errors[0].message == "Unknown field 'license' in the manifest")
        })

        qb_test("unknown language field, must fail", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nauthor: A\nlanguages:\n  X:\n    file_ext: x\n    color: red\n");
            qb_assert(res.code == manifest::res_t::Code::UNKNOWN_FIELD)
            qb_assert(res.errors[0].message == "Unknown field 'color' of language 'X'")
        })

        qb_test("no language, must fail", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nauthor: A\nlanguages:\n");
            qb_assert(res.code != manifest::res_t::Code::OK)
            qb_assert(res.schema == nullptr)
        })

        qb_test("a language needs a file extension", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nauthor: A\nlanguages:\n  X:\n    syntax: x.ebnf\n");
            qb_assert(res.code == manifest::res_t::Code::MISSING_FILE_EXT)
            qb_assert(res.errors[0].message == "Language 'X' has no 'file_ext'")
        })

        qb_test("two languages cannot claim one extension", {
            auto res = manifest::build(
                "name: X\nversion: 1.0.0\nauthor: A\n"
                "languages:\n  One:\n    file_ext: x\n  Two:\n    file_ext: x\n"
            );
            qb_assert(res.code == manifest::res_t::Code::DUPLICATE_FILE_EXT)
            qb_assert(res.errors[0].message == "Duplicate file extension 'x' of language 'Two'")
        })

        qb_test("two languages with one id, must fail", {
            auto res = manifest::build(
                "name: X\nversion: 1.0.0\nauthor: A\n"
                "languages:\n  Two:\n    file_ext: a\n  two:\n    file_ext: b\n"
            );
            qb_assert(res.code == manifest::res_t::Code::DUPLICATE_LANGUAGE)
        })

        qb_test("a semantics without a syntax, must fail", {
            auto res = manifest::build("name: X\nversion: 1.0.0\nauthor: A\nlanguages:\n  X:\n    file_ext: x\n    semantics: x.gsf\n");
            qb_assert(res.code == manifest::res_t::Code::SEMANTICS_WITHOUT_SYNTAX)
            qb_assert(res.errors[0].message == "Language 'X' has a semantics but no syntax")
        })

        qb_test("a manifest without languages, must fail", {
            const std::string def = "name: X\nversion: 1.0.0\nauthor: A\n";
            auto res = manifest::build(def);
            qb_assert(res.code == manifest::res_t::Code::SYNTAX_ERROR)
            qb_assert(res.errors.size() > 0)
            qb_assert(res.errors.back().message == "Parsing stopped here, the manifest is incomplete")
        })
    })
})
