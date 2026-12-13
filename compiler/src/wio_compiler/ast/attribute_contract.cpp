#include "wio/ast/attribute_contract.h"

#include <algorithm>
#include <array>

namespace wio
{
    namespace
    {
        using namespace std::literals;

        constexpr std::array<std::string_view, 0> none{};
        constexpr std::array nativeTargets{"fn"sv, "method"sv, "component"sv, "object"sv, "interface"sv, "enum"sv, "flagset"sv};
        constexpr std::array objectTargets{"component"sv, "object"sv};
        constexpr std::array objectInterfaceTargets{"component"sv, "object"sv, "interface"sv};
        constexpr std::array enumTargets{"enum"sv, "flagset"sv};
        constexpr std::array fieldTargets{"field"sv, "variable"sv};
        constexpr std::array functionOnlyTargets{"fn"sv};
        constexpr std::array instantiateTargets{"object"sv, "component"sv, "fn"sv, "method"sv};
        constexpr std::array applyTargets{"type"sv, "interface"sv, "object"sv, "component"sv, "fn"sv, "method"sv};
        constexpr std::array nativeOrExport{"Std::Attribute::Native"sv, "Std::Attribute::Export"sv};
        constexpr std::array nativeConflict{"Std::Attribute::Native"sv};
        constexpr std::array exportConflict{"Std::Attribute::Export"sv};
        constexpr std::array exportRequired{"Std::Attribute::Export"sv};
        constexpr std::array commandConflict{"Std::Attribute::Command"sv};
        constexpr std::array eventConflict{"Std::Attribute::Event"sv};
        constexpr std::array applicationHandlerTargets{"handler"sv};
        constexpr std::array startConflicts{
            "Std::Attribute::Update"sv,
            "Std::Attribute::Close"sv
        };
        constexpr std::array updateConflicts{
            "Std::Attribute::Start"sv,
            "Std::Attribute::Close"sv
        };
        constexpr std::array closeConflicts{
            "Std::Attribute::Start"sv,
            "Std::Attribute::Update"sv
        };
        constexpr std::array schedulingTargets{"handler"sv};
        constexpr std::array orderingTargets{"attribute"sv, "handler"sv};
        constexpr std::array mainConflicts{"Std::Attribute::Worker"sv};
        constexpr std::array workerConflicts{"Std::Attribute::Main"sv};

        const std::array contracts{
            BuiltinAttributeContract{Attribute::ReadOnly, "Std::Attribute::ReadOnly", fieldTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Default, "Std::Attribute::Default", objectInterfaceTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::NoDefaultCtor, "Std::Attribute::NoDefaultCtor", objectTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::GenerateCtors, "Std::Attribute::GenerateCtors", objectTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::From, "Std::Attribute::From", objectTargets, none, none, none, true},
            BuiltinAttributeContract{Attribute::Trust, "Std::Attribute::Trust", objectTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Final, "Std::Attribute::Final", objectInterfaceTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Type, "Std::Attribute::Type", enumTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Native, "Std::Attribute::Native", nativeTargets, none, none, exportConflict, false},
            BuiltinAttributeContract{Attribute::CppHeader, "Std::Attribute::CppHeader", nativeTargets, none, none, none, true},
            BuiltinAttributeContract{Attribute::CppName, "Std::Attribute::CppName", nativeTargets, none, nativeOrExport, none, false},
            BuiltinAttributeContract{Attribute::Instantiate, "Std::Attribute::Instantiate", instantiateTargets, none, none, none, true},
            BuiltinAttributeContract{Attribute::Specialize, "Std::Attribute::Specialize", objectTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Apply, "Std::Attribute::Apply", applyTargets, none, none, none, true},
            BuiltinAttributeContract{Attribute::Export, "Std::Attribute::Export", instantiateTargets, none, none, nativeConflict, false},
            BuiltinAttributeContract{Attribute::Command, "Std::Attribute::Command", functionOnlyTargets, exportRequired, none, eventConflict, false},
            BuiltinAttributeContract{Attribute::Event, "Std::Attribute::Event", functionOnlyTargets, exportRequired, none, commandConflict, false},
            BuiltinAttributeContract{Attribute::ModuleApiVersion, "Std::Attribute::ModuleApiVersion", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ModuleLoad, "Std::Attribute::ModuleLoad", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ModuleUpdate, "Std::Attribute::ModuleUpdate", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ModuleUnload, "Std::Attribute::ModuleUnload", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ModuleSaveState, "Std::Attribute::ModuleSaveState", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ModuleRestoreState, "Std::Attribute::ModuleRestoreState", functionOnlyTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::ApplicationStart, "Std::Attribute::Start", applicationHandlerTargets, none, none, startConflicts, false},
            BuiltinAttributeContract{Attribute::ApplicationUpdate, "Std::Attribute::Update", applicationHandlerTargets, none, none, updateConflicts, false},
            BuiltinAttributeContract{Attribute::ApplicationClose, "Std::Attribute::Close", applicationHandlerTargets, none, none, closeConflicts, false},
            BuiltinAttributeContract{Attribute::Fixed, "Std::Attribute::Fixed", schedulingTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::After, "Std::Attribute::After", orderingTargets, none, none, none, false},
            BuiltinAttributeContract{Attribute::Main, "Std::Attribute::Main", schedulingTargets, none, none, mainConflicts, false},
            BuiltinAttributeContract{Attribute::Worker, "Std::Attribute::Worker", schedulingTargets, none, none, workerConflicts, false}
        };

        std::string_view tail(const std::string_view name)
        {
            const size_t separator = name.rfind("::");
            return separator == std::string_view::npos ? name : name.substr(separator + 2);
        }
    }

    const BuiltinAttributeContract* getBuiltinAttributeContract(const Attribute attribute)
    {
        const auto contract = std::ranges::find(contracts, attribute, &BuiltinAttributeContract::attribute);
        return contract == contracts.end() ? nullptr : &*contract;
    }

    std::optional<Attribute> resolveBuiltinAttribute(const std::string_view name)
    {
        for (const auto& contract : contracts)
        {
            if (name == contract.canonicalName || tail(name) == tail(contract.canonicalName))
                return contract.attribute;
        }

        if (name == "readonly") return Attribute::ReadOnly;
        if (name == "default") return Attribute::Default;
        if (name == "no_default_ctor") return Attribute::NoDefaultCtor;
        if (name == "generate_ctors") return Attribute::GenerateCtors;
        if (name == "from" || name == "conversion::from") return Attribute::From;
        if (name == "trust") return Attribute::Trust;
        if (name == "final") return Attribute::Final;
        if (name == "type" || name == "abi::type") return Attribute::Type;
        if (name == "native") return Attribute::Native;
        if (name == "cpp::header") return Attribute::CppHeader;
        if (name == "cpp::name") return Attribute::CppName;
        if (name == "instantiate") return Attribute::Instantiate;
        if (name == "specialize") return Attribute::Specialize;
        if (name == "apply") return Attribute::Apply;
        if (name == "export" || name == "export::c") return Attribute::Export;
        if (name == "command") return Attribute::Command;
        if (name == "event") return Attribute::Event;
        if (name == "module::api_version") return Attribute::ModuleApiVersion;
        if (name == "module::load") return Attribute::ModuleLoad;
        if (name == "module::update") return Attribute::ModuleUpdate;
        if (name == "module::unload") return Attribute::ModuleUnload;
        if (name == "module::save_state") return Attribute::ModuleSaveState;
        if (name == "module::restore_state") return Attribute::ModuleRestoreState;
        if (name == "application::start") return Attribute::ApplicationStart;
        if (name == "application::update") return Attribute::ApplicationUpdate;
        if (name == "application::close") return Attribute::ApplicationClose;
        if (name == "application::fixed") return Attribute::Fixed;
        if (name == "application::after") return Attribute::After;
        if (name == "application::main") return Attribute::Main;
        if (name == "application::worker") return Attribute::Worker;
        return std::nullopt;
    }

    std::string_view canonicalBuiltinAttributeName(const Attribute attribute)
    {
        const auto* contract = getBuiltinAttributeContract(attribute);
        return contract ? contract->canonicalName : std::string_view{};
    }

    bool matchesBuiltinAttribute(const AttributeStatement& statement, const Attribute attribute)
    {
        if (statement.attribute == attribute)
            return true;

        const auto canonicalName = canonicalBuiltinAttributeName(attribute);
        return !canonicalName.empty() && statement.canonicalName == canonicalName;
    }
}
