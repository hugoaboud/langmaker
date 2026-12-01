#include "styling/nodes.h"
#include "util/string.h"
#include "semantics/impl.h"

namespace lss_ast {

static constexpr auto _fields_TypeDecl = std::make_tuple(
    _SMT_FIELD_RULE(TypeDecl, params, Param, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "type_decl", 0, nullptr, 6))),
    _SMT_FIELD_TEXT(TypeDecl, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "type_decl", 0, nullptr, 1)))
);

  _SMT_NODE(TypeDecl, _fields_TypeDecl)

static constexpr auto _fields_ModifierDecl = std::make_tuple(
    _SMT_FIELD_RULE(ModifierDecl, params, Param, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "modifier_decl", 0, nullptr, 6))),
    _SMT_FIELD_TEXT(ModifierDecl, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "modifier_decl", 0, nullptr, 1)))
);

  _SMT_NODE(ModifierDecl, _fields_ModifierDecl)

static constexpr auto _fields_AssignDecl = std::make_tuple(
    _SMT_FIELD_RULE(AssignDecl, params, AssignParam, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "assign_decl", 0, nullptr, 5))),
    _SMT_FIELD_TEXT(AssignDecl, scope, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P3("declaration", 0, "assign_decl", 0, "scope", 0)))
);

  _SMT_NODE(AssignDecl, _fields_AssignDecl)

static constexpr auto _fields_Param = std::make_tuple(
    _SMT_FIELD_TEXT(Param, value, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 5))),
    _SMT_FIELD_TEXT(Param, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 1)))
);

  _SMT_NODE(Param, _fields_Param)

static constexpr auto _fields_AssignParam = std::make_tuple(
    _SMT_FIELD_RULE(AssignParam, modifiers, ModifierRef, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1("modifier", 0))),
    _SMT_FIELD_TEXT(AssignParam, type, _SMT_OPT, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 5))),
    _SMT_FIELD_TEXT(AssignParam, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 1)))
);

  _SMT_NODE(AssignParam, _fields_AssignParam)

static constexpr auto _fields_ModifierRef = std::make_tuple(
    _SMT_FIELD_TEXT(ModifierRef, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1(nullptr, 3)))
);

  _SMT_NODE(ModifierRef, _fields_ModifierRef)

static constexpr auto _fields_Grammar = std::make_tuple(
    _SMT_FIELD_RULE(Grammar, declarations, Declaration, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P1("grammar_0", 0)))
);

  _SMT_NODE(Grammar, _fields_Grammar)

  _SMT_UNION(Declaration,
    _SMT_CASE(TypeDecl, _fields_TypeDecl)
    _SMT_CASE(ModifierDecl, _fields_ModifierDecl)
    _SMT_CASE(AssignDecl, _fields_AssignDecl)
  )


}

