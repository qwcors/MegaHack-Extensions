#include "MegaHackExtensions.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <memory>
#include <mutex>
#include <sstream>
#include <unordered_map>

namespace nx {
    namespace {

        constexpr const char* SYM_ARE_CHEATS_ENABLED = "?areCheatsEnabled@cheat_status@hacks@mega@@YA_NXZ";
        constexpr const char* SYM_HAS_CHEATED_IN_ATTEMPT = "?hasCheatedInAttempt@cheat_status@hacks@mega@@YA_NXZ";
        constexpr const char* SYM_DISABLE_ALL_CHEATS = "?disableAllCheats@cheat_status@hacks@mega@@YAXXZ";

        constexpr const char* SYM_IS_HACK_ENABLED = "?isHackEnabled@extensions@hackpro@@YA_NAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z";
        constexpr const char* SYM_SET_HACK_ENABLED = "?setHackEnabled@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z";

        constexpr const char* SYM_TAG_FOR = "?tagFor@extensions@hackpro@@YA?AV?$optional@VTag@hackpro@@@std@@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@4@@Z";
        constexpr const char* SYM_KEY_FOR = "?keyFor@extensions@hackpro@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@VTag@2@@Z";
        constexpr const char* SYM_ADD_DEFINITION = "?addDefinition@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z";
        constexpr const char* SYM_DEFINE = "?define@hackpro@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBV23@@Z";

        constexpr const char* SYM_GET_CFG_BOOL = "??$getConfigVar@_N@extensions@hackpro@@YA_NAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z";
        constexpr const char* SYM_GET_CFG_INT = "??$getConfigVar@_J@extensions@hackpro@@YA_JAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z";
        constexpr const char* SYM_GET_CFG_DOUBLE = "??$getConfigVar@N@extensions@hackpro@@YANAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z";
        constexpr const char* SYM_GET_CFG_STRING = "??$getConfigVar@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@extensions@hackpro@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBV23@@Z";
        constexpr const char* SYM_GET_CFG_BYTES = "??$getConfigVar@V?$vector@IV?$allocator@I@std@@@std@@@extensions@hackpro@@YA?AV?$vector@IV?$allocator@I@std@@@std@@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@3@@Z";

        constexpr const char* SYM_SET_CFG_BOOL = "??$setConfigVar@_N@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEB_N@Z";
        constexpr const char* SYM_SET_CFG_INT = "??$setConfigVar@_J@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEB_J@Z";
        constexpr const char* SYM_SET_CFG_DOUBLE = "??$setConfigVar@N@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBN@Z";
        constexpr const char* SYM_SET_CFG_STRING = "??$setConfigVar@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z";
        constexpr const char* SYM_SET_CFG_BYTES = "??$setConfigVar@V?$vector@IV?$allocator@I@std@@@std@@@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBV?$vector@IV?$allocator@I@std@@@3@@Z";

        constexpr const char* SYM_REG_ACTION = "?registerActionListener@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@@Z@4@@Z";
        constexpr const char* SYM_REG_HACK = "?registerHackListener@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEB_N@Z@4@@Z";
        constexpr const char* SYM_REG_BOOL = "??$registerListener@_N@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEB_N@Z@3@@Z";
        constexpr const char* SYM_REG_INT = "??$registerListener@_J@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEB_J@Z@3@@Z";
        constexpr const char* SYM_REG_DOUBLE = "??$registerListener@N@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEBN@Z@3@@Z";
        constexpr const char* SYM_REG_STRING = "??$registerListener@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z@3@@Z";
        constexpr const char* SYM_REG_BYTES = "??$registerListener@V?$vector@IV?$allocator@I@std@@@std@@@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXVTag@hackpro@@AEBV?$vector@IV?$allocator@I@std@@@std@@@Z@3@@Z";

        constexpr const char* SYM_REGISTER_TAB = "?registerTab@extensions@hackpro@@YA_NV?$span@$$CBE$0?0@std@@PEAVDelegate@12@@Z";
        constexpr const char* SYM_SHOW_ERROR = "?showError@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z";
        constexpr const char* SYM_SHOW_MESSAGE = "?showMessage@extensions@hackpro@@YAXW4MessageType@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$function@$$A6AXXZ@5@@Z";
        constexpr const char* SYM_SHOW_NUMBER_INPUT = "?showNumberInput@extensions@hackpro@@YAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBUNumberInput@2@V?$function@$$A6AXN@Z@4@@Z";

        struct Api {
            HMODULE module = nullptr;

            bool (*areCheatsEnabled)() = nullptr;
            bool (*hasCheatedInAttempt)() = nullptr;
            void (*disableAllCheats)() = nullptr;

            bool (*isHackEnabled)(const std::string&) = nullptr;
            void (*setHackEnabled)(const std::string&, bool) = nullptr;

            std::optional<Tag> (*tagFor)(const std::string&) = nullptr;
            std::string (*keyFor)(Tag) = nullptr;
            void (*addDefinition)(const std::string&, const std::string&) = nullptr;
            std::string (*define)(const std::string&) = nullptr;

            bool (*getCfgBool)(const std::string&) = nullptr;
            int64_t (*getCfgInt)(const std::string&) = nullptr;
            double (*getCfgDouble)(const std::string&) = nullptr;
            std::string (*getCfgString)(const std::string&) = nullptr;
            Bytes (*getCfgBytes)(const std::string&) = nullptr;

            void (*setCfgBool)(const std::string&, const bool&) = nullptr;
            void (*setCfgInt)(const std::string&, const int64_t&) = nullptr;
            void (*setCfgDouble)(const std::string&, const double&) = nullptr;
            void (*setCfgString)(const std::string&, const std::string&) = nullptr;
            void (*setCfgBytes)(const std::string&, const Bytes&) = nullptr;

            void (*regAction)(const std::string&, ActionCallback) = nullptr;
            void (*regHack)(const std::string&, BoolCallback) = nullptr;
            void (*regBool)(const std::string&, BoolCallback) = nullptr;
            void (*regInt)(const std::string&, IntCallback) = nullptr;
            void (*regDouble)(const std::string&, DoubleCallback) = nullptr;
            void (*regString)(const std::string&, StringCallback) = nullptr;
            void (*regBytes)(const std::string&, BytesCallback) = nullptr;

            bool (*registerTab)(std::span<const uint8_t>, Delegate*) = nullptr;
            void (*showError)(const std::string&) = nullptr;
            void (*showMessage)(MessageType, const std::string&, std::function<void()>) = nullptr;
            void (*showNumberInput)(const std::string&, const NumberInput&, std::function<void(double)>) = nullptr;
        };

        Api g_api{};
        std::mutex g_mutex;

        template <typename Fn>
        void loadSymbol(HMODULE mod, const char* name, Fn& out) {
            void* addr = reinterpret_cast<void*>(GetProcAddress(mod, name));
            out = reinterpret_cast<Fn>(addr);
        }

        Api& ensureApi() {
            std::lock_guard<std::mutex> lock(g_mutex);
            HMODULE mod = GetModuleHandleW(L"absolllute.megahack.dll");
            if (!mod) {
                g_api = {};
                return g_api;
            }
            if (g_api.module == mod) {
                return g_api;
            }
            g_api = {};
            g_api.module = mod;

            loadSymbol(mod, SYM_ARE_CHEATS_ENABLED, g_api.areCheatsEnabled);
            loadSymbol(mod, SYM_HAS_CHEATED_IN_ATTEMPT, g_api.hasCheatedInAttempt);
            loadSymbol(mod, SYM_DISABLE_ALL_CHEATS, g_api.disableAllCheats);

            loadSymbol(mod, SYM_IS_HACK_ENABLED, g_api.isHackEnabled);
            loadSymbol(mod, SYM_SET_HACK_ENABLED, g_api.setHackEnabled);

            loadSymbol(mod, SYM_TAG_FOR, g_api.tagFor);
            loadSymbol(mod, SYM_KEY_FOR, g_api.keyFor);
            loadSymbol(mod, SYM_ADD_DEFINITION, g_api.addDefinition);
            loadSymbol(mod, SYM_DEFINE, g_api.define);

            loadSymbol(mod, SYM_GET_CFG_BOOL, g_api.getCfgBool);
            loadSymbol(mod, SYM_GET_CFG_INT, g_api.getCfgInt);
            loadSymbol(mod, SYM_GET_CFG_DOUBLE, g_api.getCfgDouble);
            loadSymbol(mod, SYM_GET_CFG_STRING, g_api.getCfgString);
            loadSymbol(mod, SYM_GET_CFG_BYTES, g_api.getCfgBytes);

            loadSymbol(mod, SYM_SET_CFG_BOOL, g_api.setCfgBool);
            loadSymbol(mod, SYM_SET_CFG_INT, g_api.setCfgInt);
            loadSymbol(mod, SYM_SET_CFG_DOUBLE, g_api.setCfgDouble);
            loadSymbol(mod, SYM_SET_CFG_STRING, g_api.setCfgString);
            loadSymbol(mod, SYM_SET_CFG_BYTES, g_api.setCfgBytes);

            loadSymbol(mod, SYM_REG_ACTION, g_api.regAction);
            loadSymbol(mod, SYM_REG_HACK, g_api.regHack);
            loadSymbol(mod, SYM_REG_BOOL, g_api.regBool);
            loadSymbol(mod, SYM_REG_INT, g_api.regInt);
            loadSymbol(mod, SYM_REG_DOUBLE, g_api.regDouble);
            loadSymbol(mod, SYM_REG_STRING, g_api.regString);
            loadSymbol(mod, SYM_REG_BYTES, g_api.regBytes);

            loadSymbol(mod, SYM_REGISTER_TAB, g_api.registerTab);
            loadSymbol(mod, SYM_SHOW_ERROR, g_api.showError);
            loadSymbol(mod, SYM_SHOW_MESSAGE, g_api.showMessage);
            loadSymbol(mod, SYM_SHOW_NUMBER_INPUT, g_api.showNumberInput);
            return g_api;
        }

        using RawDelegateFn = void (*)(void*);

        struct SafeDelegateVTable {
            RawDelegateFn slots[32];
        };

        struct SafeDelegate {
            const SafeDelegateVTable* vtable;
            std::function<void()> onLoaded;
        };

        void safeDelegateOnLoaded(void* self) {
            auto* d = static_cast<SafeDelegate*>(self);
            if (d && d->onLoaded) {
                d->onLoaded();
            }
        }

        void safeDelegateNoop(void*) {}

        const SafeDelegateVTable& getSafeDelegateVTable() {
            static const SafeDelegateVTable vt = [] {
                SafeDelegateVTable t{};
                t.slots[0] = &safeDelegateOnLoaded;
                for (std::size_t i = 1; i < 32; ++i) {
                    t.slots[i] = &safeDelegateNoop;
                }
                return t;
            }();
            return vt;
        }

        std::unordered_map<std::string, std::unique_ptr<SafeDelegate>> g_tabDelegates;
        std::unordered_map<std::string, bool> g_savedBools;
        std::unordered_map<std::string, double> g_savedDoubles;
        bool g_configLoaded = false;

        constexpr const char* kConfigFile = "hackpro.json";

        void loadSavedConfig() {
            if (g_configLoaded) return;
            g_configLoaded = true;
            std::ifstream f(kConfigFile);
            if (!f.is_open()) return;
            std::string line;
            while (std::getline(f, line)) {
                const auto q1 = line.find('\"');
                if (q1 == std::string::npos) continue;
                const auto q2 = line.find('\"', q1 + 1);
                if (q2 == std::string::npos) continue;
                const auto colon = line.find(':', q2 + 1);
                if (colon == std::string::npos) continue;
                std::string key = line.substr(q1 + 1, q2 - q1 - 1);
                std::string val = line.substr(colon + 1);
                val.erase(std::remove_if(val.begin(), val.end(), [](unsigned char c) {
                    return std::isspace(c) || c == ',' || c == '}';
                }), val.end());
                if (val == "true") {
                    g_savedBools[key] = true;
                } else if (val == "false") {
                    g_savedBools[key] = false;
                } else if (!val.empty()) {
                    try {
                        g_savedDoubles[key] = std::stod(val);
                    } catch (...) {
                    }
                }
            }
        }

        void saveConfigFile() {
            std::ofstream f(kConfigFile, std::ios::trunc);
            if (!f.is_open()) return;
            f << "{\n";
            bool first = true;
            for (const auto& [k, v] : g_savedBools) {
                if (!first) f << ",\n";
                first = false;
                f << "  \"" << k << "\": " << (v ? "true" : "false");
            }
            for (const auto& [k, v] : g_savedDoubles) {
                if (!first) f << ",\n";
                first = false;
                f << "  \"" << k << "\": " << std::setprecision(10) << v;
            }
            f << "\n}\n";
        }

        std::string jsonEscape(std::string_view s) {
            std::string out;
            out.reserve(s.size() + 8);
            for (unsigned char c : s) {
                switch (c) {
                    case '\"': out += "\\\""; break;
                    case '\\': out += "\\\\"; break;
                    case '\b': out += "\\b"; break;
                    case '\f': out += "\\f"; break;
                    case '\n': out += "\\n"; break;
                    case '\r': out += "\\r"; break;
                    case '\t': out += "\\t"; break;
                    default:
                        if (c < 0x20) {
                            std::ostringstream oss;
                            oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                            out += oss.str();
                        } else {
                            out.push_back(static_cast<char>(c));
                        }
                        break;
                }
            }
            return out;
        }

        std::string formatDouble(double v) {
            if (!std::isfinite(v)) return "0.0";
            std::ostringstream oss;
            oss << std::setprecision(10) << v;
            std::string s = oss.str();
            if (s.find('.') == std::string::npos && s.find('e') == std::string::npos && s.find('E') == std::string::npos) {
                s += ".0";
            }
            return s;
        }

        const char* kindToJsonType(TabBuilder::SubElement::Kind kind) {
            switch (kind) {
                case TabBuilder::SubElement::Kind::Label:    return "label";
                case TabBuilder::SubElement::Kind::Button:   return "button";
                case TabBuilder::SubElement::Kind::Checkbox: return "checkbox";
                case TabBuilder::SubElement::Kind::Spinner:  return "spinner";
                case TabBuilder::SubElement::Kind::Hack:     return "hack";
            }
            return "checkbox";
        }

        std::string serializeSubElement(const TabBuilder::SubElement& el) {
            std::ostringstream oss;
            oss << "{\"type\":\"" << kindToJsonType(el.kind) << "\",\"id\":\"" << jsonEscape(el.id) << "\"";
            if (el.kind == TabBuilder::SubElement::Kind::Spinner) {
                oss << ",\"decimal\":" << (el.spinner.decimal ? "true" : "false")
                    << ",\"min\":" << formatDouble(el.spinner.min)
                    << ",\"max\":" << formatDouble(el.spinner.max)
                    << ",\"step\":" << formatDouble(el.spinner.step);
            }
            oss << "}";
            return oss.str();
        }

        std::vector<std::string> buildKeyPaths(
            const std::string& tabId,
            const std::string& elemId,
            const std::vector<std::string>& parents = {}
        ) {
            std::vector<std::string> keys;
            keys.reserve(parents.empty() ? 2 : 4);
            keys.push_back(elemId);
            keys.push_back(tabId + "/" + elemId);
            if (!parents.empty()) {
                std::string nested;
                for (const auto& p : parents) {
                    if (!nested.empty()) nested.push_back('/');
                    nested += p;
                }
                nested.push_back('/');
                nested += elemId;
                keys.push_back(nested);
                keys.push_back(tabId + "/" + nested);
            }
            return keys;
        }

        void addDefOnce(
            std::unordered_map<std::string, bool>& seen,
            const std::string& key,
            const std::string& value
        ) {
            if (seen.emplace(key, true).second) {
                ext::addDefinition(key, value);
            }
        }

        void addLabelDefs(
            std::unordered_map<std::string, bool>& seen,
            const std::string& tabId,
            const std::string& elemId,
            const std::string& title,
            const std::vector<std::string>& parents = {}
        ) {
            for (const auto& k : buildKeyPaths(tabId, elemId, parents)) {
                addDefOnce(seen, k, title);
            }
        }

        void addDescDefs(
            std::unordered_map<std::string, bool>& seen,
            const std::string& tabId,
            const std::string& elemId,
            const std::string& description,
            const std::vector<std::string>& parents = {}
        ) {
            if (description.empty()) return;
            for (const auto& k : buildKeyPaths(tabId, elemId, parents)) {
                addDefOnce(seen, k + "/desc", description);
                addDefOnce(seen, k + "_DESC", description);
            }
        }

        void initSubConfig(
            const std::string& tabId,
            const TabBuilder::SubElement& el,
            const std::vector<std::string>& parents = {}
        ) {
            const auto keys = buildKeyPaths(tabId, el.id, parents);
            if (el.kind == TabBuilder::SubElement::Kind::Checkbox || el.kind == TabBuilder::SubElement::Kind::Hack) {
                bool val = el.defaultBool;
                {
                    std::lock_guard<std::mutex> lock(g_mutex);
                    loadSavedConfig();
                    auto it = g_savedBools.find(el.id);
                    if (it != g_savedBools.end()) {
                        val = it->second;
                    }
                }
                for (const auto& k : keys) {
                    if (ext::tagFor(k).has_value()) {
                        ext::setConfigBool(k, val);
                    }
                }
            } else if (el.kind == TabBuilder::SubElement::Kind::Spinner) {
                double val = el.spinner.defaultValue;
                {
                    std::lock_guard<std::mutex> lock(g_mutex);
                    loadSavedConfig();
                    auto it = g_savedDoubles.find(el.id);
                    if (it != g_savedDoubles.end()) {
                        val = it->second;
                    }
                }
                for (const auto& k : keys) {
                    if (ext::tagFor(k).has_value()) {
                        ext::setConfigDouble(k, val);
                    }
                }
            }
        }

        void bindSubListener(
            const std::string& tabId,
            const TabBuilder::SubElement& el,
            const std::vector<std::string>& parents = {}
        ) {
            const auto keys = buildKeyPaths(tabId, el.id, parents);
            switch (el.kind) {
                case TabBuilder::SubElement::Kind::Button:
                    if (el.onClick) {
                        for (const auto& k : keys) {
                            auto cb = el.onClick;
                            ext::registerActionListener(k, [cb](Tag) { cb(); });
                        }
                    }
                    break;
                case TabBuilder::SubElement::Kind::Checkbox:
                    for (const auto& k : keys) {
                        auto cb = el.onBoolChange;
                        std::string id = el.id;
                        ext::registerBoolListener(k, [cb, id](Tag, const bool& v) {
                            {
                                std::lock_guard<std::mutex> lock(g_mutex);
                                loadSavedConfig();
                                g_savedBools[id] = v;
                                saveConfigFile();
                            }
                            if (cb) cb(v);
                        });
                    }
                    break;
                case TabBuilder::SubElement::Kind::Hack:
                    for (const auto& k : keys) {
                        auto cb = el.onBoolChange;
                        std::string id = el.id;
                        ext::registerHackListener(k, [cb, id](Tag, const bool& v) {
                            {
                                std::lock_guard<std::mutex> lock(g_mutex);
                                loadSavedConfig();
                                g_savedBools[id] = v;
                                saveConfigFile();
                            }
                            if (cb) cb(v);
                        });
                    }
                    break;
                case TabBuilder::SubElement::Kind::Spinner:
                    for (const auto& k : keys) {
                        auto cb = el.onDoubleChange;
                        std::string id = el.id;
                        ext::registerDoubleListener(k, [cb, id](Tag, const double& v) {
                            {
                                std::lock_guard<std::mutex> lock(g_mutex);
                                loadSavedConfig();
                                g_savedDoubles[id] = v;
                                saveConfigFile();
                            }
                            if (cb) cb(v);
                        });
                    }
                    break;
                case TabBuilder::SubElement::Kind::Label:
                    break;
            }
        }

        template <typename Fn>
        void forEachSubElement(const std::vector<TabBuilder::Element>& elements, Fn&& fn) {
            for (const auto& el : elements) {
                if (!el.dropdown.empty() && el.main.kind != TabBuilder::SubElement::Kind::Label) {
                    const std::string optId = el.main.id + "_OPT";
                    const std::string ddId = el.main.id + "_DD";
                    fn(el.main, std::vector<std::string>{optId});
                    for (const auto& sub : el.dropdown) {
                        fn(sub, std::vector<std::string>{optId, ddId});
                        fn(sub, std::vector<std::string>{ddId});
                    }
                } else {
                    fn(el.main, std::vector<std::string>{});
                }
            }
        }

    }

    namespace ext {

        bool isLoaded() {
            return GetModuleHandleW(L"absolllute.megahack.dll") != nullptr;
        }

        bool init() {
            return ensureApi().module != nullptr;
        }

        std::string normalizeId(std::string_view raw) {
            std::string out;
            out.reserve(raw.size());
            bool prevUnderscore = false;
            for (unsigned char c : raw) {
                if (std::isalnum(c)) {
                    out.push_back(static_cast<char>(std::toupper(c)));
                    prevUnderscore = false;
                } else if (!prevUnderscore && !out.empty()) {
                    out.push_back('_');
                    prevUnderscore = true;
                }
            }
            while (!out.empty() && out.back() == '_') {
                out.pop_back();
            }
            return out.empty() ? std::string("ITEM") : out;
        }

        bool areCheatsEnabled() {
            auto& api = ensureApi();
            return api.areCheatsEnabled ? api.areCheatsEnabled() : false;
        }

        bool hasCheatedInAttempt() {
            auto& api = ensureApi();
            return api.hasCheatedInAttempt ? api.hasCheatedInAttempt() : false;
        }

        void disableAllCheats() {
            auto& api = ensureApi();
            if (api.disableAllCheats) api.disableAllCheats();
        }

        bool isHackEnabled(const std::string& id) {
            auto& api = ensureApi();
            return api.isHackEnabled ? api.isHackEnabled(id) : false;
        }

        void setHackEnabled(const std::string& id, bool enabled) {
            auto& api = ensureApi();
            if (api.setHackEnabled) api.setHackEnabled(id, enabled);
        }

        std::optional<Tag> tagFor(const std::string& key) {
            auto& api = ensureApi();
            return api.tagFor ? api.tagFor(key) : std::nullopt;
        }

        std::string keyFor(Tag tag) {
            auto& api = ensureApi();
            return api.keyFor ? api.keyFor(tag) : std::string();
        }

        void addDefinition(const std::string& key, const std::string& value) {
            auto& api = ensureApi();
            if (api.addDefinition) api.addDefinition(key, value);
        }

        std::string define(const std::string& key) {
            auto& api = ensureApi();
            return api.define ? api.define(key) : key;
        }

        bool getConfigBool(const std::string& key) {
            auto& api = ensureApi();
            return api.getCfgBool ? api.getCfgBool(key) : false;
        }

        int64_t getConfigInt(const std::string& key) {
            auto& api = ensureApi();
            return api.getCfgInt ? api.getCfgInt(key) : 0;
        }

        double getConfigDouble(const std::string& key) {
            auto& api = ensureApi();
            return api.getCfgDouble ? api.getCfgDouble(key) : 0.0;
        }

        std::string getConfigString(const std::string& key) {
            auto& api = ensureApi();
            return api.getCfgString ? api.getCfgString(key) : std::string();
        }

        Bytes getConfigBytes(const std::string& key) {
            auto& api = ensureApi();
            return api.getCfgBytes ? api.getCfgBytes(key) : Bytes{};
        }

        void setConfigBool(const std::string& key, bool value) {
            auto& api = ensureApi();
            if (api.setCfgBool) api.setCfgBool(key, value);
        }

        void setConfigInt(const std::string& key, int64_t value) {
            auto& api = ensureApi();
            if (api.setCfgInt) api.setCfgInt(key, value);
        }

        void setConfigDouble(const std::string& key, double value) {
            auto& api = ensureApi();
            if (api.setCfgDouble) api.setCfgDouble(key, value);
        }

        void setConfigString(const std::string& key, const std::string& value) {
            auto& api = ensureApi();
            if (api.setCfgString) api.setCfgString(key, value);
        }

        void setConfigBytes(const std::string& key, const Bytes& value) {
            auto& api = ensureApi();
            if (api.setCfgBytes) api.setCfgBytes(key, value);
        }

        void registerActionListener(const std::string& key, ActionCallback cb) {
            auto& api = ensureApi();
            if (api.regAction && cb) api.regAction(key, std::move(cb));
        }

        void registerHackListener(const std::string& key, BoolCallback cb) {
            auto& api = ensureApi();
            if (api.regHack && cb) api.regHack(key, std::move(cb));
        }

        void registerBoolListener(const std::string& key, BoolCallback cb) {
            auto& api = ensureApi();
            if (api.regBool && cb) api.regBool(key, std::move(cb));
        }

        void registerIntListener(const std::string& key, IntCallback cb) {
            auto& api = ensureApi();
            if (api.regInt && cb) api.regInt(key, std::move(cb));
        }

        void registerDoubleListener(const std::string& key, DoubleCallback cb) {
            auto& api = ensureApi();
            if (api.regDouble && cb) api.regDouble(key, std::move(cb));
        }

        void registerStringListener(const std::string& key, StringCallback cb) {
            auto& api = ensureApi();
            if (api.regString && cb) api.regString(key, std::move(cb));
        }

        void registerBytesListener(const std::string& key, BytesCallback cb) {
            auto& api = ensureApi();
            if (api.regBytes && cb) api.regBytes(key, std::move(cb));
        }

        bool registerRawTab(std::span<const uint8_t> utf8Json, Delegate* delegate) {
            auto& api = ensureApi();
            if (!api.registerTab || !delegate) return false;
            return api.registerTab(utf8Json, delegate);
        }

        void showError(const std::string& message) {
            auto& api = ensureApi();
            if (api.showError) api.showError(message);
        }

        void showMessage(MessageType type, const std::string& message, std::function<void()> onClose) {
            auto& api = ensureApi();
            if (api.showMessage) {
                api.showMessage(type, message, onClose ? std::move(onClose) : std::function<void()>([]() {}));
            }
        }

        void showNumberInput(const std::string& title, const NumberInput& input, std::function<void(double)> onSubmit) {
            auto& api = ensureApi();
            if (api.showNumberInput && onSubmit) api.showNumberInput(title, input, std::move(onSubmit));
        }

    }

    TabBuilder::TabBuilder(std::string id, std::string title)
        : m_id(ext::normalizeId(id)), m_title(std::move(title)) {}

    TabBuilder& TabBuilder::addLabel(std::string id, std::string title) {
        Element el;
        el.main.kind = SubElement::Kind::Label;
        el.main.id = ext::normalizeId(id);
        el.main.title = std::move(title);
        m_elements.push_back(std::move(el));
        return *this;
    }

    TabBuilder& TabBuilder::addButton(std::string id, std::string title, std::function<void()> onClick) {
        Element el;
        el.main.kind = SubElement::Kind::Button;
        el.main.id = ext::normalizeId(id);
        el.main.title = std::move(title);
        el.main.onClick = std::move(onClick);
        m_elements.push_back(std::move(el));
        return *this;
    }

    TabBuilder& TabBuilder::addCheckbox(
        std::string id,
        std::string title,
        bool defaultValue,
        std::function<void(bool)> onChange
    ) {
        Element el;
        el.main.kind = SubElement::Kind::Checkbox;
        el.main.id = ext::normalizeId(id);
        el.main.title = std::move(title);
        el.main.defaultBool = defaultValue;
        el.main.onBoolChange = std::move(onChange);
        m_elements.push_back(std::move(el));
        return *this;
    }

    TabBuilder& TabBuilder::addSpinner(
        std::string id,
        std::string title,
        SpinnerConfig cfg,
        std::function<void(double)> onChange
    ) {
        Element el;
        el.main.kind = SubElement::Kind::Spinner;
        el.main.id = ext::normalizeId(id);
        el.main.title = std::move(title);
        el.main.spinner = cfg;
        el.main.onDoubleChange = std::move(onChange);
        m_elements.push_back(std::move(el));
        return *this;
    }

    TabBuilder& TabBuilder::addHack(
        std::string id,
        std::string title,
        bool defaultValue,
        std::function<void(bool)> onChange
    ) {
        Element el;
        el.main.kind = SubElement::Kind::Hack;
        el.main.id = ext::normalizeId(id);
        el.main.title = std::move(title);
        el.main.defaultBool = defaultValue;
        el.main.onBoolChange = std::move(onChange);
        m_elements.push_back(std::move(el));
        return *this;
    }

    TabBuilder& TabBuilder::addDropdownLabel(std::string id, std::string title) {
        if (m_elements.empty()) return *this;
        SubElement sub;
        sub.kind = SubElement::Kind::Label;
        sub.id = ext::normalizeId(id);
        sub.title = std::move(title);
        m_elements.back().dropdown.push_back(std::move(sub));
        return *this;
    }

    TabBuilder& TabBuilder::addDropdownButton(std::string id, std::string title, std::function<void()> onClick) {
        if (m_elements.empty()) return *this;
        SubElement sub;
        sub.kind = SubElement::Kind::Button;
        sub.id = ext::normalizeId(id);
        sub.title = std::move(title);
        sub.onClick = std::move(onClick);
        m_elements.back().dropdown.push_back(std::move(sub));
        return *this;
    }

    TabBuilder& TabBuilder::addDropdownCheckbox(
        std::string id,
        std::string title,
        bool defaultValue,
        std::function<void(bool)> onChange
    ) {
        if (m_elements.empty()) return *this;
        SubElement sub;
        sub.kind = SubElement::Kind::Checkbox;
        sub.id = ext::normalizeId(id);
        sub.title = std::move(title);
        sub.defaultBool = defaultValue;
        sub.onBoolChange = std::move(onChange);
        m_elements.back().dropdown.push_back(std::move(sub));
        return *this;
    }

    TabBuilder& TabBuilder::addDropdownSpinner(
        std::string id,
        std::string title,
        SpinnerConfig cfg,
        std::function<void(double)> onChange
    ) {
        if (m_elements.empty()) return *this;
        SubElement sub;
        sub.kind = SubElement::Kind::Spinner;
        sub.id = ext::normalizeId(id);
        sub.title = std::move(title);
        sub.spinner = cfg;
        sub.onDoubleChange = std::move(onChange);
        m_elements.back().dropdown.push_back(std::move(sub));
        return *this;
    }

    TabBuilder& TabBuilder::desc(std::string description) {
        if (m_elements.empty()) return *this;
        auto& el = m_elements.back();
        if (!el.dropdown.empty()) {
            el.dropdown.back().description = std::move(description);
        } else {
            el.main.description = std::move(description);
        }
        return *this;
    }

    std::string TabBuilder::buildJson() const {
        std::ostringstream oss;
        oss << "{\"type\":\"tab\",\"id\":\"" << jsonEscape(m_id) << "\",\"elements\":[";
        for (std::size_t i = 0; i < m_elements.size(); ++i) {
            if (i > 0) oss << ",";
            const auto& el = m_elements[i];
            if (el.dropdown.empty() || el.main.kind == SubElement::Kind::Label) {
                oss << serializeSubElement(el.main);
            } else {
                const std::string optId = el.main.id + "_OPT";
                const std::string ddId = el.main.id + "_DD";
                oss << "{\"type\":\"option\",\"id\":\"" << jsonEscape(optId) << "\""
                    << ",\"main\":" << serializeSubElement(el.main)
                    << ",\"dropdown\":{\"type\":\"dropdown\",\"id\":\"" << jsonEscape(ddId) << "\",\"elements\":[";
                for (std::size_t j = 0; j < el.dropdown.size(); ++j) {
                    if (j > 0) oss << ",";
                    oss << serializeSubElement(el.dropdown[j]);
                }
                oss << "]}}";
            }
        }
        oss << "]}";
        return oss.str();
    }

    bool TabBuilder::registerTab(std::function<void()> onLoaded) {
        if (!ext::init()) return false;

        std::unordered_map<std::string, bool> seenDefs;
        addDefOnce(seenDefs, m_id, m_title);

        for (const auto& el : m_elements) {
            addLabelDefs(seenDefs, m_id, el.main.id, el.main.title);
            addDescDefs(seenDefs, m_id, el.main.id, el.main.description);
            if (!el.dropdown.empty() && el.main.kind != SubElement::Kind::Label) {
                const std::string optId = el.main.id + "_OPT";
                const std::string ddId = el.main.id + "_DD";
                addLabelDefs(seenDefs, m_id, optId, el.main.title);
                addLabelDefs(seenDefs, m_id, ddId, el.main.title, {optId});
                addDescDefs(seenDefs, m_id, optId, el.main.description);
            }
        }
        forEachSubElement(m_elements, [&](const SubElement& el, const std::vector<std::string>& parents) {
            addLabelDefs(seenDefs, m_id, el.id, el.title, parents);
            addDescDefs(seenDefs, m_id, el.id, el.description, parents);
        });

        const std::string json = buildJson();
        std::span<const uint8_t> bytes(reinterpret_cast<const uint8_t*>(json.data()), json.size());

        const std::string tabIdCopy = m_id;
        const auto elementsCopy = m_elements;
        auto listenersBound = std::make_shared<bool>(false);
        auto bindOnceAfterRegister = [tabIdCopy, elementsCopy, listenersBound]() {
            if (*listenersBound) return;
            *listenersBound = true;
            forEachSubElement(elementsCopy, [&](const SubElement& el, const std::vector<std::string>& parents) {
                initSubConfig(tabIdCopy, el, parents);
                bindSubListener(tabIdCopy, el, parents);
            });
        };

        Delegate* delegatePtr = nullptr;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            auto& slot = g_tabDelegates[m_id];
            auto userOnLoaded = std::move(onLoaded);
            slot = std::make_unique<SafeDelegate>(SafeDelegate{
                &getSafeDelegateVTable(),
                [bindOnceAfterRegister, userOnLoaded = std::move(userOnLoaded)]() {
                    bindOnceAfterRegister();
                    if (userOnLoaded) userOnLoaded();
                }
            });
            delegatePtr = reinterpret_cast<Delegate*>(slot.get());
        }

        const bool ok = ext::registerRawTab(bytes, delegatePtr);
        if (ok) {
            bindOnceAfterRegister();
        }
        return ok;
    }

}
