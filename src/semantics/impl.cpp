#include "semantics/parser.h"

#include "syntax/impl.h"

namespace semantics {

const CSTNode* parse_ws(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_eol(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_caret(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_number(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_spchar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_word(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_word_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_word_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_text(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_selector(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_selector_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_term(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_term_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_term_0_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_shaper(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_shaper_2(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_grammar_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_ruleset(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_ruleset_5(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_letter(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_cst(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_rule(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_rule_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_comment(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_op_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_ast(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_ast_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_root(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_single_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_list_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_map_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_prop(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_variant(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_variant_1(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_rule_transformer(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_rule_transformer_0(const std::string& input, uint32_t n, uint32_t i, uint8_t term);
const CSTNode* parse_transform(const std::string& input, uint32_t n, uint32_t i, uint8_t term);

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

_STX_RULE(caret,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "^", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'^'", "caret")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'^'")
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

_STX_RULE(spchar,RULE,
  if (ti == 0) _STX_TERM_CHARMAP(0,
    ch == 95,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("spchar", "spchar")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("spchar")
)

_STX_RULE(word,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(word_0,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "word", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "word")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(word_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "word", "word"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
)

_STX_RULE(word_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(letter,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(spchar,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "word_0", "spchar"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("spchar", "word_0")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("word_0")
)

_STX_RULE(word_1,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(letter,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(spchar,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(number,4,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "word_1", "number"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("number", "word_1")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("word_1")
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

_STX_RULE(term,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(term_0,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(number,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(caret,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "term", "caret"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("caret", "term")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("term")
)

_STX_RULE(term_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "term_0", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "term_0")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(term_0_1,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "term_0", "term_0"),
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
)

_STX_RULE(term_0_1,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'['", "term_0_1")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(number,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "term_0_1", "number"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("number", "term_0_1")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("']'", "term_0_1")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'['")
 else if (ti <= 1) _STX__ERROR_REQUIRED("number")
 else if (ti <= 2) _STX__ERROR_REQUIRED("']'")
)

_STX_RULE(shaper,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "shaper")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(eol,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "shaper", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "shaper")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(shaper_2,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(2, "shaper", false), "shaper", "shaper"),
    _STX__AFTER_ONE_OR_N(2),
    _STX__ELSE_MANY(2)
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(ws,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "shaper", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "shaper")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("eol")
 else if (ti <= 2) _STX__ERROR_REQUIRED("shaper")
 else if (ti <= 4) _STX__ERROR_REQUIRED("'}'")
)

_STX_RULE(shaper_2,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "shaper_2", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(word,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "shaper_2", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "shaper_2")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "shaper_2", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "shaper_2")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "shaper_2", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(cst,5,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "shaper_2", "cst"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("cst", "shaper_2")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(eol,6,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "shaper_2", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "shaper_2")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("word")
 else if (ti <= 3) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 5) _STX__ERROR_REQUIRED("cst")
 else if (ti <= 6) _STX__ERROR_REQUIRED("eol")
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
  if (ti == 0) _STX_TERM_RULE_STRICT(rule,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ruleset,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(eol,4,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "grammar_0", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "grammar_0")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("grammar_0")
)

_STX_RULE(ruleset,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "ruleset", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "ruleset")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(ws,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "<", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'<'", "ruleset")
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(ws,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(word,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "ruleset", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "ruleset")
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(ruleset_5,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset", "ruleset"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(ws,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_LITERAL(7, ">", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'>'", "ruleset")
  )
  if (ti == 8) _STX_TERM_RULE_STRICT(eol,8,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "ruleset", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "ruleset")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
 else if (ti <= 2) _STX__ERROR_REQUIRED("'<'")
 else if (ti <= 4) _STX__ERROR_REQUIRED("word")
 else if (ti <= 7) _STX__ERROR_REQUIRED("'>'")
 else if (ti <= 8) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(ruleset_5,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset_5", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, ",", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("','", "ruleset_5")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "ruleset_5", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(word,3,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "ruleset_5", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "ruleset_5")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("','")
 else if (ti <= 3) _STX__ERROR_REQUIRED("word")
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

_STX_RULE(cst,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(shaper,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(selector,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "cst", "selector"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("selector", "cst")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("cst")
)

_STX_RULE(rule,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ast,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "rule", "ast"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("ast", "rule")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(rule_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_MANY(1, "rule", false), "rule", "rule"),
    _STX__AFTER_ONE_OR_N(1),
    _STX__ELSE_MANY(1)
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("ast")
 else if (ti <= 1) _STX__ERROR_REQUIRED("rule")
)

_STX_RULE(rule_1,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "rule_1", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(prop,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "rule_1", "prop"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("prop", "rule_1")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("prop")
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

_STX_RULE(transformer,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(op_transformer,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(rule_transformer,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "transformer", "rule_transformer"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("rule_transformer", "transformer")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("transformer")
)

_STX_RULE(op_transformer,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "text_of", 7,
break;
,
ti += 2; continue;
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "value_of", 8,
break;
,
ti += 2; continue;
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "exists", 6,
break;
,
ti += 2; continue;
  )
  if (ti == 6) _STX_TERM_LITERAL(6, "choice", 6,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'choice'", "op_transformer")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("op_transformer")
)

_STX_RULE(ast,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(ast_0,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "ast", "ast"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("ast", "ast")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(ws,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "ast", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, ":", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("':'", "ast")
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(eol,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "ast", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "ast")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("ast")
 else if (ti <= 2) _STX__ERROR_REQUIRED("':'")
 else if (ti <= 3) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(ast_0,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(root,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "ast_0", "root"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("root", "ast_0")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("ast_0")
)

_STX_RULE(root,RULE,
  if (ti == 0) _STX_TERM_LITERAL(0, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'['", "root")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(ws,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "root", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(word,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "root", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "root")
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(ws,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "root", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_LITERAL(4, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("']'", "root")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'['")
 else if (ti <= 2) _STX__ERROR_REQUIRED("word")
 else if (ti <= 4) _STX__ERROR_REQUIRED("']'")
)

_STX_RULE(single_prop,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "single_prop", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "single_prop")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "single_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'='", "single_prop")
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "single_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(variant,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "single_prop", "variant"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("variant", "single_prop")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(eol,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "single_prop", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "single_prop")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
 else if (ti <= 3) _STX__ERROR_REQUIRED("'='")
 else if (ti <= 5) _STX__ERROR_REQUIRED("variant")
 else if (ti <= 6) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(list_prop,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "list_prop", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "list_prop")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "[", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'['", "list_prop")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "]", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("']'", "list_prop")
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "list_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'='", "list_prop")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(ws,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "list_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_RULE_STRICT(variant,7,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "list_prop", "variant"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("variant", "list_prop")
  )
  if (ti == 8) _STX_TERM_RULE_STRICT(eol,8,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "list_prop", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "list_prop")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
 else if (ti <= 1) _STX__ERROR_REQUIRED("'['")
 else if (ti <= 2) _STX__ERROR_REQUIRED("']'")
 else if (ti <= 5) _STX__ERROR_REQUIRED("'='")
 else if (ti <= 7) _STX__ERROR_REQUIRED("variant")
 else if (ti <= 8) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(map_prop,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(word,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "map_prop", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "map_prop")
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "map_prop")
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "map_prop")
  )
  if (ti == 3) _STX_TERM_LITERAL(3, "?", 1,
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(ws,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "map_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_LITERAL(5, "=", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'='", "map_prop")
  )
  if (ti == 6) _STX_TERM_RULE_STRICT(ws,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "map_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 7) _STX_TERM_LITERAL(7, "{", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'{'", "map_prop")
  )
  if (ti == 8) _STX_TERM_RULE_STRICT(ws,8,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "map_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 9) _STX_TERM_RULE_STRICT(selector,9,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "map_prop", "selector"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("selector", "map_prop")
  )
  if (ti == 10) _STX_TERM_RULE_STRICT(ws,10,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "map_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 11) _STX_TERM_LITERAL(11, "}", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'}'", "map_prop")
  )
  if (ti == 12) _STX_TERM_RULE_STRICT(ws,12,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "map_prop", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 13) _STX_TERM_RULE_STRICT(variant,13,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "map_prop", "variant"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("variant", "map_prop")
  )
  if (ti == 14) _STX_TERM_RULE_STRICT(eol,14,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "map_prop", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "map_prop")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("word")
 else if (ti <= 1) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 2) _STX__ERROR_REQUIRED("'}'")
 else if (ti <= 5) _STX__ERROR_REQUIRED("'='")
 else if (ti <= 7) _STX__ERROR_REQUIRED("'{'")
 else if (ti <= 9) _STX__ERROR_REQUIRED("selector")
 else if (ti <= 11) _STX__ERROR_REQUIRED("'}'")
 else if (ti <= 13) _STX__ERROR_REQUIRED("variant")
 else if (ti <= 14) _STX__ERROR_REQUIRED("eol")
)

_STX_RULE(prop,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(single_prop,0,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 2) _STX_TERM_RULE_STRICT(list_prop,2,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 4) _STX_TERM_RULE_STRICT(map_prop,4,
_STX__ON_ERROR_OR,
_STX__AFTER_OR,
_STX__ELSE_OR  )
  if (ti == 6) _STX_TERM_RULE_STRICT(eol,6,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "prop", "eol"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("eol", "prop")
  )
  else break;
,
if (i == start) _STX__ERROR_REQUIRED("prop")
)

_STX_RULE(variant,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(transform,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "variant", "transform"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("transform", "variant")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(variant_1,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "variant", "variant"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("transform")
)

_STX_RULE(variant_1,GROUP,
  if (ti == 0) _STX_TERM_RULE_STRICT(ws,0,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "variant_1", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 1) _STX_TERM_LITERAL(1, "|", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'|'", "variant_1")
  )
  if (ti == 2) _STX_TERM_RULE_STRICT(ws,2,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_OPTIONAL, "variant_1", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(transform,3,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "variant_1", "transform"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("transform", "variant_1")
  )
  else break;
,
 if (ti <= 1) _STX__ERROR_REQUIRED("'|'")
 else if (ti <= 3) _STX__ERROR_REQUIRED("transform")
)

_STX_RULE(rule_transformer,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(rule_transformer_0,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "rule_transformer", "rule_transformer"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("rule_transformer", "rule_transformer")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("rule_transformer")
)

_STX_RULE(rule_transformer_0,GROUP,
  if (ti == 0) _STX_TERM_LITERAL(0, "#", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'#'", "rule_transformer_0")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(word,1,
    _STX__ON_ERROR_NONFAIL(GROUP,_STX__ON_ERROR_MOD_REQUIRED, "rule_transformer_0", "word"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("word", "rule_transformer_0")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("'#'")
 else if (ti <= 1) _STX__ERROR_REQUIRED("word")
)

_STX_RULE(transform,RULE,
  if (ti == 0) _STX_TERM_RULE_STRICT(transformer,0,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_REQUIRED, "transform", "transformer"),
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("transformer", "transform")
  )
  if (ti == 1) _STX_TERM_RULE_STRICT(ws,1,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "transform", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 2) _STX_TERM_LITERAL(2, "(", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("'('", "transform")
  )
  if (ti == 3) _STX_TERM_RULE_STRICT(ws,3,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "transform", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 4) _STX_TERM_RULE_STRICT(cst,4,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "transform", "cst"),
    _STX__AFTER_OPTIONAL,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 5) _STX_TERM_RULE_STRICT(ws,5,
    _STX__ON_ERROR_NONFAIL(RULE,_STX__ON_ERROR_MOD_OPTIONAL, "transform", "ws"),
    _STX__AFTER_ZERO_OR_N,
    _STX__ELSE_OPTIONAL()
  )
  if (ti == 6) _STX_TERM_LITERAL(6, ")", 1,
    _STX__AFTER_REQUIRED,
    _STX__ELSE_REQUIRED_STOP("')'", "transform")
  )
  else break;
,
 if (ti <= 0) _STX__ERROR_REQUIRED("transformer")
 else if (ti <= 2) _STX__ERROR_REQUIRED("'('")
 else if (ti <= 6) _STX__ERROR_REQUIRED("')'")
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
