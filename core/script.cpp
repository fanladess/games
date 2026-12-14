#include "script.hpp"
#include <cctype>
#include <stdexcept>

namespace {
[[noreturn]] void fail(const std::string &m) { throw std::runtime_error(m); }
bool isName(const std::string &t) { return !t.empty() && (std::isalpha((unsigned char)t[0]) || t[0] == '_'); }

std::vector<std::string> lex(const std::string &s) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        size_t j = i + 1;
        if (std::isspace(c)) { i = j; continue; }
        if (s.compare(i, 2, "--") == 0) { while (i < s.size() && s[i] != '\n') i++; continue; }
        if (std::isalnum(c) || c == '_')
            while (j < s.size() && (std::isalnum((unsigned char)s[j]) || s[j] == '_')) j++;
        else for (const char *two : {"==", "~=", "<=", ">=", "//"})
            if (s.compare(i, 2, two) == 0) j = i + 2;
        out.push_back(s.substr(i, j - i));
        if (out.size() > 4000) fail("script too large"); // ограничивает и глубину дерева
        i = j;
    }
    return out;
}

// Рекурсивный спуск: текст -> синтаксическое дерево.
struct Parser {
    std::vector<std::string> t;
    size_t pos = 0;
    int depth = 0;
    std::string peek() const { return pos < t.size() ? t[pos] : ""; }
    std::string take() { if (pos >= t.size()) fail("unexpected end"); return t[pos++]; }
    bool accept(const char *s) { if (peek() != s) return false; pos++; return true; }
    void expect(const char *s) { if (!accept(s)) fail(std::string("expected ") + s); }
    std::string name() { std::string n = take(); if (!isName(n)) fail("name expected: " + n); return n; }

    Node block() {
        if (++depth > 100) fail("nesting too deep");
        Node b{"block", "", {}, {}};
        while (pos < t.size() && peek() != "end" && peek() != "else" && peek() != "elseif")
            b.kids.push_back(statement());
        depth--;
        return b;
    }
    Node ifTail() {
        Node n{"if", "", {}, {expr()}};
        expect("then");
        n.kids.push_back(block());
        if (accept("elseif")) n.kids.push_back(Node{"block", "", {}, {ifTail()}});
        else { if (accept("else")) n.kids.push_back(block()); expect("end"); }
        return n;
    }
    Node statement() {
        if (accept("if")) return ifTail();
        if (accept("while")) {
            Node n{"while", "", {}, {expr()}};
            expect("do"); n.kids.push_back(block()); expect("end");
            return n;
        }
        if (accept("return")) {
            Node n{"return", "", {}, {}};
            if (peek() != "end" && peek() != "else" && peek() != "elseif") n.kids.push_back(expr());
            return n;
        }
        bool local = accept("local");
        std::string id = name();
        if (!local && peek() == "(") return call(id);
        expect("=");
        return Node{local ? "local" : "set", id, {}, {expr()}};
    }
    Node call(const std::string &id) {
        Node n{"call", id, {}, {}};
        expect("(");
        if (!accept(")")) {
            do n.kids.push_back(expr()); while (accept(","));
            expect(")");
        }
        return n;
    }
    Node expr(int level = 0) {
        static const std::vector<std::vector<std::string>> ops = {
            {"or"}, {"and"}, {"==", "~=", "<", ">", "<=", ">="}, {"+", "-"}, {"*", "//", "%"}};
        if (level == (int)ops.size()) return unary();
        Node left = expr(level + 1);
        for (bool more = true; more;) {
            more = false;
            for (const auto &o : ops[level])
                if (peek() == o) { pos++; left = Node{o, "", {}, {left, expr(level + 1)}}; more = true; break; }
        }
        return left;
    }
    Node unary() {
        if (++depth > 100) fail("nesting too deep");
        std::string s = take();
        Node n;
        if (s == "not") n = Node{"not", "", {}, {unary()}};
        else if (s == "-") n = Node{"neg", "", {}, {unary()}};
        else if (s == "(") { n = expr(); expect(")"); }
        else if (s == "true" || s == "false") n = Node{"lit", "", {s == "true", true}, {}};
        else if (std::isdigit((unsigned char)s[0])) {
            if (s.size() > 9 || s.find_first_not_of("0123456789") != std::string::npos) fail("bad number");
            n = Node{"lit", "", {std::stoi(s), false}, {}};
        } else if (isName(s)) n = peek() == "(" ? call(s) : Node{"var", s, {}, {}};
        else fail("unexpected " + s);
        depth--;
        return n;
    }
};
int32_t number(Value v) { if (v.boolean) fail("number expected"); return v.n; }
}

void Script::load(const std::string &source) {
    globals.clear(); functions.clear(); steps = depth = 0;
    Parser p{lex(source)};
    Scope top;
    while (p.pos < p.t.size()) {
        if (p.accept("function")) {
            std::string id = p.name();
            Node f{"function", id, {}, {}};
            p.expect("(");
            if (!p.accept(")")) {
                do f.kids.push_back(Node{"param", p.name(), {}, {}}); while (p.accept(","));
                p.expect(")");
            }
            f.kids.push_back(p.block());
            p.expect("end");
            functions[id] = f;
        } else {
            Node block{"block", "", {}, {p.statement()}};
            Value ignored;
            exec(block, top, ignored);
        }
    }
}
int32_t Script::get(const std::string &name) const {
    auto it = globals.find(name);
    return it == globals.end() ? 0 : it->second.n;
}
Value Script::invoke(const std::string &fn, const std::vector<Value> &a) {
    if (fn == "beep") { beep = true; return {}; }
    if (fn == "rnd") { // xorshift32, одинаков на всех платформах
        int32_t max = a.size() == 1 ? number(a[0]) : 0;
        if (max <= 0) fail("rnd(n): n > 0");
        uint32_t x = seed ? seed : 1;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        seed = x;
        return {(int32_t)(x % (uint32_t)max), false};
    }
    auto f = functions.find(fn);
    if (f == functions.end()) fail("unknown function " + fn);
    const std::vector<Node> &k = f->second.kids;
    if (a.size() != k.size() - 1) fail("wrong argument count: " + fn);
    if (++depth > 32) fail("recursion too deep");
    Scope local;
    for (size_t i = 0; i < a.size(); i++) local[k[i].name] = a[i];
    Value result;
    exec(k.back(), local, result);
    depth--;
    return result;
}
bool Script::exec(const Node &block, Scope &local, Value &result) {
    for (const Node &s : block.kids) {
        if (++steps > 100000) fail("step limit");
        if (s.op == "set" || s.op == "local") {
            Value v = eval(s.kids[0], local);
            if (s.op == "local" || local.count(s.name)) local[s.name] = v;
            else globals[s.name] = v;
        } else if (s.op == "if") {
            if (eval(s.kids[0], local).truthy()) { if (exec(s.kids[1], local, result)) return true; }
            else if (s.kids.size() > 2 && exec(s.kids[2], local, result)) return true;
        } else if (s.op == "while") {
            while (eval(s.kids[0], local).truthy()) {
                if (++steps > 100000) fail("step limit");
                if (exec(s.kids[1], local, result)) return true;
            }
        } else if (s.op == "return") {
            if (!s.kids.empty()) result = eval(s.kids[0], local);
            return true;
        } else eval(s, local); // вызов функции
    }
    return false;
}
Value Script::eval(const Node &e, Scope &local) {
    if (++steps > 100000) fail("step limit");
    const std::string &op = e.op;
    if (op == "lit") return e.val;
    if (op == "var") {
        auto l = local.find(e.name);
        if (l != local.end()) return l->second;
        auto g = globals.find(e.name);
        if (g == globals.end()) fail("unknown variable " + e.name);
        return g->second;
    }
    if (op == "call") {
        std::vector<Value> args;
        for (const Node &k : e.kids) args.push_back(eval(k, local));
        return invoke(e.name, args);
    }
    Value a = eval(e.kids[0], local);
    if (op == "not") return {!a.truthy(), true};
    if (op == "neg") return {(int32_t)(0u - (uint32_t)number(a)), false};
    if (op == "and") return a.truthy() ? eval(e.kids[1], local) : a;
    if (op == "or") return a.truthy() ? a : eval(e.kids[1], local);
    Value b = eval(e.kids[1], local);
    if (op == "==" || op == "~=")
        return {(a.n == b.n && a.boolean == b.boolean) == (op == "=="), true};
    int64_t x = number(a), y = number(b), r = 0;
    if (op == "<") return {x < y, true};
    if (op == ">") return {x > y, true};
    if (op == "<=") return {x <= y, true};
    if (op == ">=") return {x >= y, true};
    if (op == "+") r = x + y;
    else if (op == "-") r = x - y;
    else if (op == "*") r = x * y;
    else { // деление и остаток с округлением вниз, как в Lua
        if (!y) fail("division by zero");
        int64_t q = x / y - ((x % y != 0 && (x < 0) != (y < 0)) ? 1 : 0);
        r = op == "//" ? q : x - q * y;
    }
    return {(int32_t)(uint32_t)r, false};
}
