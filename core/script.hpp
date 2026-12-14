// Интерпретатор подмножества Lua (целые и логические значения).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Value { int32_t n = 0; bool boolean = false; bool truthy() const { return !boolean || n; } };
struct Node { std::string op, name; Value val; std::vector<Node> kids; };

class Script {
public:
    void load(const std::string &source);   // ошибки: std::runtime_error
    void call(const std::string &fn) { steps = depth = 0; invoke(fn, {}); }
    int32_t get(const std::string &name) const;
    void set(const std::string &name, int32_t value) { globals[name].n = value; }
    uint32_t seed = 1;
    bool beep = false;
private:
    using Scope = std::map<std::string, Value>;
    Scope globals;
    std::map<std::string, Node> functions;
    int steps = 0, depth = 0;
    Value invoke(const std::string &fn, const std::vector<Value> &args);
    Value eval(const Node &node, Scope &local);
    bool exec(const Node &block, Scope &local, Value &result); // true после return
};
