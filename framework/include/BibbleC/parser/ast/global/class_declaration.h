// Copyright 2026 Jannik Laugmand Bülow

#ifndef BIBBLEC_PARSER_AST_GLOBAL_CLASS_DECLARATION_H
#define BIBBLEC_PARSER_AST_GLOBAL_CLASS_DECLARATION_H

#include "BibbleC/parser/ast/global/attribute.h"
#include "BibbleC/parser/ast/global/function.h"

#include "BibbleC/parser/ast/node.h"

#include "BibbleC/type/class_type.h"

namespace bibblec::parser {
    struct ClassField {
        Type* type;
        std::string name;

        ClassField(Type* type, std::string name) : type(type), name(std::move(name)) {}
    };

    struct ClassMethod {
        enum Kind {
            Normal,
            Constructor,
            Finalizer
        };

        enum Dispatch {
            NonVirtual,
            Virtual
        };

        FunctionType* type;
        std::string name;
        FunctionPtr impl;
        Kind kind;
        Dispatch dispatch;

        ClassMethod(FunctionPtr impl, Kind kind = Normal, Dispatch dispatch = NonVirtual);

        bool isVirtual() const;
    };

    class BIBBLEC_EXPORT ClassDeclaration : public ASTNode {
    public:
        ClassDeclaration(scope::Scope* scope, std::vector<Attribute> attributes, std::string name, std::string externalModuleName, std::vector<ClassField> fields, std::vector<ClassMethod> methods, ClassType* superType, SourcePair source);

        ClassDeclaration(const ClassDeclaration&) = delete;
        ClassDeclaration& operator=(const ClassDeclaration&) = delete;

        std::vector<ASTNode*> getChildren() override;

        ASTNodePtr cloneExternal(scope::Scope* in) override;

        bibblir::Value* codegen(bibblir::IRBuilder& builder, bibblir::Module& module, diagnostic::Diagnostics& diag) override;
        void setEmittedValue(bibblir::IRBuilder& builder, bibblir::Module& module, diagnostic::Diagnostics& diag) override;

        void typeCheck(diagnostic::Diagnostics& diag, bool& exit) override;

    private:
        std::vector<Attribute> mAttributes;
        std::string mName;
        std::string mExternalModuleName;
        std::vector<ClassField> mFields;
        std::vector<ClassMethod> mMethods;
        ClassType* mSuperType;

        scope::Symbol* mSymbol;
    };

    using ClassDeclarationPtr = std::unique_ptr<ClassDeclaration>;
}

#endif //BIBBLEC_PARSER_AST_GLOBAL_CLASS_DECLARATION_H
