// Copyright 2026 Jannik Laugmand Bülow

#include "BibbleC/type/class_type.h"

#include <BibblIR/type/class_type.h>

#include <cassert>
#include <format>

namespace bibblec {
    ClassType::ClassType(std::string moduleName, std::string name, ClassType* baseType)
        : Type(std::format("{}::{}", moduleName, name))
        , mModuleName(std::move(moduleName))
        , mClassName(std::move(name))
        , mBaseType(baseType)
        , mBibblirClass(nullptr) {}

    std::string_view ClassType::getModuleName() const {
        return mModuleName;
    }

    std::string_view ClassType::getClassName() const {
        return mClassName;
    }

    ClassType* ClassType::getBaseType() const {
        return mBaseType;
    }

    void ClassType::updateBaseType(ClassType* baseType) {
        mBaseType = baseType;
    }

    const std::vector<ClassType::Member>& ClassType::getMembers() const {
        assert(mMembers.has_value());
        return mMembers.value();
    }

    bool ClassType::hasMember(std::string_view fieldName) {
        assert(mMembers.has_value());
        return getMember(fieldName) != nullptr;
    }

    ClassType::Member* ClassType::getMember(std::string_view fieldName) {
        assert(mMembers.has_value());

        auto it = std::ranges::find_if(*mMembers, [&fieldName](const Member& field) {
            return field.name == fieldName;
        });
        if (it == mMembers->end()) {
            if (mBaseType == nullptr) return nullptr;
            return mBaseType->getMember(fieldName);
        }

        return &*it;
    }

    bibblir::Field* ClassType::getBibblirField(std::string_view fieldName) {
        Member* field = getMember(fieldName);
        if (field == nullptr || field->isMethod) return nullptr;

        return mBibblirClass->addField(field->type->getBibblirType(), field->name);
    }

    bibblir::Method* ClassType::getBibblirMethod(std::string_view methodName) {
        Member* method = getMember(methodName);
        if (method == nullptr || !method->isMethod) return nullptr;

        return mBibblirClass->addMethod(static_cast<bibblir::FunctionType*>(method->type->getBibblirType()), method->name, method->methodImpl ? method->methodImpl->getLatestValue()->value : nullptr);
    }

    bibblir::AbstractClass* ClassType::getBibblirClass() const {
        return mBibblirClass;
    }

    void ClassType::setFields(std::vector<Member> fields) {
        //assert(!mFields.has_value());
        mMembers = std::move(fields);
    }

    void ClassType::setBibblirClass(bibblir::AbstractClass* clas) {
        mBibblirClass = clas;
    }

    int ClassType::getSize() const {
        return 8;
    }

    bibblir::Type* ClassType::getBibblirType() const {
        return bibblir::Type::GetClassType(mModuleName, mClassName, mBaseType == nullptr ? nullptr : static_cast<bibblir::ClassType*>(mBaseType->getBibblirType()));
    }

    Type::CastLevel ClassType::castTo(Type* destType) const {
        if (destType->isClassType()) {
            const ClassType* current = this;

            while (current != nullptr) {
                if (current == destType) return CastLevel::Implicit;
                current = current->getBaseType();
            }
        }

        return CastLevel::Disallowed;
    }

    std::string ClassType::getSymbolID(Type* thisType) const {
        return std::format("C{}/{};", mModuleName, mClassName);
    }

    bool ClassType::isClassType() const {
        return true;
    }

    static std::vector<std::unique_ptr<ClassType>> classTypes;

    std::vector<ClassType*> ClassType::GetAllClassTypes() {
        std::vector<ClassType*> result;
        result.reserve(classTypes.size());
        for (const auto& type : classTypes) {
            result.emplace_back(type.get());
        }
        return result;
    }

    ClassType* ClassType::Get(const std::string& moduleName, const std::string& name) {
        auto it = std::ranges::find_if(classTypes, [&name, &moduleName](const auto& type) { return type->getClassName() == name && type->getModuleName() == moduleName; });
        if (it != classTypes.end()) return it->get();
        return nullptr;
    }

    ClassType* ClassType::Create(std::string moduleName, std::string name, ClassType* baseType) {
        ClassType* found = Get(moduleName, name);
        if (found) return found;

        classTypes.push_back(std::make_unique<ClassType>(std::move(moduleName), std::move(name), baseType));
        return classTypes.back().get();
    }

    void ClassType::Reset() {
        classTypes.clear();
    }
}
