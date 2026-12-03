#pragma once

#include "ast.h"
#include <map>
#include <memory>
#include <variant>

#define __manifest_ast_NODE(NAME) \
    NAME(const CSTNode& cst, ASTSource& source); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_children(std::vector<const ASTNode*>& out) const; \
    bool prop_text(const char* key, Text& out) const; \
    bool prop_node(const char* key, const ASTNode*& out) const; \
    void collect_props(std::vector<FlatProp>& out) const;

#define __manifest_ast_ROOT_NODE(NAME) \
    NAME(const CSTNode& cst, std::string input); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_children(std::vector<const ASTNode*>& out) const; \
    bool prop_text(const char* key, Text& out) const; \
    bool prop_node(const char* key, const ASTNode*& out) const; \
    void collect_props(std::vector<FlatProp>& out) const;

namespace manifest_ast {

  struct Manifest;
  struct Field;
  struct Language;

  struct Field : public ASTNode {
        Text value = {};
    Text key = {};
  
    __manifest_ast_NODE(Field)
  };

  struct Language : public ASTNode {
        std::vector<manifest_ast::Field*> fields = {};
    Text name = {};
  
    __manifest_ast_NODE(Language)
  };

  struct Manifest : public ASTNode {
        std::vector<manifest_ast::Language*> languages = {};
    std::vector<manifest_ast::Field*> fields = {};
  
    // the text of the tree and its errors, shared by every node below
    std::shared_ptr<ASTSource> owner;
  
    __manifest_ast_ROOT_NODE(Manifest)
  };

  const Manifest build(std::string input);
}
