#include "SymbolTable.h"
#include <iostream>
#include <iomanip>

using namespace std;

SymbolTable::SymbolTable()
{
    enterScope("global");
}

void SymbolTable::enterScope(const string &scopeName)
{
    int nextLevel = static_cast<int>(scopeStack.size());
    scopeStack.push_back({nextLevel, scopeName, {}});
}

void SymbolTable::exitScope()
{
    if (scopeStack.size() > 1)
    {
        scopeStack.pop_back();
    }
}

int SymbolTable::getCurrentScopeLevel() const
{
    return scopeStack.empty() ? 0 : scopeStack.back().level;
}

string SymbolTable::getCurrentScopeName() const
{
    return scopeStack.empty() ? "global" : scopeStack.back().name;
}

bool SymbolTable::isGlobalScope() const
{
    return scopeStack.size() == 1;
}

Symbol *SymbolTable::insert(const Symbol &symbol)
{
    if (scopeStack.empty())
        return nullptr;

    auto &currentMap = scopeStack.back().symbols;
    if (currentMap.find(symbol.name) != currentMap.end())
    {
        return nullptr; // Duplicate declaration in current scope
    }

    Symbol copy = symbol;
    copy.scopeLevel = scopeStack.back().level;
    copy.scopeName = scopeStack.back().name;

    allSymbols.push_back(copy);
    Symbol *ptr = &allSymbols.back();
    currentMap[ptr->name] = ptr;
    return ptr;
}

Symbol *SymbolTable::search(const string &name)
{
    for (auto it = scopeStack.rbegin(); it != scopeStack.rend(); ++it)
    {
        auto found = it->symbols.find(name);
        if (found != it->symbols.end())
        {
            return found->second;
        }
    }
    return nullptr;
}

Symbol *SymbolTable::searchCurrentScope(const string &name)
{
    if (scopeStack.empty())
        return nullptr;

    auto &currentMap = scopeStack.back().symbols;
    auto found = currentMap.find(name);
    if (found != currentMap.end())
    {
        return found->second;
    }
    return nullptr;
}

bool SymbolTable::existsInAnyOtherScope(const string &name) const
{
    for (const Symbol &sym : allSymbols)
    {
        if (sym.name == name)
        {
            return true;
        }
    }
    return false;
}

bool SymbolTable::updateType(const string &name, DataType newType)
{
    Symbol *sym = search(name);
    if (!sym)
        return false;
    sym->type = newType;
    return true;
}

bool SymbolTable::updateMemoryLocation(const string &name, const string &newLocation)
{
    Symbol *sym = search(name);
    if (!sym)
        return false;
    sym->memoryLocation = newLocation;
    return true;
}

bool SymbolTable::updateInitialized(const string &name, bool initialized)
{
    Symbol *sym = search(name);
    if (!sym)
        return false;
    sym->isInitialized = initialized;
    return true;
}

bool SymbolTable::updateSymbol(const string &name, const Symbol &updated)
{
    Symbol *sym = search(name);
    if (!sym)
        return false;
    sym->type = updated.type;
    sym->kind = updated.kind;
    sym->memoryLocation = updated.memoryLocation;
    sym->isInitialized = updated.isInitialized;
    sym->paramTypes = updated.paramTypes;
    sym->localFrameSize = updated.localFrameSize;
    return true;
}

const deque<Symbol> &SymbolTable::getAllSymbols() const
{
    return allSymbols;
}

void SymbolTable::display() const
{
    cout << "\n=================================== SYMBOL TABLE ===================================\n";
    cout << left
         << setw(14) << "Name"
         << setw(10) << "Type"
         << setw(12) << "Kind"
         << setw(20) << "Scope"
         << setw(16) << "Memory Loc"
         << setw(10) << "Line:Col" << "\n";
    cout << "------------------------------------------------------------------------------------\n";

    for (const Symbol &sym : allSymbols)
    {
        string scopeStr = sym.scopeName + " (" + to_string(sym.scopeLevel) + ")";
        string posStr = to_string(sym.line) + ":" + to_string(sym.column);

        cout << left
             << setw(14) << sym.name
             << setw(10) << dataTypeToString(sym.type)
             << setw(12) << symbolKindToString(sym.kind)
             << setw(20) << scopeStr
             << setw(16) << sym.memoryLocation
             << setw(10) << posStr << "\n";
    }
    cout << "====================================================================================\n";
}