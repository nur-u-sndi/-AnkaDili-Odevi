#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "Parser.h"
#include <unordered_map>
#include <sstream>
#include <stdexcept>
#include <string>

struct RuntimeValue
{
    ValueType type;
    LiteralValue value;
};

class Interpreter
{
private:
    std::unordered_map<std::string, RuntimeValue> env;
    std::ostringstream output;

    [[noreturn]] void error(const std::string& msg) const
    {
        throw std::runtime_error("Calisma zamani hatasi: " + msg);
    }

    bool isNumber(const RuntimeValue& v) const
    {
        return v.type == ValueType::SAYI;
    }

    bool isString(const RuntimeValue& v) const
    {
        return v.type == ValueType::METIN;
    }

    bool isBool(const RuntimeValue& v) const
    {
        return v.type == ValueType::MANTIKSAL;
    }

    std::string toString(const RuntimeValue& v) const
    {
        if (std::holds_alternative<double>(v.value))
        {
            std::ostringstream out;
            out << std::get<double>(v.value);
            return out.str();
        }
        if (std::holds_alternative<std::string>(v.value))
            return std::get<std::string>(v.value);
        return std::get<bool>(v.value) ? "dogru" : "yanlis";
    }

    bool toBool(const RuntimeValue& v) const
    {
        if (!isBool(v))
            error("Kosul mantiksal olmalidir.");
        return std::get<bool>(v.value);
    }

    RuntimeValue evaluate(const std::shared_ptr<Expr>& expr)
    {
        if (auto lit = std::dynamic_pointer_cast<LiteralExpr>(expr))
        {
            if (std::holds_alternative<double>(lit->value)) return { ValueType::SAYI, lit->value };
            if (std::holds_alternative<std::string>(lit->value)) return { ValueType::METIN, lit->value };
            return { ValueType::MANTIKSAL, lit->value };
        }

        if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr))
        {
            auto it = env.find(var->name);
            if (it == env.end()) error("Degisken tanimli degil: " + var->name);
            return it->second;
        }

        if (auto unary = std::dynamic_pointer_cast<UnaryExpr>(expr))
        {
            RuntimeValue right = evaluate(unary->right);
            if (unary->op.type == TokenType::MINUS)
            {
                if (!isNumber(right)) error("Eksi operatoru sadece sayi ile kullanilir.");
                return { ValueType::SAYI, -std::get<double>(right.value) };
            }
        }

        if (auto bin = std::dynamic_pointer_cast<BinaryExpr>(expr))
        {
            RuntimeValue left = evaluate(bin->left);
            RuntimeValue right = evaluate(bin->right);

            switch (bin->op.type)
            {
            case TokenType::PLUS:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::SAYI, std::get<double>(left.value) + std::get<double>(right.value) };
                if (isString(left) || isString(right))
                    return { ValueType::METIN, toString(left) + toString(right) };
                error("'+' uygun tiplerle kullanilmadi.");

            case TokenType::MINUS:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::SAYI, std::get<double>(left.value) - std::get<double>(right.value) };
                error("'-' sadece sayilarla kullanilir.");

            case TokenType::STAR:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::SAYI, std::get<double>(left.value) * std::get<double>(right.value) };
                error("'*' sadece sayilarla kullanilir.");

            case TokenType::SLASH:
                if (isNumber(left) && isNumber(right))
                {
                    double r = std::get<double>(right.value);
                    if (r == 0.0) error("Sifira bolme yapilamaz.");
                    return { ValueType::SAYI, std::get<double>(left.value) / r };
                }
                error("'/' sadece sayilarla kullanilir.");

            case TokenType::GREATER:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::MANTIKSAL, std::get<double>(left.value) > std::get<double>(right.value) };
                error("'>' sadece sayilarla kullanilir.");

            case TokenType::GREATER_EQUAL:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::MANTIKSAL, std::get<double>(left.value) >= std::get<double>(right.value) };
                error("'>=' sadece sayilarla kullanilir.");

            case TokenType::LESS:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::MANTIKSAL, std::get<double>(left.value) < std::get<double>(right.value) };
                error("'<' sadece sayilarla kullanilir.");

            case TokenType::LESS_EQUAL:
                if (isNumber(left) && isNumber(right))
                    return { ValueType::MANTIKSAL, std::get<double>(left.value) <= std::get<double>(right.value) };
                error("'<=' sadece sayilarla kullanilir.");

            case TokenType::EQUAL_EQUAL:
                return { ValueType::MANTIKSAL, toString(left) == toString(right) };

            case TokenType::NOT_EQUAL:
                return { ValueType::MANTIKSAL, toString(left) != toString(right) };

            default:
                error("Bilinmeyen islem.");
            }
        }

        error("Bilinmeyen ifade.");
    }

    void execute(const std::shared_ptr<Stmt>& stmt)
    {
        if (auto varDecl = std::dynamic_pointer_cast<VarDeclStmt>(stmt))
        {
            if (env.find(varDecl->name) != env.end())
                error("Degisken zaten tanimli: " + varDecl->name);

            RuntimeValue value = evaluate(varDecl->initializer);

            if (value.type != varDecl->type)
                error("Degiskene yanlis tip atandi: " + varDecl->name);

            env[varDecl->name] = value;
            return;
        }

        if (auto assign = std::dynamic_pointer_cast<AssignStmt>(stmt))
        {
            auto it = env.find(assign->name);
            if (it == env.end())
                error("Degisken tanimli degil: " + assign->name);

            RuntimeValue newValue = evaluate(assign->value);

            if (it->second.type != newValue.type)
                error("Degisken tipine uygun olmayan atama: " + assign->name);

            it->second = newValue;
            return;
        }

        if (auto printStmt = std::dynamic_pointer_cast<PrintStmt>(stmt))
        {
            RuntimeValue value = evaluate(printStmt->expr);
            output << toString(value) << "\n";
            return;
        }

        if (auto block = std::dynamic_pointer_cast<BlockStmt>(stmt))
        {
            for (size_t i = 0; i < block->statements.size(); i++)
                execute(block->statements[i]);
            return;
        }

        if (auto ifStmt = std::dynamic_pointer_cast<IfStmt>(stmt))
        {
            RuntimeValue cond = evaluate(ifStmt->condition);
            if (toBool(cond)) execute(ifStmt->thenBranch);
            else if (ifStmt->elseBranch) execute(ifStmt->elseBranch);
            return;
        }

        if (auto whileStmt = std::dynamic_pointer_cast<WhileStmt>(stmt))
        {
            while (toBool(evaluate(whileStmt->condition)))
                execute(whileStmt->body);
            return;
        }

        error("Bilinmeyen komut.");
    }

public:
    void interpret(const std::vector<std::shared_ptr<Stmt>>& statements)
    {
        env.clear();
        output.str("");
        output.clear();

        for (size_t i = 0; i < statements.size(); i++)
            execute(statements[i]);
    }

    std::string getOutput() const
    {
        return output.str();
    }
};

#endif