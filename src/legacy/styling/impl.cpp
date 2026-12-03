#include "styling/parser.h"

#include "syntax/impl.h"

namespace lss {

const CSTNode* parse_ws(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_quoted(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_comment(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_qtext(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_pvalue(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_spchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_letter(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_assign_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_assign_key(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_declaration(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_modifier_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_scope(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_text(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_param(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_assign_param(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_selector_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_number(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_type_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_ref_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_term(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_term_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_modifier(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);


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

_STX_RULE(quoted,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 34,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("quoted")
  )
  if (ti == 1) _STX_TERM_RULE(qtext,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_CHARMAP(2,
    ch == 34 || ch == 34,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("quoted")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("quoted") }
  else if (ti <= 2) { _STX__FAIL("quoted") }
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

_STX_RULE(qtext,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 9 || ch == 10 || (ch >= 32 && ch <= 33) || (ch >= 35 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("qtext")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("qtext") }
}
)

_STX_RULE(pvalue,RULE,
  if (ti == 0) _STX_TERM_RULE(quoted,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(term,2,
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
  if (ti == 0) _STX_TERM_LITERAL(0, "_", 1,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "-", 1,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'#'")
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

_STX_RULE(assign_decl,RULE,
  if (ti == 0) _STX_TERM_RULE(scope,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("scope")
  )
  if (ti == 1) _STX_TERM_RULE(ws,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 3) _STX_TERM_RULE(eol,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_RULE(assign_param,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_RULE(ws,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 7) _STX_TERM_LITERAL(7, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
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
  if (ti <= 0) { _STX__FAIL("scope") }
  else if (ti <= 2) { _STX__FAIL("'{'") }
  else if (ti <= 3) { _STX__FAIL("eol") }
  else if (ti <= 7) { _STX__FAIL("'}'") }
  else if (ti <= 8) { _STX__FAIL("eol") }
}
)

_STX_RULE(assign_key,RULE,
  if (ti == 0) _STX_TERM_RULE(ref_selector,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(selector,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(quoted,4,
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

_STX_RULE(declaration,RULE,
  if (ti == 0) _STX_TERM_RULE(type_decl,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(modifier_decl,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(assign_decl,4,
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

_STX_RULE(modifier_decl,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "@", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'@'")
  )
  if (ti == 1) _STX_TERM_RULE(term,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 4) _STX_TERM_RULE(eol,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 5) _STX_TERM_RULE(ws,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_RULE(param,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 7) _STX_TERM_RULE(ws,7,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 8) _STX_TERM_LITERAL(8, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
  )
  if (ti == 9) _STX_TERM_RULE(eol,9,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'@'") }
  else if (ti <= 1) { _STX__FAIL("term") }
  else if (ti <= 3) { _STX__FAIL("'{'") }
  else if (ti <= 4) { _STX__FAIL("eol") }
  else if (ti <= 8) { _STX__FAIL("'}'") }
  else if (ti <= 9) { _STX__FAIL("eol") }
}
)

_STX_RULE(scope,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "semantics", 9,
_STX__AFTER_OR,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "regex", 5,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'regex'")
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

_STX_RULE(param,RULE,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(term,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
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
  if (ti == 5) _STX_TERM_RULE(pvalue,5,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("pvalue")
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
  if (ti <= 1) { _STX__FAIL("term") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 5) { _STX__FAIL("pvalue") }
  else if (ti <= 6) { _STX__FAIL("eol") }
}
)

_STX_RULE(assign_param,RULE,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(assign_key,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("assign_key")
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
  if (ti == 5) _STX_TERM_RULE(term,5,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_RULE(modifier,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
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
  if (ti <= 1) { _STX__FAIL("assign_key") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 7) { _STX__FAIL("eol") }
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

_STX_RULE(type_decl,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'#'")
  )
  if (ti == 1) _STX_TERM_RULE(term,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'{'")
  )
  if (ti == 4) _STX_TERM_RULE(eol,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 5) _STX_TERM_RULE(ws,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 6) _STX_TERM_RULE(param,6,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 7) _STX_TERM_RULE(ws,7,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 8) _STX_TERM_LITERAL(8, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'}'")
  )
  if (ti == 9) _STX_TERM_RULE(eol,9,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("'#'") }
  else if (ti <= 1) { _STX__FAIL("term") }
  else if (ti <= 3) { _STX__FAIL("'{'") }
  else if (ti <= 4) { _STX__FAIL("eol") }
  else if (ti <= 8) { _STX__FAIL("'}'") }
  else if (ti <= 9) { _STX__FAIL("eol") }
}
)

_STX_RULE(ref_selector,RULE,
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
  if (ti == 4) _STX_TERM_RULE(term,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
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
  else if (ti <= 4) { _STX__FAIL("term") }
  else if (ti <= 6) { _STX__FAIL("'>'") }
}
)

_STX_RULE(term,RULE,
  if (ti == 0) _STX_TERM_RULE(term_0,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    _STX__ELSE_MANY_CONTINUE(0, "term")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0 && (seen & ((uint64_t) 1 << 0)) == 0) { _STX__FAIL("term") }
}
)

_STX_RULE(term_0,GROUP,
  if (ti == 0) _STX_TERM_RULE(letter,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(number,2,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE(spchar,4,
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
  if (ti == 0) _STX_TERM_RULE(declaration,0,
_STX__ON_ERROR_OR_CONTINUE,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE(eol,2,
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

_STX_RULE(modifier,RULE,
  if (ti == 0) _STX_TERM_RULE(ws,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'['")
  )
  if (ti == 2) _STX_TERM_RULE(ws,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_RULE(term,3,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("term")
  )
  if (ti == 4) _STX_TERM_RULE(ws,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("']'")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("'['") }
  else if (ti <= 3) { _STX__FAIL("term") }
  else if (ti <= 5) { _STX__FAIL("']'") }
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
