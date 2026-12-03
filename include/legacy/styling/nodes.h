#pragma once

#include "ast.h"
#include <map>
#include <memory>
#include <variant>

#define __lss_ast_NODE(NAME) \
    NAME(const CSTNode& cst, ASTSource& source); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_children(std::vector<const ASTNode*>& out) const; \
    bool prop_text(const char* key, Text& out) const; \
    bool prop_node(const char* key, const ASTNode*& out) const; \
    void collect_props(std::vector<FlatProp>& out) const;

#define __lss_ast_ROOT_NODE(NAME) \
    NAME(const CSTNode& cst, std::string input); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_children(std::vector<const ASTNode*>& out) const; \
    bool prop_text(const char* key, Text& out) const; \
    bool prop_node(const char* key, const ASTNode*& out) const; \
    void collect_props(std::vector<FlatProp>& out) const;

namespace lss_ast {

  struct Grammar;
  struct TypeDecl;
  struct ModifierDecl;
  struct AssignDecl;
  struct TypeParam;
  struct ModifierParam;
  struct AssignParam;

  // a ruleset is a union of rules, and no node of its own
  typedef std::variant<TypeDecl*, ModifierDecl*, AssignDecl*> Declaration;

  struct TypeDecl : public ASTNode {
        std::vector<lss_ast::TypeParam*> params = {};
    Text name = {};
  
    __lss_ast_NODE(TypeDecl)
  };

  struct ModifierDecl : public ASTNode {
        std::vector<lss_ast::ModifierParam*> params = {};
    Text name = {};
  
    __lss_ast_NODE(ModifierDecl)
  };

  struct AssignDecl : public ASTNode {
        std::vector<lss_ast::AssignParam*> params = {};
    Text scope = {};
  
    __lss_ast_NODE(AssignDecl)
  };

  struct TypeParam : public ASTNode {
        Text value = {};
    Text key = {};
  
    __lss_ast_NODE(TypeParam)
  };

  struct ModifierParam : public ASTNode {
        Text value = {};
    Text key = {};
  
    __lss_ast_NODE(ModifierParam)
  };

  struct AssignParam : public ASTNode {
          std::vector<ASTRef*> modifiers = {};
    ASTRef* type = nullptr;
    Text key = {};
  
    __lss_ast_NODE(AssignParam)
  };

  struct Grammar : public ASTNode {
      std::vector<lss_ast::Declaration> declarations = {};
  
    // the text of the tree and its errors, shared by every node below
    std::shared_ptr<ASTSource> owner;
  
    __lss_ast_ROOT_NODE(Grammar)
  };

  const Grammar build(std::string input);
}
