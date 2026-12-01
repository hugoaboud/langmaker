#include "manifest/parser.h"

#include "syntax/impl.h"

namespace manifest {

const CSTNode* parse_visible(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_sp(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_value(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_value_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_lname(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_lname_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_key(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_field(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_language(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_language_5(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_vchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_languages(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_languages_5(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);

_STX_RULE(visible,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 33 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("visible", "visible")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("visible")
)

_STX_RULE(sp,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 32 || ch == 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("sp", "sp")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("sp")
)

_STX_RULE(value,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(visible,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(0, "visible", false), "value", "visible"),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(value_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "value", "value"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("visible")
)

_STX_RULE(value_1,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "value_1", "sp"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("sp", "value_1")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(visible,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_MANY(1, "visible", false), "value_1", "visible"),
    _STX__AFTER_ONE_OR_N(1),
    _STX__ELSE_MANY(1)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("sp")
 else if (ti <= 1) _STX__ERROR_REQUIRED("visible")
)

_STX_RULE(lname,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(vchar,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(0, "vchar", false), "lname", "vchar"),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(lname_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "lname", "lname"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("vchar")
)

_STX_RULE(lname_1,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "lname_1", "sp"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("sp", "lname_1")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(vchar,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_MANY(1, "vchar", false), "lname_1", "vchar"),
    _STX__AFTER_ONE_OR_N(1),
    _STX__ELSE_MANY(1)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("sp")
 else if (ti <= 1) _STX__ERROR_REQUIRED("vchar")
)

_STX_RULE(key,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(vchar,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(0, "vchar", false), "key", "vchar"),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("vchar")
)

_STX_RULE(eol,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "eol", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_CHARMAP(1,
    ch == 10 || ch == 13 || ch == 0,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "eol")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(field,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "field", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(key,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "field", "key"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("key", "field")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(sp,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "field", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "field")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(sp,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "field", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(value,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "field", "value"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("value", "field")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(eol,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "field", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "field")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("key")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 5) _STX__ERROR_REQUIRED("value")
 else if (ti <= 6) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(language,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "language", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(lname,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "language", "lname"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("lname", "language")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(sp,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "language", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "language")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(eol,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "language", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "language")
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(language_5,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(5, "language", false), "language", "language"),
    _STX__AFTER_ONE_OR_N(5),
    _STX__ELSE_MANY(5)
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("lname")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 4) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 5) _STX__ERROR_REQUIRED("language")
)

_STX_RULE(language_5,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(field,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(eol,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "language_5", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "language_5")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("language_5")
)

_STX_RULE(vchar,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 33 && ch <= 57) || (ch >= 59 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("vchar", "vchar")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("vchar")
)

_STX_RULE(languages,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(sp,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "languages", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "languages", 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'languages'", "languages")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(sp,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "languages", "sp"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "languages")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(eol,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "languages", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "languages")
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(languages_5,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(5, "languages", false), "languages", "languages"),
    _STX__AFTER_ONE_OR_N(5),
    _STX__ELSE_MANY(5)
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("'languages'")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 4) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 5) _STX__ERROR_REQUIRED("languages")
)

_STX_RULE(languages_5,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(language,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(eol,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "languages_5", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "languages_5")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("languages_5")
)

_STX_RULE(grammar,GRAMMAR,
  if (ti == 0) _STX_TERM_RULE_STRICT(grammar_0,0,
    _STX__ON_ERROR_NONFAIL(GRAMMAR,_STX__ON_ERROR_MOD_OPTIONAL, "grammar", "grammar"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(languages,1,
    _STX__ON_ERROR_NONFAIL(GRAMMAR,_STX__ON_ERROR_MOD_REQUIRED, "grammar", "languages"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("languages", "grammar")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("languages")
)

_STX_RULE(grammar_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(field,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(eol,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "grammar_0", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "grammar_0")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("grammar_0")
)

const CSTNode parse(std::string def) {
  const uint32_t size = (uint32_t) def.size();
  if (def.size() == 0 || (def.back() != '\n' && def.back() != '\r')) def += '\n';
  const CSTNode* node_ptr = parse_grammar(def, def.size(), 0, 0);
  auto node = *node_ptr;
  delete node_ptr;
  cst_clamp(node, size);
  return node;
}

}
