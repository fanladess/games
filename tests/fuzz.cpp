// libFuzzer: произвольный скрипт даёт только исключение, но не падение.
#include <stdexcept>
#include "../core/script.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    Script s;
    try {
        s.load(std::string(reinterpret_cast<const char *>(data), size));
        s.call("f");
    } catch (const std::runtime_error &) {}
    return 0;
}
