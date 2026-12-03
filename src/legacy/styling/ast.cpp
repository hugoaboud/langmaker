#include "styling/nodes.h"
#include "util/string.h"
#include "semantics/impl.h"

_SMT_UNION(lss_ast::Declaration,
  _SMT_CASE(lss_ast::TypeDecl, _SMT_P(2, { "declaration", 0 }, { "type_decl", 0 }))
  _SMT_CASE(lss_ast::ModifierDecl, _SMT_P(2, { "declaration", 0 }, { "modifier_decl", 0 }))
  _SMT_CASE(lss_ast::AssignDecl, _SMT_P(2, { "declaration", 0 }, { "assign_decl", 0 }))
)

namespace lss_ast {

static constexpr auto _fields_TypeDecl = std::make_tuple(
    _SMT_FIELD_RULE(TypeDecl, params, TypeParam, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 6 }))),
    _SMT_FIELD_TEXT(TypeDecl, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 1 })))
);

  _SMT_NODE_CONTINUE(TypeDecl, _fields_TypeDecl)

static constexpr auto _fields_ModifierDecl = std::make_tuple(
    _SMT_FIELD_RULE(ModifierDecl, params, ModifierParam, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 6 }))),
    _SMT_FIELD_TEXT(ModifierDecl, name, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 1 })))
);

  _SMT_NODE_CONTINUE(ModifierDecl, _fields_ModifierDecl)

static constexpr auto _fields_AssignDecl = std::make_tuple(
    _SMT_FIELD_RULE(AssignDecl, params, AssignParam, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 5 }))),
    _SMT_FIELD_TEXT(AssignDecl, scope, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { "scope", 0 })))
);

  _SMT_NODE_CONTINUE(AssignDecl, _fields_AssignDecl)

static constexpr auto _fields_TypeParam = std::make_tuple(
    _SMT_FIELD_TEXT(TypeParam, value, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 5 }))),
    _SMT_FIELD_TEXT(TypeParam, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 1 })))
);

  _SMT_NODE_CONTINUE(TypeParam, _fields_TypeParam)

static constexpr auto _fields_ModifierParam = std::make_tuple(
    _SMT_FIELD_TEXT(ModifierParam, value, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 5 }))),
    _SMT_FIELD_TEXT(ModifierParam, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 1 })))
);

  _SMT_NODE_CONTINUE(ModifierParam, _fields_ModifierParam)

static constexpr auto _fields_AssignParam = std::make_tuple(
    _SMT_FIELD_REF(AssignParam, modifiers, _SMT_A(2, "ModifierDecl", "name"), _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(2, { "modifier", 0 }, { nullptr, 3 }))),
    _SMT_FIELD_REF(AssignParam, type, _SMT_A(2, "TypeDecl", "name"), _SMT_OPT, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 5 }))),
    _SMT_FIELD_TEXT(AssignParam, key, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 1 })))
);

  _SMT_NODE_CONTINUE(AssignParam, _fields_AssignParam)

static constexpr auto _fields_Grammar = std::make_tuple(
    _SMT_FIELD_UNION(Grammar, declarations, Declaration, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { "grammar_0", 0 })))
);

  _SMT_ROOT_NODE_CONTINUE(Grammar, _fields_Grammar)


}

