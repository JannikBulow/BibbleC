// Copyright 2026 Jannik Laugmand Bülow

#include "BibbleC/parser/ast/expression/cast_expression.h"

#include "BibbleC/type/integer_type.h"

#include <BibblIR/ir/constant/constant_int.h>

#include <BibblIR/ir/instruction/binary_instruction.h>
#include <BibblIR/ir/instruction/class_cast_instruction.h>
#include <BibblIR/ir/instruction/int_cast_instruction.h>

namespace bibblec::parser {
    CastExpression::CastExpression(scope::Scope* scope, ASTNodePtr value, Type* destType, SourcePair source)
        : ASTNode(scope, source, destType)
        , mValue(std::move(value)) {}

    std::vector<ASTNode*> CastExpression::getChildren() {
        return {mValue.get()};
    }

    bibblir::Value* CastExpression::codegen(bibblir::IRBuilder& builder, bibblir::Module& module, diagnostic::Diagnostics& diag) {
        bibblir::Value* value = mValue->codegen(builder, module, diag);

        if (mType->isIntegerType() && mValue->getType()->isIntegerType()) {
            return builder.createIntCast(value, mType->getBibblirType());
        } else if (mType->isBooleanType() && mValue->getType()->isIntegerType()) {
            auto constant0 = builder.createConstantInt(0, mValue->getType()->getBibblirType());
            return builder.createCmpNE(value, constant0);
        } else if (mType->isClassType() && mValue->getType()->isClassType()) {
            return builder.createClassCast(value, static_cast<bibblir::ClassType*>(mType->getBibblirType()));
        }

        return value; //TODO: this function must create a bibblir value of the destination type, but realistically, values at runtime don't need any special casting instructions as they're all 64-bit integers
    }

    void CastExpression::typeCheck(diagnostic::Diagnostics& diag, bool& exit) {
        mValue->typeCheck(diag, exit);

        if (mValue->getType()->castTo(mType) == Type::CastLevel::Disallowed) {
            diag.reportCompilerError(mSource,
                std::format("can't cast from '{}{}{}' to '{}{}{}'",
                    fmt::bold, mValue->getType()->getName(), fmt::reset,
                    fmt::bold, mType->getName(), fmt::red)
            );
            exit = true;
        }
    }

    bool CastExpression::triviallyImplicitCast(diagnostic::Diagnostics& diag, Type* destType) {
        return mValue->triviallyImplicitCast(diag, destType);
    }
}
