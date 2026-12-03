#include "manifest/parser.h"

#include "syntax/impl.h"

namespace manifest {

const CSTNode* parse_visible(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_sp(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_value(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_value_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_lname(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_lname_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_key(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_field(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_language(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_language_5(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_vchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_languages(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_languages_5(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);


_STX_RULE(visible,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 33 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("visible")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("visible") }
}
)

_STX_RULE(sp,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 32 || ch == 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("sp")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("sp") }
}
)

_STX_RULE(value,RULE,
  if (ti == 0) _STX_TERM_RULE(visible,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    _STX__ELSE_MANY_CONTINUE(0, "visible")
  )
  if (ti == 1) _STX_TERM_RULE(value_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0 && (seen & ((uint64_t) 1 << 0)) == 0) { _STX__FAIL("visible") }
}
)

_STX_RULE(value_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("sp")
  )
  if (ti == 1) _STX_TERM_RULE(visible,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(1),
    _STX__ELSE_MANY_CONTINUE(1, "visible")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("sp") }
  else if (ti <= 1 && (seen & ((uint64_t) 1 << 1)) == 0) { _STX__FAIL("visible") }
}
)

_STX_RULE(lname,RULE,
  if (ti == 0) _STX_TERM_RULE(vchar,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    _STX__ELSE_MANY_CONTINUE(0, "vchar")
  )
  if (ti == 1) _STX_TERM_RULE(lname_1,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0 && (seen & ((uint64_t) 1 << 0)) == 0) { _STX__FAIL("vchar") }
}
)

_STX_RULE(lname_1,GROUP,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("sp")
  )
  if (ti == 1) _STX_TERM_RULE(vchar,1,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(1),
    _STX__ELSE_MANY_CONTINUE(1, "vchar")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("sp") }
  else if (ti <= 1 && (seen & ((uint64_t) 1 << 1)) == 0) { _STX__FAIL("vchar") }
}
)

_STX_RULE(key,RULE,
  if (ti == 0) _STX_TERM_RULE(vchar,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(0),
    _STX__ELSE_MANY_CONTINUE(0, "vchar")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0 && (seen & ((uint64_t) 1 << 0)) == 0) { _STX__FAIL("vchar") }
}
)

_STX_RULE(eol,RULE,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_CHARMAP(1,
    ch == 10 || ch == 13 || ch == 0,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("eol") }
}
)

_STX_RULE(field,RULE,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(key,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("key")
  )
  if (ti == 2) _STX_TERM_RULE(sp,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 4) _STX_TERM_RULE(sp,4,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 5) _STX_TERM_RULE(value,5,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("value")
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
  if (ti <= 1) { _STX__FAIL("key") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 5) { _STX__FAIL("value") }
  else if (ti <= 6) { _STX__FAIL("eol") }
}
)

_STX_RULE(language,RULE,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_RULE(lname,1,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("lname")
  )
  if (ti == 2) _STX_TERM_RULE(sp,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 4) _STX_TERM_RULE(eol,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 5) _STX_TERM_RULE(language_5,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(5),
    _STX__ELSE_MANY_CONTINUE(5, "language")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("lname") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 4) { _STX__FAIL("eol") }
  else if (ti <= 5 && (seen & ((uint64_t) 1 << 5)) == 0) { _STX__FAIL("language") }
}
)

_STX_RULE(language_5,GROUP,
  if (ti == 0) _STX_TERM_RULE(field,0,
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

_STX_RULE(vchar,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 33 && ch <= 57) || (ch >= 59 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("vchar")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 0) { _STX__FAIL("vchar") }
}
)

_STX_RULE(languages,RULE,
  if (ti == 0) _STX_TERM_RULE(sp,0,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "languages", 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("'languages'")
  )
  if (ti == 2) _STX_TERM_RULE(sp,2,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    _STX__ELSE_OPTIONAL_CONTINUE()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("':'")
  )
  if (ti == 4) _STX_TERM_RULE(eol,4,
    _STX__ON_ERROR_RAISE,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_CONTINUE("eol")
  )
  if (ti == 5) _STX_TERM_RULE(languages_5,5,
    _STX__ON_ERROR_LIST,
    _STX__AFTER_ONE_OR_N_CONTINUE(5),
    _STX__ELSE_MANY_CONTINUE(5, "languages")
  )
  else break;
,
if (i == start) { failed = true; }
if (!failed) {
  if (ti <= 1) { _STX__FAIL("'languages'") }
  else if (ti <= 3) { _STX__FAIL("':'") }
  else if (ti <= 4) { _STX__FAIL("eol") }
  else if (ti <= 5 && (seen & ((uint64_t) 1 << 5)) == 0) { _STX__FAIL("languages") }
}
)

_STX_RULE(languages_5,GROUP,
  if (ti == 0) _STX_TERM_RULE(language,0,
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

_STX_RULE(grammar,GRAMMAR,
while(i < n) {
  const uint32_t from = i;
  if (ti == 0) skipped_errors.clear();
  if (ti == 0) _STX_TERM_RULE(grammar_0,0,
    _STX__ON_ERROR_GRAMMAR,
    _STX__AFTER_ZERO_OR_N_CONTINUE,
    ti++;
    continue;
  )
  if (ti == 1) _STX_TERM_RULE(languages,1,
    _STX__ON_ERROR_GRAMMAR,
    _STX__AFTER_REQUIRED,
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
  if (ti == 0) _STX_TERM_RULE(field,0,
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
