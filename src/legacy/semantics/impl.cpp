#include "semantics/parser.h"

#include "syntax/impl.h"

namespace semantics {

const CSTNode* parse_ws(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_rule_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_rule_transformer_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_variant(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_variant_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_map_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_list_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_single_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_root(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_transform(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_rule(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_rule_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_cst(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_letter(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ast(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ast_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ruleset_rule(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ruleset_rule_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ruleset_rule_2(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ruleset(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ruleset_4(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_op_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ref_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_shaper(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_shaper_2(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_comment(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_term(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_term_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_term_0_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_selector_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_text(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_word(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_word_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_word_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_spchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_number(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ast_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ast_selector_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_caret(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);


_STX_RULE(ws,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 160 || ch == 32 || ch == 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("ws")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("ws") }
}
)

_STX_RULE(rule_transformer,RULE,
  if (ti == 0) _STX_TERM_RULE(rule_transformer_0,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("rule_transformer")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("rule_transformer") }
}
)

_STX_RULE(rule_transformer_0,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'#'")
  )
  if (ti == 1) _STX_TERM_RULE(word,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'#'") }
  else if (ti <= 1) { _STX__FAIL("word") }
}
)

_STX_RULE(variant,RULE,
  if (ti == 0) _STX_TERM_RULE(transform,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("transform")
  )
  if (ti == 1) _STX_TERM_RULE(variant_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("transform") }
}
)

_STX_RULE(variant_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "|", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'|'")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_RULE(transform,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("transform")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("'|'") }
  else if (ti <= 3) { _STX__FAIL("transform") }
}
)

_STX_RULE(prop,RULE,
  if (ti == 0) _STX_TERM_RULE(single_prop,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(list_prop,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(map_prop,4,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 6) _STX_TERM_RULE(eol,6,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(map_prop,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'='")
  )
  if (ti == 6) _STX_TERM_RULE(ws,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 7) _STX_TERM_LITERAL(7, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 8) _STX_TERM_RULE(ws,8,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 9) _STX_TERM_RULE(selector,9,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("selector")
  )
  if (ti == 10) _STX_TERM_RULE(ws,10,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 11) _STX_TERM_LITERAL(11, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
  )
  if (ti == 12) _STX_TERM_RULE(ws,12,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 13) _STX_TERM_RULE(variant,13,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("variant")
  )
  if (ti == 14) _STX_TERM_RULE(eol,14,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
  else if (ti <= 1) { _STX__FAIL("'{'") }
  else if (ti <= 2) { _STX__FAIL("'}'") }
  else if (ti <= 5) { _STX__FAIL("'='") }
  else if (ti <= 7) { _STX__FAIL("'{'") }
  else if (ti <= 9) { _STX__FAIL("selector") }
  else if (ti <= 11) { _STX__FAIL("'}'") }
  else if (ti <= 13) { _STX__FAIL("variant") }
  else if (ti <= 14) { _STX__FAIL("eol") }
}
)

_STX_RULE(list_prop,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'['")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("']'")
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'='")
  )
  if (ti == 6) _STX_TERM_RULE(ws,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 7) _STX_TERM_RULE(variant,7,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("variant")
  )
  if (ti == 8) _STX_TERM_RULE(eol,8,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
  else if (ti <= 1) { _STX__FAIL("'['") }
  else if (ti <= 2) { _STX__FAIL("']'") }
  else if (ti <= 5) { _STX__FAIL("'='") }
  else if (ti <= 7) { _STX__FAIL("variant") }
  else if (ti <= 8) { _STX__FAIL("eol") }
}
)

_STX_RULE(single_prop,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'='")
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_RULE(variant,5,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("variant")
  )
  if (ti == 6) _STX_TERM_RULE(eol,6,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
  else if (ti <= 3) { _STX__FAIL("'='") }
  else if (ti <= 5) { _STX__FAIL("variant") }
  else if (ti <= 6) { _STX__FAIL("eol") }
}
)

_STX_RULE(root,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'['")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_RULE(word,2,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 3) _STX_TERM_RULE(ws,3,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("']'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'['") }
  else if (ti <= 2) { _STX__FAIL("word") }
  else if (ti <= 4) { _STX__FAIL("']'") }
}
)

_STX_RULE(transformer,RULE,
  if (ti == 0) _STX_TERM_RULE(op_transformer,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(rule_transformer,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(ref_transformer,4,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(transform,RULE,
  if (ti == 0) _STX_TERM_RULE(transformer,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("transformer")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "(", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'('")
  )
  if (ti == 3) _STX_TERM_RULE(ws,3,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_RULE(cst,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_RULE(ws,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_LITERAL(6, ")", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("')'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("transformer") }
  else if (ti <= 2) { _STX__FAIL("'('") }
  else if (ti <= 6) { _STX__FAIL("')'") }
}
)

_STX_RULE(rule,RULE,
  if (ti == 0) _STX_TERM_RULE(ast,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("ast")
  )
  if (ti == 1) _STX_TERM_RULE(rule_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(1),
    _STX__ELSE_MANY_CONTINUE(1, "rule")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("ast") }
  else if (ti <= 1 && (seen & ((uint64_t) 1 << 1)) == 0) { _STX__FAIL("rule") }
}
)

_STX_RULE(rule_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(prop,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("prop")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("prop") }
}
)

_STX_RULE(cst,RULE,
  if (ti == 0) _STX_TERM_RULE(shaper,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(selector,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(letter,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 97 && ch <= 122) || (ch >= 65 && ch <= 90),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("letter")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("letter") }
}
)

_STX_RULE(ast,RULE,
  if (ti == 0) _STX_TERM_RULE(ast_0,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("ast")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 3) _STX_TERM_RULE(eol,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("ast") }
  else if (ti <= 2) { _STX__FAIL("':'") }
  else if (ti <= 3) { _STX__FAIL("eol") }
}
)

_STX_RULE(ast_0,GROUP,
  if (ti == 0) _STX_TERM_RULE(word,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(root,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(ruleset_rule,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_RULE(ruleset_rule_1,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_RULE(ruleset_rule_2,2,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
}
)

_STX_RULE(ruleset_rule_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "(", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'('")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_RULE(selector,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, ")", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("')'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("'('") }
  else if (ti <= 5) { _STX__FAIL("')'") }
}
)

_STX_RULE(ruleset_rule_2,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_RULE(selector,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("selector")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("':'") }
  else if (ti <= 3) { _STX__FAIL("selector") }
}
)

_STX_RULE(ruleset,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "<", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'<'")
  )
  if (ti == 3) _STX_TERM_RULE(eol,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 4) _STX_TERM_RULE(ruleset_4,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(4),
    _STX__ELSE_MANY_CONTINUE(4, "ruleset")
  )
  if (ti == 5) _STX_TERM_RULE(ws,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_LITERAL(6, ">", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'>'")
  )
  if (ti == 7) _STX_TERM_RULE(eol,7,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
  else if (ti <= 2) { _STX__FAIL("'<'") }
  else if (ti <= 3) { _STX__FAIL("eol") }
  else if (ti <= 4 && (seen & ((uint64_t) 1 << 4)) == 0) { _STX__FAIL("ruleset") }
  else if (ti <= 6) { _STX__FAIL("'>'") }
  else if (ti <= 7) { _STX__FAIL("eol") }
}
)

_STX_RULE(ruleset_4,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(ruleset_rule,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("ruleset_rule")
  )
  if (ti == 2) _STX_TERM_RULE(eol,2,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("ruleset_rule") }
  else if (ti <= 2) { _STX__FAIL("eol") }
}
)

_STX_RULE(grammar,GRAMMAR,
while(i < n) {
  const uint32_t from = i;
  if (ti == 0) skipped_errors.clear();
  if (ti == 0) _STX_TERM_RULE(grammar_0,0,
    _STX__ON_ERROR_GRAMMAR,
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    ti++;
    continue;
  )
  else {
    ti = 0;
    if (i == from) {
      if (!skipping) {
        skipping = true;
        if (skipped_errors.size() == 0) {
          errors.push_back({ .code = err::Code::CST_UNEXPECTED_TEXT, .pos = i, .pi = 0, .ti = 0, .ref = "grammar" });
        }
        for (const auto& it : skipped_errors) errors.push_back(it);
      }
      skipped_errors.clear();
      i++;
    }
    else {
      skipping = false;
    }
    continue;
  }
}
,
if (i == start) { failed = true; }
if (children.size() == 0 && errors.size() == 0) {
  errors.push_back({ .code = err::Code::CST_REQUIRED_TERM, .pos = start, .pi = 0, .ti = 0, .ref = "grammar" });
}
)

_STX_RULE(grammar_0,GROUP,
  if (ti == 0) _STX_TERM_RULE(rule,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(ruleset,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(eol,4,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(op_transformer,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "text_of", 7,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "value_of", 8,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "exists", 6,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 6) _STX_TERM_LITERAL(6, "choice", 6,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'choice'")
  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(ref_transformer,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "ref", 3,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'ref'")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "<", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'<'")
  )
  if (ti == 3) _STX_TERM_RULE(ws,3,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_RULE(ast_selector,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("ast_selector")
  )
  if (ti == 5) _STX_TERM_RULE(ws,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_LITERAL(6, ">", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'>'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'ref'") }
  else if (ti <= 2) { _STX__FAIL("'<'") }
  else if (ti <= 4) { _STX__FAIL("ast_selector") }
  else if (ti <= 6) { _STX__FAIL("'>'") }
}
)

_STX_RULE(shaper,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 1) _STX_TERM_RULE(eol,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 2) _STX_TERM_RULE(shaper_2,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(2),
    _STX__ELSE_MANY_CONTINUE(2, "shaper")
  )
  if (ti == 3) _STX_TERM_RULE(ws,3,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'{'") }
  else if (ti <= 1) { _STX__FAIL("eol") }
  else if (ti <= 2 && (seen & ((uint64_t) 1 << 2)) == 0) { _STX__FAIL("shaper") }
  else if (ti <= 4) { _STX__FAIL("'}'") }
}
)

_STX_RULE(shaper_2,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(word,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_RULE(cst,5,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("cst")
  )
  if (ti == 6) _STX_TERM_RULE(eol,6,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("word") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 5) { _STX__FAIL("cst") }
  else if (ti <= 6) { _STX__FAIL("eol") }
}
)

_STX_RULE(comment,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "/", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'/'")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "/", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'/'")
  )
  if (ti == 2) _STX_TERM_RULE(text,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'/'") }
  else if (ti <= 1) { _STX__FAIL("'/'") }
}
)

_STX_RULE(term,RULE,
  if (ti == 0) _STX_TERM_RULE(term_0,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(number,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(caret,4,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(term_0,GROUP,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_RULE(term_0_1,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
}
)

_STX_RULE(term_0_1,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'['")
  )
  if (ti == 1) _STX_TERM_RULE(number,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("number")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("']'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'['") }
  else if (ti <= 1) { _STX__FAIL("number") }
  else if (ti <= 2) { _STX__FAIL("']'") }
}
)

_STX_RULE(selector,RULE,
  if (ti == 0) _STX_TERM_RULE(term,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
  )
  if (ti == 1) _STX_TERM_RULE(selector_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("term") }
}
)

_STX_RULE(selector_1,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, ".", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'.'")
  )
  if (ti == 1) _STX_TERM_RULE(term,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'.'") }
  else if (ti <= 1) { _STX__FAIL("term") }
}
)

_STX_RULE(text,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 9 || (ch >= 32 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("text")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("text") }
}
)

_STX_RULE(word,RULE,
  if (ti == 0) _STX_TERM_RULE(word_0,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_RULE(word_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
}
)

_STX_RULE(word_0,GROUP,
  if (ti == 0) _STX_TERM_RULE(letter,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(spchar,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(word_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(letter,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(spchar,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(number,4,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  else break;
,
if (!matched) {
  if (alternative_errors.size() > 0) {
    for (const auto& it : alternative_errors) { errors.push_back(it); }
    if (alternative_end > fail_end) { fail_end = alternative_end; }
  }
  failed = true;
}
)

_STX_RULE(spchar,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 95,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("spchar")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("spchar") }
}
)

_STX_RULE(number,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 48 && ch <= 57),
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    _STX__ELSE_MANY_CONTINUE(0, "number")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0 && (seen & ((uint64_t) 1 << 0)) == 0) { _STX__FAIL("number") }
}
)

_STX_RULE(ast_selector,RULE,
  if (ti == 0) _STX_TERM_RULE(word,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  if (ti == 1) _STX_TERM_RULE(ast_selector_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("word") }
}
)

_STX_RULE(ast_selector_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, ".", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'.'")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_RULE(word,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("word")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("'.'") }
  else if (ti <= 3) { _STX__FAIL("word") }
}
)

_STX_RULE(caret,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "^", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'^'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'^'") }
}
)

_STX_RULE(eol,RULE,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(comment,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_CHARMAP(2,
    ch == 10 || ch == 13 || ch == 0,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 2) { _STX__FAIL("eol") }
}
)

const CSTNode parse(std::string def, syntax::Context* context) {
  const uint32_t size = (uint32_t) def.size();
  if (def.size() == 0 || (def.back() != '\n' && def.back() != '\r')) def += '\n';
  syntax::Context declared;
  syntax::Context& ctx = context == nullptr ? declared : *context;
  const CSTNode* node_ptr = parse_grammar(def, def.size(), 0, 0, ctx);
  auto node = *node_ptr;
  delete node_ptr;
  cst_clamp(node, size);
  return node;
}

}
