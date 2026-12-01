#include "manifest/nodes.h"
#include "util/string.h"
#include "semantics/impl.h"

namespace manifest_ast {

static constexpr auto _fields_Field = std::make_tuple(
    _SMT_FIELD_TEXT(Field, value, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 5))),
    _SMT_FIELD_TEXT(Field, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 1)))
);

  _SMT_NODE(Field, _fields_Field)

static constexpr auto _fields_Language = std::make_tuple(
    _SMT_FIELD_RULE(Language, fields, Field, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P2("language_5", 0, "field", 0))),
    _SMT_FIELD_TEXT(Language, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 1)))
);

  _SMT_NODE(Language, _fields_Language)

static constexpr auto _fields_Manifest = std::make_tuple(
    _SMT_FIELD_RULE(Manifest, languages, Language, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("languages", 0, "languages_5", 0, "language", 0))),
    _SMT_FIELD_RULE(Manifest, fields, Field, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P2("grammar_0", 0, "field", 0)))
);

  _SMT_NODE(Manifest, _fields_Manifest)


}

