// Copyright 2026 Jannik Laugmand Bülow

#include "BibbleC/parser/ast/expression/member_access.h"

#include "BibbleC/type/function_type.h"

#include <BibblIR/ir/instruction/array_instruction.h>
#include <BibblIR/ir/instruction/getmember_instruction.h>
#include <BibblIR/ir/instruction/load_instruction.h>
#include <BibblIR/ir/instruction/string_instruction.h>

#include <BibblIR/ir/instruction.h>

namespace bibblec::parser {
    MemberAccess::MemberAccess(scope::Scope* scope, ASTNodePtr object, std::string id, SourcePair source)
        : ASTNode(scope, source)
        , mObject(std::move(object))
        , mId(std::move(id))
        , mClassType(nullptr) {}

    std::vector<ASTNode*> MemberAccess::getChildren() {
        return {mObject.get()};
    }

    bibblir::Value* MemberAccess::codegen(bibblir::IRBuilder& builder, bibblir::Module& module, diagnostic::Diagnostics& diag) {
        bibblir::Value* object = mObject->codegen(builder, module, diag);
        Type* objectType = mObject->getType();

        if (objectType->isStringType()) {
            return builder.createStrlen(object);
        } else if (objectType->isArrayType()) {
            return builder.createArrayLength(object);
        } else if (objectType->isClassType()) {
            bibblir::Value* getmember = builder.createGetMember(object, mIsMethod ? static_cast<bibblir::Value*>(mClassType->getBibblirMethod(mId)) : mClassType->getBibblirField(mId));
            return builder.createLoad(getmember);
        }
    }

    void MemberAccess::typeCheck(diagnostic::Diagnostics& diag, bool& exit) {
        mObject->typeCheck(diag, exit);

        Type* objectType = mObject->getType();

        if (objectType->isStringType() || objectType->isArrayType()) {
            if (mId != "length") {
                diag.reportCompilerError(mSource,
                     std::format("'{}{}{}' has no member named '{}{}{}'",
                         fmt::bold, objectType->getName(), fmt::reset,
                         fmt::bold, mId, fmt::reset)
                 );
                exit = true;
                mType = Type::Get("error-type");
                return;
            }

            mClassType = nullptr; // not needed
            mType = Type::Get("ulong"); //TODO: implicit cast
        } else if (objectType->isClassType()) {
            mClassType = static_cast<ClassType*>(objectType);

            ClassType::Member* member = mClassType->getMember(mId);
            if (member) {
                mObject = CastTo(mObject, member->owner);

                mType = member->type;
                mIsMethod = member->isMethod;

                if (mIsMethod) {
                    mType = static_cast<FunctionType*>(mType)->getReturnType();
                }
            } else {
                auto functions = mScope->getCandidateFunctions(mId);
                if (!functions.empty()) {
                    for (scope::Symbol* function : functions) {
                        if (auto* functionType = dynamic_cast<FunctionType*>(function->type)) {
                            if (functionType->getArgumentTypes()[0] == mClassType) {
                                return;
                            }
                        }
                    }
                }

                diag.reportCompilerError(mSource,
                    std::format("class '{}{}{}' has no member named '{}{}{}'",
                        fmt::bold, mClassType->getName(), fmt::reset,
                        fmt::bold, mId, fmt::reset)
                );
                exit = true;
                mType = Type::Get("error-type");
            }
        } else {
            diag.reportCompilerError(mSource,
                std::format("'{}operator.{}' used on non-object value",
                    fmt::bold, fmt::reset)
            );
            exit = true;
            mType = Type::Get("error-type");
        }
    }
}
