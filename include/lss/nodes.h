#pragma once

#include "ast.h"
#include <map>
#include <variant>

#define __lss_ast_NODE(NAME) \
    NAME(const CSTNode& cst, const std::string& input); \
    ~NAME(); \
    const std::string to_str() const; \
    const std::string to_json() const; \
    const char* rule() const; \
    void collect_errors(std::vector<ASTError>& out) const; \
    void collect_nodes(std::vector<const ASTNode*>& out) const;

namespace lss_ast {

  struct Grammar;
  struct Declaration;
  struct TypeDecl;
  struct ModifierDecl;
  struct AssignDecl;
  struct Param;
  struct AssignParam;
  struct ModifierRef;

  struct Declaration : public ASTNode {
    std::variant<TypeDecl*, ModifierDecl*, AssignDecl*> node;
  
    __lss_ast_NODE(Declaration)
  };

  struct TypeDecl : public ASTNode {
        std::vector<lss_ast::Param*> params = {};
    std::string name = "";
  
    __lss_ast_NODE(TypeDecl)
  };

  struct ModifierDecl : public ASTNode {
        std::vector<lss_ast::Param*> params = {};
    std::string name = "";
  
    __lss_ast_NODE(ModifierDecl)
  };

  struct AssignDecl : public ASTNode {
        std::vector<lss_ast::AssignParam*> params = {};
    std::string scope = "";
  
    __lss_ast_NODE(AssignDecl)
  };

  struct Param : public ASTNode {
        std::string value = "";
    std::string key = "";
  
    __lss_ast_NODE(Param)
  };

  struct AssignParam : public ASTNode {
          std::vector<lss_ast::ModifierRef*> modifiers = {};
    std::string type = "";
    std::string key = "";
  
    __lss_ast_NODE(AssignParam)
  };

  struct ModifierRef : public ASTNode {
      std::string name = "";
  
    __lss_ast_NODE(ModifierRef)
  };

  struct Grammar : public ASTNode {
      std::vector<lss_ast::Declaration*> declarations = {};
  
    __lss_ast_NODE(Grammar)
  };

  const Grammar build(std::string input);
}
