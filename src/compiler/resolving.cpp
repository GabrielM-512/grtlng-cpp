#include "resolving.h"

#include <utility>

#include "classifying.h"

using namespace Resolving;

/*
     SSSS     CCC    OOO    PPPP    EEEEE
    S        C      O   O   P   P   E
     SSS    C       O   O   PPPP    EEEEE
        S    C      O   O   P       E
    SSSS      CCC    OOO    P       EEEEE
 */

bool Scope::hasVar(const std::string& name) const {
    return symbols.contains(name);
}

void Scope::createVar(const std::string& name) {
    symbols.insert({name, false});
}

void Scope::activateVar(const std::string& name) {
    symbols.find(name)->second = true;
}

bool Scope::isActivated(const std::string& name) const {
    return symbols.find(name)->second;
}

std::unordered_set<std::string> Scope::getNames() {
    std::unordered_set<std::string> keys;
    for (auto c : std::views::keys(symbols)) keys.emplace(c);
    return keys;
}

/*
    RRRR    EEEEE    SSSS    OOO    L       V   V   EEEEE   RRRR
    R   R   E       S       O   O   L       V   V   E       R   R
    RRRR    EEEEE    SSS    O   O   L        V V    EEEEE   RRRR
    R  R    E           S   O   O   L        V V    E       R  R
    R   R   EEEEE   SSSS     OOO    LLLLL     V     EEEEE   R   R
 */

class Resolver : public Expr::ExprVisitor, public Stmt::StmtVisitor {
    Compiler::SyntaxTree& tree;
    Error::ErrorHandler &handler;
    Scope* current;
    Scope* global;
    bool globalPhase = true;
    Classifying::Classifier classifier;
    std::unordered_set<std::string> natives;

    void expression(Expr::Expr* expr) {
        expr->accept(this);
    }

    void statement(Stmt::Stmt* stmt) {
        stmt->accept(this);
    }

    [[nodiscard]] Scope* findScope(const std::string& name) const {
        Scope* searching = current;

        while (true) {
            if (searching->hasVar(name)) return searching;

            if (searching->enclosing == nullptr) return nullptr;

            searching = searching->enclosing;
        }
    }

    void beginScope() {
        current = new Scope(current);
    }

    void endScope() {
        Scope* saved = current->enclosing;
        delete current;
        current = saved;
    }

    [[nodiscard]] bool varExists(const std::string& name) const {
        return findScope(name) != nullptr;
    }

    [[nodiscard]] bool varActivated(const std::string& name) const {
        return findScope(name)->isActivated(name);
    }

    void activateVar(const std::string& name) const {
        Scope* location = findScope(name);
        location->activateVar(name);
    }

    void error(std::string message, std::string hint, Lexing::Token token) const {
        handler.compileError(std::move(message), std::move(hint), token);
        tree.success = false;
    }

    void error(std::string message, Lexing::Token token) const {
        error(std::move(message), "", token);
    }

public:
    Resolver(Compiler::SyntaxTree& tree, Error::ErrorHandler &handler) : tree(tree), handler(handler) {
        current = new Scope();
        global = current;
        Value::defineNativesResolver(current);

        // at the beginning, the global scope only contains the newly defined native functions
        natives = global->getNames();
    }

    ~Resolver() override {
        endScope(); // delete the global scope
    }

/*
    EEEEE   X   X   PPPP    RRRR    EEEEE    SSSS    SSSS   IIIII    OOO    N   N    SSSS
    E        X X    P   P   R   R   E       S       S        III    O   O   NN  N   S
    EEEEE     X     PPPP    RRRR    EEEEE    SSS     SSS     III    O   O   N N N    SSS
    E        X X    P       R  R    E           S       S    III    O   O   N  NN       S
    EEEEE   X   X   P       R   R   EEEEE   SSSS    SSSS    IIIII    OOO    N   N   SSSS
*/

    ExprVisitResults visitAssignExpr(Expr::Assign *expr) override {
        Expr::Identifier target(expr->name);
        expression(&target);

        expression(expr->value);

        return std::monostate();
    }

    ExprVisitResults visitBinaryExpr(Expr::Binary *expr) override {
        expression(expr->left);
        expression(expr->right);

        return std::monostate();
    }

    ExprVisitResults visitCallExpr(Expr::Call *expr) override {
        if (globalPhase) {
            error("Tried using a function call to initialise a global variable", expr->paren);
        }
        expression(expr->callee);

        for (Expr::Expr* arg : expr->args)
            expression(arg);

        return std::monostate();
    }

    ExprVisitResults visitIdentifierExpr(Expr::Identifier *expr) override {
        if (!varExists(expr->token.lexeme)) {
            error("Unknown symbol \"" + std::string(expr->token.lexeme) + "\"", expr->token);
            return std::monostate();
        }

        if (!varActivated(expr->token.lexeme))
            error("Symbol \"" + std::string(expr->token.lexeme) + "\" used in its own initialiser", expr->token);

        // check if it's a native function
        if (findScope(expr->token.lexeme) == global && natives.contains(expr->token.lexeme)) {
            tree.usedNatives.emplace(expr->token.lexeme);
        }

        return std::monostate();
    }

    ExprVisitResults visitNumberExpr(Expr::Number *) override {
        return std::monostate();
    }

    ExprVisitResults visitUnaryExpr(Expr::Unary *expr) override {
        expression(expr->right);
        return std::monostate();
    }

    ExprVisitResults visitLogicalExpr(Expr::Logical *expr) override {
        expression(expr->left);
        expression(expr->right);
        return std::monostate();
    }

    ExprVisitResults visitConditionalExpr(Expr::Conditional *expr) override {
        expression(expr->condition);
        expression(expr->thenBranch);
        expression(expr->elseBranch);
        return std::monostate();
    }

/*
     SSSS   TTTTT     A     TTTTT   EEEEE   M   M   EEEEE   N   N   TTTTT    SSSS
    S         T      A A      T     E       MM MM   E       NN  N     T     S
     SSS      T      AAA      T     EEEEE   M M M   EEEEE   N N N     T      SSS
        S     T     A   A     T     E       M   M   E       N  NN     T         S
    SSSS      T     A   A     T     EEEEE   M   M   EEEEE   N   N     T     SSSS
*/
    void resolveBlock(const Stmt::Block* stmt, const Scope* base) {
        if (base == nullptr) current = new Scope(current);
        else current = new Scope(current, *base);

        for (Stmt::Stmt* currentStatement : stmt->statements) {
            statement(currentStatement);
        }

        endScope();
    }

    void resolveBlock(Stmt::Block* stmt) {
        resolveBlock(stmt, nullptr);
    }

    StmtVisitResults visitBlockStmt(Stmt::Block *stmt) override {
        resolveBlock(stmt);
        return std::monostate();
    }

    StmtVisitResults visitExpressionStmt(Stmt::Expression *stmt) override {
        expression(stmt->expression);
        return std::monostate();
    }

    StmtVisitResults visitFunctionStmt(Stmt::Function *stmt) override {
        Scope params;

        for (Stmt::VariableDeclaration* param : stmt->params) {
            const std::string name = param->name.lexeme;
            if (params.hasVar(name)) {
                error("Redeclared parameter \"" + std::string(param->name.lexeme) + "\" in function \"" + std::string(stmt->name.lexeme) + "\"", param->name);
                continue;
            }

            if (!name.empty()) {
                params.createVar(name);
                params.activateVar(name);
            }

        }

        globalPhase = false;

        resolveBlock(stmt->body, &params);

        globalPhase = true;

        return std::monostate();
    }

    StmtVisitResults visitIfStmt(Stmt::If *stmt) override {
        expression(stmt->condition);
        statement(stmt->thenBranch);
        if (stmt->elseBranch != nullptr) statement(stmt->elseBranch);

        return std::monostate();
    }

    StmtVisitResults visitReturnStmt(Stmt::Return *stmt) override {
        if (stmt->value != nullptr) expression(stmt->value);
        return std::monostate();
    }

    StmtVisitResults visitVariableDeclarationStmt(Stmt::VariableDeclaration *stmt) override {
        if (current->hasVar(stmt->name.lexeme))
            error("Redeclared variable \"" + std::string(stmt->name.lexeme) + "\" in same scope", stmt->name);
        else
            current->createVar(stmt->name.lexeme);

        if (stmt->value != nullptr) expression(stmt->value);

        activateVar(stmt->name.lexeme);

        return std::monostate();
    }

    StmtVisitResults visitForStmt(Stmt::For *stmt) override {

        beginScope();

        if (stmt->initialiser != nullptr) statement(stmt->initialiser);

        expression(stmt->condition);
        if (stmt->incrementer != nullptr) expression(stmt->incrementer);

        statement(stmt->body);

        endScope();

        return std::monostate();
    }

    StmtVisitResults visitWhileStmt(Stmt::While *stmt) override {
        expression(stmt->condition);
        statement(stmt->body);

        return std::monostate();
    }

    StmtVisitResults visitBreakStmt(Stmt::Break *) override {
        return std::monostate();
    }

    StmtVisitResults visitContinueStmt(Stmt::Continue *) override {
        return std::monostate();
    }

    StmtVisitResults visitSwitchStmt(Stmt::Switch *stmt) override {
        expression(stmt->condition);

        for (const Stmt::Case& currentCase : stmt->cases) {
            if (currentCase.value.has_value() && !classifier.isConstexprQualified(currentCase.value.value())) error("Tried using a non-constant expression as a condition for a switch case", currentCase.valueToken);

            for (Stmt::Stmt* currentStmt : currentCase.content) {
                statement(currentStmt);
            }
        }
        return std::monostate();
    }

    void resolve() {
        for (Stmt::VariableDeclaration* var : tree.variables) {
            statement(var);
        }

        // loop separately to bind to names before resolving contents
        for (Stmt::Function* func : tree.functions) {
            if (varExists(func->name.lexeme)) {
                error("Redeclared function \"" + std::string(func->name.lexeme) + "\"",
                "No functions may be declared using names of native functions",
                func->name);
            }

            current->createVar(func->name.lexeme);
            activateVar(func->name.lexeme);
        }

        for (Stmt::Function* func : tree.functions) {
            statement(func);
        }
    }
};

void Resolving::resolve(Compiler::SyntaxTree &program, Error::ErrorHandler &handler) {
    Resolver resolver(program, handler);

    resolver.resolve();
}