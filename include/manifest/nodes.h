#pragma once

#include "ast.h"
#include <map>
#include <variant>

#define __manifest_ast_NODE(NAME) \
    NAME(const CSTNode& cst, const std::string& input); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_children(std::vector<const ASTNode*>& out) const;

namespace manifest_ast {

  struct Manifest;
  struct Field;
  struct Language;

  struct Field : public ASTNode {
        std::string value = "";
    std::string key = "";
  
    __manifest_ast_NODE(Field)
  };

  struct Language : public ASTNode {
        std::vector<manifest_ast::Field*> fields = {};
    std::string name = "";
  
    __manifest_ast_NODE(Language)
  };

  struct Manifest : public ASTNode {
        std::vector<manifest_ast::Language*> languages = {};
    std::vector<manifest_ast::Field*> fields = {};
  
    __manifest_ast_NODE(Manifest)
  };

  const Manifest build(std::string input);
}
