#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace nx {

    using Bool = bool;
    using Int = int64_t;
    using Decimal = double;
    using String = std::string;
    using Bytes = std::vector<uint32_t>;

    class Tag {
    public:
        explicit constexpr Tag(std::size_t n) noexcept : m_tag(n) {}
        constexpr Tag() noexcept : Tag(0) {}

        [[nodiscard]] constexpr std::size_t get() const noexcept { return m_tag; }
        constexpr auto operator<=>(const Tag&) const noexcept = default;

        std::size_t m_tag;
    };

    enum class MessageType : int {
        Info = 0,
        Warning = 1,
        Error = 2,
    };

    struct NumberInput {
        double min = 0.0;
        double max = 100.0;
        double step = 1.0;
        double value = 0.0;
        bool decimal = true;
    };

    class Delegate {
    public:
        virtual void onLoaded() {}
        virtual ~Delegate() = default;
    };

    using ActionCallback = std::function<void(Tag)>;
    using BoolCallback = std::function<void(Tag, const bool&)>;
    using IntCallback = std::function<void(Tag, const int64_t&)>;
    using DoubleCallback = std::function<void(Tag, const double&)>;
    using StringCallback = std::function<void(Tag, const std::string&)>;
    using BytesCallback = std::function<void(Tag, const std::vector<uint32_t>&)>;

    namespace ext {
        bool isLoaded();
        bool init();
        std::string normalizeId(std::string_view raw);

        bool areCheatsEnabled();
        bool hasCheatedInAttempt();
        void disableAllCheats();

        bool isHackEnabled(const std::string& id);
        void setHackEnabled(const std::string& id, bool enabled);

        std::optional<Tag> tagFor(const std::string& key);
        std::string keyFor(Tag tag);
        void addDefinition(const std::string& key, const std::string& value);
        std::string define(const std::string& key);

        bool getConfigBool(const std::string& key);
        int64_t getConfigInt(const std::string& key);
        double getConfigDouble(const std::string& key);
        std::string getConfigString(const std::string& key);
        Bytes getConfigBytes(const std::string& key);

        void setConfigBool(const std::string& key, bool value);
        void setConfigInt(const std::string& key, int64_t value);
        void setConfigDouble(const std::string& key, double value);
        void setConfigString(const std::string& key, const std::string& value);
        void setConfigBytes(const std::string& key, const Bytes& value);

        void registerActionListener(const std::string& key, ActionCallback cb);
        void registerHackListener(const std::string& key, BoolCallback cb);
        void registerBoolListener(const std::string& key, BoolCallback cb);
        void registerIntListener(const std::string& key, IntCallback cb);
        void registerDoubleListener(const std::string& key, DoubleCallback cb);
        void registerStringListener(const std::string& key, StringCallback cb);
        void registerBytesListener(const std::string& key, BytesCallback cb);

        bool registerRawTab(std::span<const uint8_t> utf8Json, Delegate* delegate);

        void showError(const std::string& message);
        void showMessage(MessageType type, const std::string& message, std::function<void()> onClose = {});
        void showNumberInput(const std::string& title, const NumberInput& input, std::function<void(double)> onSubmit);
    }

    class TabBuilder {
    public:
        struct SpinnerConfig {
            double min = 0.0;
            double max = 100.0;
            double step = 1.0;
            double defaultValue = 0.0;
            bool decimal = true;
        };

        struct SubElement {
            enum class Kind { Label, Button, Checkbox, Spinner, Hack };
            Kind kind = Kind::Checkbox;
            std::string id;
            std::string title;
            std::string description;
            bool defaultBool = false;
            SpinnerConfig spinner{};
            std::function<void()> onClick{};
            std::function<void(bool)> onBoolChange{};
            std::function<void(double)> onDoubleChange{};
        };

        struct Element {
            SubElement main;
            std::vector<SubElement> dropdown;
        };

        TabBuilder(std::string id, std::string title);

        TabBuilder& addLabel(std::string id, std::string title);
        TabBuilder& addButton(std::string id, std::string title, std::function<void()> onClick = {});
        TabBuilder& addCheckbox(
            std::string id,
            std::string title,
            bool defaultValue = false,
            std::function<void(bool)> onChange = {}
        );
        TabBuilder& addSpinner(
            std::string id,
            std::string title,
            SpinnerConfig cfg,
            std::function<void(double)> onChange = {}
        );
        TabBuilder& addHack(
            std::string id,
            std::string title,
            bool defaultValue = false,
            std::function<void(bool)> onChange = {}
        );

        TabBuilder& addDropdownLabel(std::string id, std::string title);
        TabBuilder& addDropdownButton(std::string id, std::string title, std::function<void()> onClick = {});
        TabBuilder& addDropdownCheckbox(
            std::string id,
            std::string title,
            bool defaultValue = false,
            std::function<void(bool)> onChange = {}
        );
        TabBuilder& addDropdownSpinner(
            std::string id,
            std::string title,
            SpinnerConfig cfg,
            std::function<void(double)> onChange = {}
        );

        TabBuilder& desc(std::string description);

        [[nodiscard]] std::string buildJson() const;
        bool registerTab(std::function<void()> onLoaded = {});

    private:
        std::string m_id;
        std::string m_title;
        std::vector<Element> m_elements;
    };

    namespace modify {
        constexpr int kOverridePriority = -2147483647;

        template <typename ModifySelf>
        inline void overrideHook(ModifySelf& self, const char* qualifiedName, int priority = kOverridePriority) {
            (void)self.setHookPriority(qualifiedName, priority);
        }

        template <typename ModifySelf, typename... Names>
        inline void overrideHooks(ModifySelf& self, Names... qualifiedNames) {
            (overrideHook(self, qualifiedNames), ...);
        }

#if __has_include(<Geode/loader/Hook.hpp>) && __has_include(<Geode/loader/Mod.hpp>)
        template <typename ModifySelf>
        inline void replaceMegaHackHook(ModifySelf& self, const char* qualifiedName, bool disableMegaHack = false) {
            overrideHook(self, qualifiedName);
            if (!disableMegaHack) return;
            auto myHookIt = self.m_hooks.find(qualifiedName);
            if (myHookIt == self.m_hooks.end() || !myHookIt->second) return;
            const auto targetAddr = myHookIt->second->getAddress();
            if (auto mhMod = geode::Loader::get()->getLoadedMod("absolllute.megahack")) {
                for (auto* h : mhMod->getHooks()) {
                    if (h && h->getAddress() == targetAddr && h->isEnabled()) {
                        (void)h->disable();
                    }
                }
            }
        }
#endif
    }

}

#define NX_OVERRIDE_HOOK(ClassName, MethodName) \
    ::nx::modify::overrideHook(self, #ClassName "::" #MethodName)
