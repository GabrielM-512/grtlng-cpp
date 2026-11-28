#include "prettyPrinter.h"

#include <format>
#include <iostream>

class PrettyPrinter : public Expr::ExprVisitor, Stmt::StmtVisitor {
    int tabs = 0;
public:

    static std::string operatorString(Lexing::TokenType type) {
        return Lexing::Token::toString(type).substr(1, 1);
    }

    static std::string operatorString(Lexing::Token token) {
        return operatorString(token.type);
    }

    std::string expression(Expr::Expr* expr) {
        return std::get<std::string> (expr->accept(this));
    }

    std::string statement(Stmt::Stmt* stmt) {
        return std::format("{:{}s}", "", tabs) + std::get<std::string> (stmt->accept(this));
    }

    ExprVisitResults visitBinaryExpr(Expr::Binary* expr) override {
        return "( " + expression(expr->left) + " " +
                    operatorString(expr->operatorType) + " " +
                    expression(expr->right) + " )";
    }

    ExprVisitResults visitUnaryExpr(Expr::Unary* expr) override {
        return "( " + operatorString(expr->operatorType) +
            expression (expr->right) + " )";
    }

    ExprVisitResults visitNumberExpr(Expr::Number* expr) override {
        return std::to_string(expr->value);
    }

    ExprVisitResults visitIdentifierExpr(Expr::Identifier* expr) override {
        return expr->token.lexeme;
    }

    ExprVisitResults visitAssignExpr(Expr::Assign *expr) override {
        return "( " + std::string(expr->name.lexeme) + " = "
                    + expression(expr->value) + " )";
    }

    ExprVisitResults visitCallExpr(Expr::Call *expr) override {
        std::string string = std::string("( ") + expression(expr->callee) + std::string("( ");

        for (Expr::Expr* arg : expr->args) {
            string.append(expression(arg) + ", ");
        }
        if (!expr->args.empty()) string = string.substr(0, string.size() - 2);

        string += " ) )";

        return string;
    }

    ExprVisitResults visitLogicalExpr(Expr::Logical *expr) override {
        return "( " + expression(expr->left) + operatorString(expr->operatorType) + expression(expr->right) + " )";
    }

    ExprVisitResults visitConditionalExpr(Expr::Conditional *expr) override {
        return "( ( " + expression(expr->condition) + " ) ? ( " + expression(expr->thenBranch) + " ) : ( " + expression(expr->elseBranch) + " ) )";
    }


    StmtVisitResults visitExpressionStmt(Stmt::Expression *stmt) override {
        return "[EXPR] " + expression(stmt->expression);
    }

    StmtVisitResults visitBlockStmt(Stmt::Block *stmt) override {
        std::string output = "{\n";

        tabs += 4;

        for (Stmt::Stmt* current : stmt->statements) {
            output.append(statement(current) + "\n");
        }

        tabs -= 4;

        return output + std::format("{:{}s}", "", tabs) + "}";
    }

    StmtVisitResults visitIfStmt(Stmt::If *stmt) override {
        std::string output = "IF (" + expression(stmt->condition) + ")\n    "
        + statement(stmt->thenBranch);

        if (stmt->elseBranch == nullptr) output.append(std::format("\n{:{}s}NO ELSE", "", tabs));
        else output.append(std::format("\n{:{}s}ELSE\n", "", tabs) + "    " + statement(stmt->elseBranch));

        return output;
    }

    StmtVisitResults visitPrintStmt(Stmt::Print *stmt) override {
        return "PRINT " + expression(stmt->expression);
    }

    StmtVisitResults visitForStmt(Stmt::For *stmt) override {

        std::string init = (stmt->initialiser == nullptr ? "" : statement(stmt->initialiser)) + ";";
        std::string condition = expression(stmt->condition) + ";";
        std::string increment = (stmt->incrementer == nullptr ? "" : expression(stmt->incrementer)) + ")";

        std::string body = statement(stmt->body);

        return "FOR (" + init + condition + increment + body;
    }

    StmtVisitResults visitWhileStmt(Stmt::While *stmt) override {
        return "WHILE (" + expression(stmt->condition) + ") DO\n"
            + statement(stmt->body);
    }

    StmtVisitResults visitVariableDeclarationStmt(Stmt::VariableDeclaration *stmt) override {
        std::string dataType = Lexing::Token::toString(stmt->dataType);
        dataType = dataType.substr(1, dataType.size() - 2);

        return "Declare Variable '" + std::string(stmt->name.lexeme) + "' of type " + dataType +
            (stmt->value == nullptr ? " without value" : " with value = " + expression(stmt->value));
    }

    StmtVisitResults visitFunctionStmt(Stmt::Function *stmt) override {
        std::string output = std::string(stmt->name.lexeme) + "(";

        for (const Stmt::VariableDeclaration* param : stmt->params) {
            std::string dataType = Lexing::Token::toString(param->dataType);
            output += dataType.substr(1, dataType.size() - 2) + " " + param->name.lexeme + ", ";
        }

        if (!stmt->params.empty())
            output = output.substr(0, output.size() - 2);

        output += ")\n";

        output += statement(stmt->body);

        return output;
    }

    StmtVisitResults visitReturnStmt(Stmt::Return *stmt) override {
        std::string value;
        if (stmt->value != nullptr) value = expression(stmt->value);
        return "RETURN " + value;
    }

    std::string print(const Compiler::SyntaxTree& tree) {
        std::string output;

        for (Stmt::Stmt* current : tree.variables) {
            output.append(statement(current) + "\n");
        }

        for (Stmt::Stmt* current : tree.functions) {
            output.append(statement(current) + "\n");
        }

        return output;
    }

    StmtVisitResults visitBreakStmt(Stmt::Break *) override {
        return "BREAK";
    }

    StmtVisitResults visitContinueStmt(Stmt::Continue *) override {
        return "CONTINUE";
    }

    StmtVisitResults visitSwitchStmt(Stmt::Switch *) override {
        // TODO
        return "";
    }
};

std::string Printer::print(const Compiler::SyntaxTree& tree) {
    PrettyPrinter printer;
    return printer.print(tree);
}
