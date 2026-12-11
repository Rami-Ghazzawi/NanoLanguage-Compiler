#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <vector>
#include <deque>
#include <unordered_map>

enum class DataType
{
    Int,
    Float,
    Void,
    Unknown
};

enum class SymbolKind
{
    Variable,
    Parameter,
    Function
};

inline std::string dataTypeToString(DataType type)
{
    switch (type)
    {
    case DataType::Int:
        return "int";
    case DataType::Float:
        return "float";
    case DataType::Void:
        return "void";
    case DataType::Unknown:
        return "unknown";
    }
    return "unknown";
}

inline std::string symbolKindToString(SymbolKind kind)
{
    switch (kind)
    {
    case SymbolKind::Variable:
        return "variable";
    case SymbolKind::Parameter:
        return "parameter";
    case SymbolKind::Function:
        return "function";
    }
    return "unknown";
}

struct Symbol
{
    std::string name;
    DataType type;
    SymbolKind kind;
    int scopeLevel;
    std::string scopeName;
    std::string memoryLocation;
    int line;
    int column;

    bool isGlobal = false;
    bool isInitialized = false;
    std::vector<DataType> paramTypes;
    int localFrameSize = 0;
};

class SymbolTable
{
private:
    struct Scope
    {
        int level;
        std::string name;
        std::unordered_map<std::string, Symbol *> symbols;
    };

    std::deque<Symbol> allSymbols; // Stable storage so Symbol* pointers never invalidate
    std::vector<Scope> scopeStack; // Active lexical scope stack

public:
    SymbolTable();

    // Nested scope management
    void enterScope(const std::string &scopeName);
    void exitScope();
    int getCurrentScopeLevel() const;
    std::string getCurrentScopeName() const;
    bool isGlobalScope() const;

    // Insert, search, update, display
    Symbol *insert(const Symbol &symbol);
    Symbol *search(const std::string &name);
    Symbol *searchCurrentScope(const std::string &name);
    bool existsInAnyOtherScope(const std::string &name) const;

    bool updateType(const std::string &name, DataType newType);
    bool updateMemoryLocation(const std::string &name, const std::string &newLocation);
    bool updateInitialized(const std::string &name, bool initialized);
    bool updateSymbol(const std::string &name, const Symbol &updated);

    const std::deque<Symbol> &getAllSymbols() const;
    void display() const;
};

#endif
