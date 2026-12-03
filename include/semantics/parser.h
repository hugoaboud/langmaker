#pragma once

#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
#include "ast.h"
#include "diag.h"
#include "errors.h"
#include "syntax/parser.h"

namespace semantics {

  struct Term {
    const std::string rule = "";
    const uint8_t index = 0x0;
    /** The term is `^`: it steps to the parent cst node. */
    const bool parent = false;

    const std::string to_str() const {
      std::ostringstream ss;
      if (parent)
        ss << '^';
      else if (rule.size() == 0)
        ss << (uint16_t) index;
      else
        ss << rule << '[' << (uint16_t) index << ']';
      return ss.str();
    }
  };

  struct Selector {
    const std::vector<Term> terms;

    const std::string to_str() const {
      std::ostringstream ss;
      for (const auto& it : terms) {
        ss << it.to_str();
        if (&it != &terms.back()) ss << '.';
      }
      return ss.str();
    }
  };

  struct Shaper;

  struct CSTRef : std::variant<Selector, std::shared_ptr<Shaper>> {
    const std::string to_str() const;
  };

  struct Shaper {
    const std::vector<std::pair<std::string, CSTRef>> props;

    const std::string to_str() const {
      std::ostringstream ss;
      ss << "{ ";
      for (const auto& it : props) {
        ss << it.first << ": " << it.second.to_str() << ", ";
      }
      ss << " }";
      return ss.str();
    }
  };

  inline const std::string CSTRef::to_str() const {
    switch (index()) {
      case 0: return std::get<Selector>(*this).to_str();
      case 1: return std::get<std::shared_ptr<Shaper>>(*this)->to_str();
    };
    return "?";
  }

  struct TextOfTransform {
    const Selector selector;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << "text_of(" << selector.to_str() << ')';
      return ss.str();
    }
  };

  struct ValueOfTransform {
    const Selector selector;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << "value_of(" << selector.to_str() << ')';
      return ss.str();
    }
  };  

  struct ExistsTransform {
    const Selector selector;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << "exists(" << selector.to_str() << ')';
      return ss.str();
    }
  };

  struct ChoiceTransform {
    const Shaper shaper;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << "choice(" << shaper.to_str() << ')';
      return ss.str();
    }
  };

  struct RefTransform {
    /** The ast selector: the rule, then the props that lead to the text it names. */
    const std::vector<std::string> path;
    /** The cst selector of the text the reference is written with. */
    const Selector selector;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << "ref<";
      for (const auto& it : this->path) {
        if (&it != &this->path.front()) ss << '.';
        ss << it;
      }
      ss << ">(" << selector.to_str() << ')';
      return ss.str();
    }
  };

  struct RuleTransform {
    const std::string rule;
    const CSTRef cst_ref;
    const std::string to_str() const {
      std::ostringstream ss;
      ss << '#' << rule << '(' << cst_ref.to_str() << ')';
      return ss.str();
    }
  };
  
  struct Transform : std::variant<TextOfTransform, ValueOfTransform, ExistsTransform, ChoiceTransform, RuleTransform, RefTransform> {
    const std::string to_str() const {
      switch (index()) {
        case 0: return std::get<TextOfTransform>(*this).to_str();
        case 1: return std::get<ValueOfTransform>(*this).to_str();
        case 2: return std::get<ExistsTransform>(*this).to_str();
        case 3: return std::get<ChoiceTransform>(*this).to_str();
        case 4: return std::get<RuleTransform>(*this).to_str();
        case 5: return std::get<RefTransform>(*this).to_str();
      };
      return "?";
    }
  };

  struct Variant {
    const std::vector<Transform> transforms;

    const std::string to_str() const {
      std::ostringstream ss;
      ss << "{ ";
      for (const auto& it : transforms) {
        ss << it.to_str();
        if (&it != &transforms.back()) ss << " | ";
      }
      ss << " }";
      return ss.str();
    }
  };

  struct Prop {
    const std::string key;
    const enum Cardinality {
      SINGLE,
      LIST,
      MAP
    } cardinality;
    const bool optional;

    const std::optional<Selector> map_selector;
    const Variant variant;

    std::string to_str() const {
      std::ostringstream ss;
      ss << key << " = " << variant.to_str(); 
      return ss.str();
    }
  };
  typedef std::vector<Prop> Props;

  struct Rule {
    const std::string name;
    const std::unordered_map<std::string, Prop> props;

    std::string to_str() const {
      std::ostringstream ss;
      ss << name << ":" << std::endl;
      for (const auto& it : props) {
        ss << "  " << it.second.to_str() << std::endl;
      }
      return ss.str();
    }
  };

  struct RulesetRule {
    const std::string name;
    /**
        A cst selector applied to the node the ruleset was given, before the one
        below it; empty when the rule starts at that node.
    */
    const Selector cst_selector;
    /** An empty selector picks the node the ruleset was built from. */
    const Selector selector;

    std::string to_str() const {
      std::ostringstream ss;
      ss << name;
      if (cst_selector.terms.size() > 0) ss << "(" << cst_selector.to_str() << ")";
      if (selector.terms.size() > 0) ss << ": " << selector.to_str();
      return ss.str();
    }
  };

  struct Ruleset {
    const std::string name;
    const std::vector<RulesetRule> rules;

    std::string to_str() const {
      std::ostringstream ss;
      ss << name << "<" << std::endl;
      for (const auto& it : rules) {
        ss << "  " << it.to_str() << std::endl;
      }
      ss << ">" << std::endl;
      return ss.str();
    }
  };

  struct Schema {
    std::optional<Rule> root;
    std::vector<std::variant<Rule, Ruleset>> rules;

    std::string to_str() const {
      std::ostringstream ss;
      if (this->root.has_value()) ss << this->root->to_str();
      for (const auto& rule : this->rules) {
        switch (rule.index()) {
          case 0: ss << std::get<Rule>(rule).to_str(); break;
          case 1: ss << std::get<Ruleset>(rule).to_str(); break;
        }
      }
      return ss.str();
    }
  };
  
  struct res_t {
      typedef err::Code Code;
      const Code code;
      const Schema* schema = nullptr;
      const diag::Errors errors;
  };

  const CSTNode parse(std::string def, syntax::Context* context = nullptr);
  const res_t build(const syntax::Schema& syntax, const std::string& def, const bool strict = true);
}
