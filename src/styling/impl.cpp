#include "styling/parser.h"

#include "syntax/impl.h"

namespace lss {

const CSTNode* parse_ws(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_quoted(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_comment(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_qtext(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_pvalue(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_spchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_assign_key(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_declaration(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_number(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_type_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_modifier_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_scope(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_text(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_param(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_assign_param(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_selector_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_modifier(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_assign_decl(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_letter(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_term(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_term_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);

_STX_RULE(ws,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 160 || ch == 32 || ch == 9,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("ws", "ws")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("ws")
)

_STX_RULE(eol,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "eol", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(comment,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "eol", "comment"),
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_CHARMAP(2,
    ch == 10 || ch == 13 || ch == 0,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "eol")
  )
  else break;
,
 if (ti <= 2) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(quoted,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 34,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("quoted", "quoted")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(qtext,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "quoted", "qtext"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_CHARMAP(2,
    ch == 34 || ch == 34,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("quoted", "quoted")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("quoted")
 else if (ti <= 2) _STX__ERROR_REQUIRED("quoted")
)

_STX_RULE(comment,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "/", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'/'", "comment")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "/", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'/'", "comment")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(text,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "comment", "text"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'/'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("'/'")
)

_STX_RULE(qtext,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 9 || ch == 10 || (ch >= 32 && ch <= 33) || (ch >= 35 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("qtext", "qtext")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("qtext")
)

_STX_RULE(pvalue,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(quoted,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(term,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "pvalue", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "pvalue")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("pvalue")
)

_STX_RULE(spchar,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "_", 1,
break;
,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "-", 1,
break;
,
ti += 2; continue;
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'#'", "spchar")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("spchar")
)

_STX_RULE(assign_key,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(selector,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(quoted,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_key", "quoted"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("quoted", "assign_key")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("assign_key")
)

_STX_RULE(declaration,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(type_decl,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(modifier_decl,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(assign_decl,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "declaration", "assign_decl"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("assign_decl", "declaration")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("declaration")
)

_STX_RULE(number,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 48 && ch <= 57),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("number")
)

_STX_RULE(type_decl,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'#'", "type_decl")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(term,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "type_decl", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "type_decl")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "type_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "type_decl")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(eol,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "type_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "type_decl")
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(ws,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "type_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(param,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "type_decl", "param"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_RULE_STRICT(ws,7,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "type_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 8) _STX_TERM_LITERAL(8, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "type_decl")
  )
  if (ti == 9) _STX_TERM_RULE_STRICT(eol,9,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "type_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "type_decl")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'#'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("term")
 else if (ti <= 3) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 4) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 8) _STX__ERROR_REQUIRED("'}'")
 else if (ti <= 9) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(modifier_decl,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "@", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'@'", "modifier_decl")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(term,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "modifier_decl", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "modifier_decl")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "modifier_decl")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(eol,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "modifier_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "modifier_decl")
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(ws,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(param,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier_decl", "param"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_RULE_STRICT(ws,7,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 8) _STX_TERM_LITERAL(8, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "modifier_decl")
  )
  if (ti == 9) _STX_TERM_RULE_STRICT(eol,9,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "modifier_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "modifier_decl")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'@'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("term")
 else if (ti <= 3) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 4) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 8) _STX__ERROR_REQUIRED("'}'")
 else if (ti <= 9) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(scope,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "syntax", 6,
break;
,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "semantics", 9,
break;
,
ti += 2; continue;
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "regex", 5,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'regex'", "scope")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("scope")
)

_STX_RULE(text,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 9 || (ch >= 32 && ch <= 126),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("text", "text")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("text")
)

_STX_RULE(param,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(term,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "param", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "param")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "param")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(pvalue,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "param", "pvalue"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("pvalue", "param")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(eol,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "param", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "param")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("term")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 5) _STX__ERROR_REQUIRED("pvalue")
 else if (ti <= 6) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(assign_param,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(assign_key,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_param", "assign_key"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("assign_key", "assign_param")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "assign_param")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_param", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(term,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_param", "term"),
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(modifier,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_param", "modifier"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_RULE_STRICT(eol,7,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_param", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "assign_param")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("assign_key")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 7) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(selector,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(term,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "selector", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "selector")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(selector_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "selector", "selector"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("term")
)

_STX_RULE(selector_1,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, ".", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'.'", "selector_1")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(term,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "selector_1", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "selector_1")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'.'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("term")
)

_STX_RULE(grammar,GRAMMAR,
  if (ti == 0) _STX_TERM_RULE_STRICT(grammar_0,0,
    _STX__ON_ERROR_NONFAIL(GRAMMAR,_STX__ON_ERROR_MOD_MANY(0, "grammar", true), "grammar", "grammar"),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("grammar")
)

_STX_RULE(grammar_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(declaration,0,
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

_STX_RULE(modifier,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'['", "modifier")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(term,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "modifier", "term"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("term", "modifier")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "modifier", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("']'", "modifier")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("'['")
 else if (ti <= 3) _STX__ERROR_REQUIRED("term")
 else if (ti <= 5) _STX__ERROR_REQUIRED("']'")
)

_STX_RULE(assign_decl,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(scope,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_decl", "scope"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("scope", "assign_decl")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(ws,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "assign_decl")
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(eol,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "assign_decl")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(assign_param,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_decl", "assign_param"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(ws,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "assign_decl", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_LITERAL(7, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "assign_decl")
  )
  if (ti == 8) _STX_TERM_RULE_STRICT(eol,8,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "assign_decl", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "assign_decl")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("scope")
 else if (ti <= 2) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 3) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 7) _STX__ERROR_REQUIRED("'}'")
 else if (ti <= 8) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(letter,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    (ch >= 97 && ch <= 122) || (ch >= 65 && ch <= 90),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("letter", "letter")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("letter")
)

_STX_RULE(term,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(term_0,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(0, "term", false), "term", "term"),
    _STX__AFTER_ONE_OR_N(0),
    _STX__ELSE_MANY(0)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("term")
)

_STX_RULE(term_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(letter,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(number,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(spchar,4,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "term_0", "spchar"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("spchar", "term_0")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("term_0")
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
