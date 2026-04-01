#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include <vector>
#include <memory>
#include <variant>
#include <stdexcept>
#include <string>

enum class ValueType
{
    SAYI,
    METIN,
    MANTIKSAL
};

using LiteralValue = std::variant<double, std::string, bool>;

struct Expr
{
    virtual ~Expr() {}
};

struct LiteralExpr : Expr
{
    LiteralValue value;
    explicit LiteralExpr(const LiteralValue& v) : value(v) {}
};

struct VariableExpr : Expr
{
    std::string name;
    explicit VariableExpr(const std::string& n) : name(n) {}
};

struct UnaryExpr : Expr
{
    Token op;
    std::shared_ptr<Expr> right;

    UnaryExpr(const Token& o, std::shared_ptr<Expr> r) : op(o), right(r) {}
};

struct BinaryExpr : Expr
{
    std::shared_ptr<Expr> left;
    Token op;
    std::shared_ptr<Expr> right;

    BinaryExpr(std::shared_ptr<Expr> l, const Token& o, std::shared_ptr<Expr> r)
        : left(l), op(o), right(r) {}
};

struct Stmt
{
    virtual ~Stmt() {}
};

struct VarDeclStmt : Stmt
{
    ValueType type;
    std::string name;
    std::shared_ptr<Expr> initializer;

    VarDeclStmt(ValueType t, const std::string& n, std::shared_ptr<Expr> init)
        : type(t), name(n), initializer(init) {}
};

struct AssignStmt : Stmt
{
    std::string name;
    std::shared_ptr<Expr> value;

    AssignStmt(const std::string& n, std::shared_ptr<Expr> v) : name(n), value(v) {}
};

struct PrintStmt : Stmt
{
    std::shared_ptr<Expr> expr;
    explicit PrintStmt(std::shared_ptr<Expr> e) : expr(e) {}
};

struct BlockStmt : Stmt
{
    std::vector<std::shared_ptr<Stmt>> statements;
    explicit BlockStmt(const std::vector<std::shared_ptr<Stmt>>& s) : statements(s) {}
};

struct IfStmt : Stmt
{
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Stmt> thenBranch;
    std::shared_ptr<Stmt> elseBranch;

    IfStmt(std::shared_ptr<Expr> c, std::shared_ptr<Stmt> t, std::shared_ptr<Stmt> e)
        : condition(c), thenBranch(t), elseBranch(e) {}
};

struct WhileStmt : Stmt
{
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Stmt> body;

    WhileStmt(std::shared_ptr<Expr> c, std::shared_ptr<Stmt> b) : condition(c), body(b) {}
};

class Parser
{
private:
    const std::vector<Token>& tokens;
    size_t current;

    bool isAtEnd() const
    {
        return peek().type == TokenType::END_OF_FILE;
    }

    const Token& peek() const
    {
        return tokens[current];
    }

    const Token& previous() const
    {
        return tokens[current - 1];
    }

    const Token& advance()
    {
        if (!isAtEnd()) current++;
        return previous();
    }

    bool check(TokenType type) const
    {
        if (isAtEnd()) return false;
        return peek().type == type;
    }

    bool match(std::initializer_list<TokenType> types)
    {
        for (TokenType type : types)
        {
            if (check(type))
            {
                advance();
                return true;
            }
        }
        return false;
    }

    const Token& consume(TokenType type, const std::string& message)
    {
        if (check(type)) return advance();
        throw std::runtime_error(message);
    }

    std::shared_ptr<Stmt> declaration()
    {
        if (match({ TokenType::KW_SAYI })) return varDeclaration(ValueType::SAYI);
        if (match({ TokenType::KW_METIN })) return varDeclaration(ValueType::METIN);
        if (match({ TokenType::KW_MANTIKSAL })) return varDeclaration(ValueType::MANTIKSAL);
        return statement();
    }

    std::shared_ptr<Stmt> varDeclaration(ValueType type)
    {
        Token name = consume(TokenType::IDENTIFIER, "Degisken adi bekleniyordu.");
        consume(TokenType::ASSIGN, "'=' bekleniyordu.");
        std::shared_ptr<Expr> init = expression();
        consume(TokenType::SEMICOLON, "';' bekleniyordu.");
        return std::make_shared<VarDeclStmt>(type, name.lexeme, init);
    }

    std::shared_ptr<Stmt> statement()
    {
        if (match({ TokenType::KW_YAZDIR })) return printStatement();
        if (match({ TokenType::KW_EGER })) return ifStatement();
        if (match({ TokenType::KW_IKEN })) return whileStatement();
        if (match({ TokenType::LEFT_BRACE })) return blockStatement();

        if (check(TokenType::IDENTIFIER) &&
            current + 1 < tokens.size() &&
            tokens[current + 1].type == TokenType::ASSIGN)
        {
            return assignStatement();
        }

        throw std::runtime_error("Gecersiz ifade.");
    }

    std::shared_ptr<Stmt> assignStatement()
    {
        Token name = advance();
        consume(TokenType::ASSIGN, "'=' bekleniyordu.");
        std::shared_ptr<Expr> expr = expression();
        consume(TokenType::SEMICOLON, "';' bekleniyordu.");
        return std::make_shared<AssignStmt>(name.lexeme, expr);
    }

    std::shared_ptr<Stmt> printStatement()
    {
        consume(TokenType::LEFT_PAREN, "'(' bekleniyordu.");
        std::shared_ptr<Expr> expr = expression();
        consume(TokenType::RIGHT_PAREN, "')' bekleniyordu.");
        consume(TokenType::SEMICOLON, "';' bekleniyordu.");
        return std::make_shared<PrintStmt>(expr);
    }

    std::shared_ptr<Stmt> ifStatement()
    {
        consume(TokenType::LEFT_PAREN, "'(' bekleniyordu.");
        std::shared_ptr<Expr> condition = expression();
        consume(TokenType::RIGHT_PAREN, "')' bekleniyordu.");

        std::shared_ptr<Stmt> thenBranch = statement();
        std::shared_ptr<Stmt> elseBranch = nullptr;

        if (match({ TokenType::KW_DEGILSE }))
            elseBranch = statement();

        return std::make_shared<IfStmt>(condition, thenBranch, elseBranch);
    }

    std::shared_ptr<Stmt> whileStatement()
    {
        consume(TokenType::LEFT_PAREN, "'(' bekleniyordu.");
        std::shared_ptr<Expr> condition = expression();
        consume(TokenType::RIGHT_PAREN, "')' bekleniyordu.");
        std::shared_ptr<Stmt> body = statement();
        return std::make_shared<WhileStmt>(condition, body);
    }

    std::shared_ptr<Stmt> blockStatement()
    {
        std::vector<std::shared_ptr<Stmt>> stmts;
        while (!check(TokenType::RIGHT_BRACE) && !isAtEnd())
            stmts.push_back(declaration());

        consume(TokenType::RIGHT_BRACE, "'}' bekleniyordu.");
        return std::make_shared<BlockStmt>(stmts);
    }

    std::shared_ptr<Expr> expression()
    {
        return equality();
    }

    std::shared_ptr<Expr> equality()
    {
        std::shared_ptr<Expr> expr = comparison();

        while (match({ TokenType::EQUAL_EQUAL, TokenType::NOT_EQUAL }))
        {
            Token op = previous();
            std::shared_ptr<Expr> right = comparison();
            expr = std::make_shared<BinaryExpr>(expr, op, right);
        }

        return expr;
    }

    std::shared_ptr<Expr> comparison()
    {
        std::shared_ptr<Expr> expr = term();

        while (match({ TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL }))
        {
            Token op = previous();
            std::shared_ptr<Expr> right = term();
            expr = std::make_shared<BinaryExpr>(expr, op, right);
        }

        return expr;
    }

    std::shared_ptr<Expr> term()
    {
        std::shared_ptr<Expr> expr = factor();

        while (match({ TokenType::PLUS, TokenType::MINUS }))
        {
            Token op = previous();
            std::shared_ptr<Expr> right = factor();
            expr = std::make_shared<BinaryExpr>(expr, op, right);
        }

        return expr;
    }

    std::shared_ptr<Expr> factor()
    {
        std::shared_ptr<Expr> expr = unary();

        while (match({ TokenType::STAR, TokenType::SLASH }))
        {
            Token op = previous();
            std::shared_ptr<Expr> right = unary();
            expr = std::make_shared<BinaryExpr>(expr, op, right);
        }

        return expr;
    }

    std::shared_ptr<Expr> unary()
    {
        if (match({ TokenType::MINUS }))
        {
            Token op = previous();
            std::shared_ptr<Expr> right = unary();
            return std::make_shared<UnaryExpr>(op, right);
        }

        return primary();
    }

    std::shared_ptr<Expr> primary()
    {
        if (match({ TokenType::NUMBER }))
            return std::make_shared<LiteralExpr>(std::stod(previous().lexeme));

        if (match({ TokenType::STRING }))
        {
            std::string raw = previous().lexeme;
            return std::make_shared<LiteralExpr>(raw.substr(1, raw.size() - 2));
        }

        if (match({ TokenType::KW_DOGRU })) return std::make_shared<LiteralExpr>(true);
        if (match({ TokenType::KW_YANLIS })) return std::make_shared<LiteralExpr>(false);
        if (match({ TokenType::IDENTIFIER })) return std::make_shared<VariableExpr>(previous().lexeme);

        if (match({ TokenType::LEFT_PAREN }))
        {
            std::shared_ptr<Expr> expr = expression();
            consume(TokenType::RIGHT_PAREN, "')' bekleniyordu.");
            return expr;
        }

        throw std::runtime_error("Ifade bekleniyordu.");
    }

public:
    Parser(const std::vector<Token>& t) : tokens(t), current(0) {}

    std::vector<std::shared_ptr<Stmt>> parse()
    {
        std::vector<std::shared_ptr<Stmt>> statements;
        while (!isAtEnd())
            statements.push_back(declaration());
        return statements;
    }
};

#endif