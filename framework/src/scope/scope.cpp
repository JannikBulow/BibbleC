// Copyright 2026 Jannik Laugmand Bülow

#include "BibbleC/scope/scope.h"

#include <ranges>
#include <unordered_set>

namespace std {
    template<class A, class B>
    struct hash<std::pair<A, B>> {
        using transparent = void;

        size_t operator()(const std::pair<A, B>& value) const noexcept {
            return std::hash<A>()(value.first) ^ std::hash<B>()(value.second);
        }
    };
}

namespace bibblec::scope {
    static bool IsVisibleUnqualified(const Symbol& symbol, std::string_view currentModule) {
        return symbol.module.empty() || symbol.module == currentModule;
    }

    Scope::Scope(std::optional<std::string> moduleName, Scope* parent)
        : mParent(parent)
        , mModuleName(std::move(moduleName)) {
        if (parent) parent->mChildren.push_back(this);
    }

    Scope* Scope::getParent() const {
        return mParent;
    }

    const std::vector<Scope*>& Scope::getChildren() const {
        return mChildren;
    }

    const std::vector<SymbolPtr>& Scope::getSymbols() const {
        return mSymbols;
    }

    std::string_view Scope::getModuleName() const {
        for (const Scope& scope : *this) {
            if (scope.mModuleName.has_value()) return scope.mModuleName.value();
        }
        return "bad scope without module";
    }

    std::pair<std::string, bool> Scope::insertModuleAlias(std::string alias, std::string moduleName) {
        auto [it, inserted] = mImportedModules.emplace(std::move(alias), std::move(moduleName));
        return {it->second, inserted};
    }

    const std::string* Scope::findModule(const std::string& alias) const {
        for (const Scope& scope : *this) {
            auto it = scope.mImportedModules.find(alias);
            if (it != scope.mImportedModules.end()) return &it->second;
        }
        return nullptr;
    }

    std::vector<std::string> Scope::getVisibleModuleAliases() const {
        std::vector<std::string> result;

        for (const Scope& scope : *this) {
            result.reserve(result.size() + scope.mImportedModules.size());

            for (const auto& alias : scope.mImportedModules | std::views::keys) {
                result.push_back(alias);
            }
        }

        return result;
    }

    Symbol* Scope::getLatestSymbol() const {
        return mSymbols.back().get();
    }

    Symbol* Scope::resolveSymbol(std::string_view name) const {
        std::string_view currentModule = getModuleName();
        for (const Scope& scope : *this) {
            auto it = std::ranges::find_if(scope.mSymbols, [&name, &currentModule](const SymbolPtr& symbol) {
                return symbol->name == name && IsVisibleUnqualified(*symbol, currentModule);
            });

            if (it != scope.mSymbols.end()) {
                return it->get();
            }
        }
        return nullptr;
    }

    Symbol* Scope::resolveQualifiedSymbol(std::string_view module, std::string_view name) const {
        for (const Scope& scope : *this) {
            auto it = std::ranges::find_if(scope.mSymbols, [&module, &name](const SymbolPtr& symbol) {
                return symbol->name == name && symbol->module == module;
            });

            if (it != scope.mSymbols.end()) {
                return it->get();
            }
        }
        return nullptr;
    }

    std::vector<Symbol*> Scope::getVisibleCandidateFunctions(std::string_view name) const {
        std::string_view currentModule = getModuleName();
        std::vector<Symbol*> candidates;
        for (const Scope& scope : *this) {
            for (const SymbolPtr& symbol : scope.mSymbols) {
                if (symbol->name == name && IsVisibleUnqualified(*symbol, currentModule)) {
                    candidates.push_back(symbol.get());
                }
            }
        }
        return candidates;
    }

    std::vector<Symbol*> Scope::getQualifiedCandidateFunctions(std::string_view module, std::string_view name) const {
        std::vector<Symbol*> candidates;
        for (const Scope& scope : *this) {
            for (const SymbolPtr& symbol : scope.mSymbols) {
                if (symbol->name == name && symbol->module == module) {
                    candidates.push_back(symbol.get());
                }
            }
        }
        return candidates;
    }

    std::vector<Symbol*> Scope::getCandidateFunctions(std::string_view name) const {
        std::vector<Symbol*> candidates;
        for (const Scope& scope : *this) {
            for (const SymbolPtr& symbol : scope.mSymbols) {
                if (symbol->name == name) {
                    candidates.push_back(symbol.get());
                }
            }
        }
        return candidates;
    }

    void Scope::addSymbol(SymbolPtr symbol) {
        mSymbols.push_back(std::move(symbol));
    }

    std::vector<Symbol*> Scope::getVisibleSymbols() const {
        std::vector<Symbol*> result;
        std::unordered_set<std::pair<std::string, std::string>> shadowedNames;

        for (const Scope& scope : *this) {
            result.reserve(result.size() + scope.mSymbols.size());

            for (const SymbolPtr& symbol : scope.mSymbols) {
                std::pair<std::string, std::string> key(symbol->module, symbol->name);

                if (shadowedNames.contains(key)) continue;

                result.push_back(symbol.get());
                shadowedNames.insert(std::move(key));
            }
        }

        return result;
    }

    Type* Scope::getCurrentReturnType() const {
        for (const Scope& scope : *this) {
            if (scope.mCurrentReturnType) return scope.mCurrentReturnType;
        }
        return nullptr;
    }

    void Scope::setCurrentReturnType(Type* type) {
        mCurrentReturnType = type;
    }

    bibblir::BasicBlock*& Scope::continueBB() {
        return mContinueBB;
    }

    bibblir::BasicBlock*& Scope::breakBB() {
        return mBreakBB;
    }

    std::string& Scope::label() {
        return mLabel;
    }

    bibblir::BasicBlock* Scope::getContinueBB(std::string_view label) const {
        for (const Scope& scope : *this) {
            if (scope.mContinueBB) {
                if (label.empty() || scope.mLabel == label) return scope.mContinueBB;
            }
        }
        return nullptr;
    }

    bibblir::BasicBlock* Scope::getBreakBB(std::string_view label) const {
        for (const Scope& scope : *this) {
            if (scope.mBreakBB) {
                if (label.empty() || scope.mLabel == label) return scope.mBreakBB;
            }
        }
        return nullptr;
    }
}
