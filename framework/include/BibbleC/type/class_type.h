// Copyright 2026 Jannik Laugmand Bülow

#ifndef BIBBLEC_TYPE_CLASS_TYPE_H
#define BIBBLEC_TYPE_CLASS_TYPE_H

#include "BibbleC/scope/symbol.h"

#include "BibbleC/type/type.h"

#include <BibblIR/ir/abstract_class.h>

namespace bibblec {
    class BIBBLEC_EXPORT ClassType : public Type {
    public:
        struct Member {
            ClassType* owner;
            Type* type;
            std::string name;
            bool isMethod;

            scope::Symbol* methodImpl; // this is ass
        };

        ClassType(std::string moduleName, std::string name, ClassType* baseType);

        std::string_view getModuleName() const;
        std::string_view getClassName() const;
        ClassType* getBaseType() const;

        void updateBaseType(ClassType* baseType); // cuz of some weird ahh pending code from a bit ago i don't wanna rewrite, i just do this

        const std::vector<Member>& getMembers() const;
        bool hasMember(std::string_view fieldName);
        Member* getMember(std::string_view fieldName);

        bibblir::Field* getBibblirField(std::string_view fieldName);
        bibblir::Method* getBibblirMethod(std::string_view methodName);

        bibblir::AbstractClass* getBibblirClass() const;

        void setFields(std::vector<Member> fields);
        void setBibblirClass(bibblir::AbstractClass* clas);

        int getSize() const override;

        bibblir::Type* getBibblirType() const override;

        CastLevel castTo(Type* destType) const override;
        std::string getSymbolID(Type* thisType) const override;

        bool isClassType() const override;

        static std::vector<ClassType*> GetAllClassTypes();
        static ClassType* Get(const std::string& moduleName, const std::string& name);
        static ClassType* Create(std::string moduleName, std::string name, ClassType* baseType);
        static void Reset();

    private:
        std::string mModuleName;
        std::string mClassName;
        ClassType* mBaseType;

        std::optional<std::vector<Member>> mMembers;
        bibblir::AbstractClass* mBibblirClass; // to get field nodes
    };
}

#endif //BIBBLEC_TYPE_CLASS_TYPE_H
