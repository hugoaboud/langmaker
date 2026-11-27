#pragma once

#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "cst.h"

struct ASTError {
    enum Kind {
        SYNTAX = 0x00,
        SEMANTICS
    };

    Kind kind = Kind::SYNTAX;
    uint32_t pos = 0;
    std::string message = "";

    const char* kind_str() const {
        switch (this->kind) {
            case Kind::SYNTAX: return "SYNTAX";
            case Kind::SEMANTICS: return "SEMANTICS";
        }
        return "";
    }

    const std::string to_str() const {
        std::ostringstream ss;
        ss << "error at " << this->pos << " (" << this->kind_str() << "): " << this->message;
        return ss.str();
    }

    const std::string to_json() const {
        std::ostringstream ss;
        ss << "{\"kind\":\"" << this->kind_str() << '"';
        ss << ",\"pos\":" << this->pos;
        ss << ",\"message\":\"" << json_escape(this->message) << "\"}";
        return ss.str();
    }
};

inline void ast_error(std::vector<ASTError>& errors, const uint32_t pos, const std::string& message) {
    errors.push_back(ASTError{
        .kind = ASTError::Kind::SEMANTICS,
        .pos = pos,
        .message = message
    });
}

inline void json_write_errors(std::ostringstream& ss, const std::vector<ASTError>& errors) {
    if (errors.size() == 0) return;
    ss << ",\"errors\":[";
    for (size_t i = 0; i < errors.size(); i++) {
        if (i > 0) ss << ',';
        ss << errors[i].to_json();
    }
    ss << ']';
}

struct ASTNode {
  const CSTNode* cst;
  // Set on the root node, keeps the cst (and the cst of every child node) alive
  std::shared_ptr<const CSTNode> cst_owner;
  std::vector<ASTError> errors;

  ASTNode(const CSTNode& cst): cst(&cst) {
    for (const auto& it : cst.errors) {
      this->errors.push_back(ASTError{
        .kind = ASTError::Kind::SYNTAX,
        .pos = it.pos,
        .message = it.message
      });
    }
  }
  virtual ~ASTNode() = default;

  bool has_errors() const {
    return this->errors.size() > 0;
  }

  virtual const char* rule() const {
    return "";
  }

  virtual const std::string to_str() const = 0;
  virtual const std::string to_json() const = 0;

  virtual void collect_errors(std::vector<ASTError>& out) const {
    for (const auto& it : this->errors) out.push_back(it);
  }

  virtual void collect_nodes(std::vector<const ASTNode*>& out) const {
    out.push_back(this);
  }

  const std::vector<ASTError> all_errors() const {
    std::vector<ASTError> out;
    this->collect_errors(out);
    return out;
  }

  const std::vector<const ASTNode*> all_nodes() const {
    std::vector<const ASTNode*> out;
    this->collect_nodes(out);
    return out;
  }
};
