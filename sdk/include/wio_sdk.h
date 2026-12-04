#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <sstream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <thread>
#include <type_traits>
#include <unordered_set>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "module_api.h"
#include "wio_module_contract.h"
#include "wio_native_abi.h"
#include "wio_module_globals.h"
#include "wio_features.h"
#include "wio_values.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace wio
{
    using String = std::string;
    using i8 = std::int8_t;
    using i16 = std::int16_t;
    using i32 = std::int32_t;
    using i64 = std::int64_t;
    using u8 = std::uint8_t;
    using u16 = std::uint16_t;
    using u32 = std::uint32_t;
    using u64 = std::uint64_t;
    using f32 = float;
    using f64 = double;
    using isize = std::intptr_t;
    using usize = std::uintptr_t;
    using uchar = unsigned char;
    using byte = std::byte;
    using string = std::string;
    using opaque = void*;
    using object_handle = std::uintptr_t;

    template <typename T>
    using DArray = std::vector<T>;

    template <typename T, std::size_t N>
    using SArray = std::array<T, N>;

    template <typename K, typename V>
    using Dict = std::unordered_map<K, V>;

    template <typename K, typename V>
    using Tree = std::map<K, V>;
}

namespace wio::sdk
{
    enum class FieldAccess
    {
        Unknown,
        Public,
        Protected,
        Private
    };

    enum class ErrorCode
    {
        InvalidArgument,
        LibraryOpenFailed,
        SymbolLookupFailed,
        ApiUnavailable,
        InvalidApiDescriptor,
        ExportNotFound,
        TypeNotFound,
        CommandNotFound,
        EventNotFound,
        EventHookNotFound,
        FieldNotFound,
        MethodNotFound,
        FieldNotWritable,
        SignatureMismatch,
        InvokeFailed,
        LifecycleFailed,
        StaleBinding,
        ReloadFailed,
        IoFailure
    };

    class Error : public std::runtime_error
    {
    public:
        Error(ErrorCode code, std::string message)
            : std::runtime_error(std::move(message)),
              code_(code)
        {
        }

        [[nodiscard]] ErrorCode code() const noexcept
        {
            return code_;
        }

    private:
        ErrorCode code_;
    };

    class TypeDescriptorView
    {
    public:
        TypeDescriptorView() = default;

        explicit TypeDescriptorView(const WioModuleTypeDescriptor* descriptor) noexcept
            : descriptor_(descriptor)
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return descriptor_ != nullptr;
        }

        [[nodiscard]] const WioModuleTypeDescriptor* raw() const noexcept
        {
            return descriptor_;
        }

        [[nodiscard]] std::string_view name() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->displayName != nullptr
                ? std::string_view(descriptor_->displayName)
                : std::string_view{};
        }

        [[nodiscard]] std::string_view logical_name() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->logicalTypeName != nullptr
                ? std::string_view(descriptor_->logicalTypeName)
                : std::string_view{};
        }

        [[nodiscard]] WioModuleTypeDescriptorKind kind() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->kind : WIO_MODULE_TYPE_DESC_UNKNOWN;
        }

        [[nodiscard]] bool is_known() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->kind != WIO_MODULE_TYPE_DESC_UNKNOWN;
        }

        [[nodiscard]] bool is_primitive() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_PRIMITIVE;
        }

        [[nodiscard]] bool is_string() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_STRING;
        }

        [[nodiscard]] bool is_text() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_TEXT;
        }

        [[nodiscard]] bool is_object() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_OBJECT;
        }

        [[nodiscard]] bool is_component() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_COMPONENT;
        }

        [[nodiscard]] bool is_nullable() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_NULLABLE;
        }

        [[nodiscard]] bool is_option() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_OPTION; }
        [[nodiscard]] bool is_result() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_RESULT; }
        [[nodiscard]] bool is_tuple() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_TUPLE; }
        [[nodiscard]] bool is_queue() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_QUEUE; }
        [[nodiscard]] bool is_unordered_set() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_UNORDERED_SET; }
        [[nodiscard]] bool is_ordered_set() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_ORDERED_SET; }
        [[nodiscard]] bool is_span() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_SPAN; }
        [[nodiscard]] bool is_byte_buffer() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_BYTE_BUFFER; }
        [[nodiscard]] bool is_box() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_BOX; }
        [[nodiscard]] bool is_any() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_ANY; }
        [[nodiscard]] bool is_interface() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_INTERFACE; }
        [[nodiscard]] bool is_async_task() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_ASYNC_TASK; }
        [[nodiscard]] bool is_generic_instance() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_GENERIC_INSTANCE; }
        [[nodiscard]] bool is_unit() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_UNIT; }
        [[nodiscard]] bool is_const_value() const noexcept { return kind() == WIO_MODULE_TYPE_DESC_CONST_VALUE; }

        [[nodiscard]] bool is_dynamic_array() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_DYNAMIC_ARRAY;
        }

        [[nodiscard]] bool is_static_array() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_STATIC_ARRAY;
        }

        [[nodiscard]] bool is_array() const noexcept
        {
            return is_dynamic_array() || is_static_array();
        }

        [[nodiscard]] bool is_dict() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_DICT;
        }

        [[nodiscard]] bool is_tree() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_TREE;
        }

        [[nodiscard]] bool is_associative_container() const noexcept
        {
            return is_dict() || is_tree();
        }

        [[nodiscard]] bool is_container() const noexcept
        {
            return is_array() || is_associative_container();
        }

        [[nodiscard]] bool is_function() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_FUNCTION;
        }

        [[nodiscard]] bool is_opaque() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_OPAQUE;
        }

        [[nodiscard]] bool is_enum() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_ENUM;
        }

        [[nodiscard]] bool is_flagset() const noexcept
        {
            return kind() == WIO_MODULE_TYPE_DESC_FLAGSET;
        }

        [[nodiscard]] bool is_dynamic_value_supported() const noexcept
        {
            return is_primitive() || is_string() || is_text() || is_object() || is_component() ||
                is_dynamic_array() || is_static_array() || is_dict() || is_tree() || is_function() ||
                is_enum() || is_flagset() || is_option() || is_result() || is_tuple() ||
                is_queue() || is_unordered_set() || is_ordered_set() || is_span() ||
                is_byte_buffer() || is_unit();
        }

        [[nodiscard]] std::uint64_t stable_id() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->stableTypeId : 0u;
        }

        [[nodiscard]] std::uint32_t generic_argument_count() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->genericArgumentCount : 0u;
        }

        [[nodiscard]] TypeDescriptorView generic_argument(const std::uint32_t index) const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->genericArguments == nullptr || index >= descriptor_->genericArgumentCount)
                return {};
            return TypeDescriptorView(descriptor_->genericArguments[index]);
        }

        [[nodiscard]] bool has_const_value_type() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->constValueType != nullptr;
        }

        [[nodiscard]] TypeDescriptorView const_value_type() const noexcept
        {
            return TypeDescriptorView(descriptor_ != nullptr ? descriptor_->constValueType : nullptr);
        }

        [[nodiscard]] std::string_view const_value() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->constValue != nullptr
                ? std::string_view(descriptor_->constValue)
                : std::string_view{};
        }

        [[nodiscard]] std::vector<TypeDescriptorView> generic_arguments() const
        {
            std::vector<TypeDescriptorView> result;
            result.reserve(generic_argument_count());
            for (std::uint32_t index = 0u; index < generic_argument_count(); ++index)
                result.push_back(generic_argument(index));
            return result;
        }

        [[nodiscard]] WioAbiType abi_type() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->abiType : WIO_ABI_UNKNOWN;
        }

        [[nodiscard]] bool has_abi_type() const noexcept
        {
            return abi_type() != WIO_ABI_UNKNOWN;
        }

        [[nodiscard]] bool is_void() const noexcept
        {
            return abi_type() == WIO_ABI_VOID;
        }

        [[nodiscard]] bool is_bool() const noexcept
        {
            return abi_type() == WIO_ABI_BOOL;
        }

        [[nodiscard]] bool is_char() const noexcept
        {
            return abi_type() == WIO_ABI_CHAR;
        }

        [[nodiscard]] bool is_uchar() const noexcept
        {
            return abi_type() == WIO_ABI_UCHAR;
        }

        [[nodiscard]] bool is_byte() const noexcept
        {
            return abi_type() == WIO_ABI_BYTE;
        }

        [[nodiscard]] bool is_i8() const noexcept
        {
            return abi_type() == WIO_ABI_I8;
        }

        [[nodiscard]] bool is_i16() const noexcept
        {
            return abi_type() == WIO_ABI_I16;
        }

        [[nodiscard]] bool is_i32() const noexcept
        {
            return abi_type() == WIO_ABI_I32;
        }

        [[nodiscard]] bool is_i64() const noexcept
        {
            return abi_type() == WIO_ABI_I64;
        }

        [[nodiscard]] bool is_u8() const noexcept
        {
            return abi_type() == WIO_ABI_U8;
        }

        [[nodiscard]] bool is_u16() const noexcept
        {
            return abi_type() == WIO_ABI_U16;
        }

        [[nodiscard]] bool is_u32() const noexcept
        {
            return abi_type() == WIO_ABI_U32;
        }

        [[nodiscard]] bool is_u64() const noexcept
        {
            return abi_type() == WIO_ABI_U64;
        }

        [[nodiscard]] bool is_isize() const noexcept
        {
            return abi_type() == WIO_ABI_ISIZE;
        }

        [[nodiscard]] bool is_usize() const noexcept
        {
            return abi_type() == WIO_ABI_USIZE;
        }

        [[nodiscard]] bool is_pointer_sized_integer() const noexcept
        {
            return is_isize() || is_usize();
        }

        [[nodiscard]] bool is_f32() const noexcept
        {
            return abi_type() == WIO_ABI_F32;
        }

        [[nodiscard]] bool is_f64() const noexcept
        {
            return abi_type() == WIO_ABI_F64;
        }

        [[nodiscard]] bool is_signed_integer() const noexcept
        {
            return is_i8() || is_i16() || is_i32() || is_i64() || is_isize();
        }

        [[nodiscard]] bool is_unsigned_integer() const noexcept
        {
            return is_u8() || is_u16() || is_u32() || is_u64() || is_usize();
        }

        [[nodiscard]] bool is_integer() const noexcept
        {
            return is_signed_integer() || is_unsigned_integer();
        }

        [[nodiscard]] bool is_floating_point() const noexcept
        {
            return is_f32() || is_f64();
        }

        [[nodiscard]] bool is_numeric() const noexcept
        {
            return is_integer() || is_floating_point();
        }

        [[nodiscard]] std::uint64_t static_extent() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->staticArraySize : 0u;
        }

        [[nodiscard]] bool has_element_type() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->elementType != nullptr;
        }

        [[nodiscard]] TypeDescriptorView element_type() const noexcept
        {
            return TypeDescriptorView(descriptor_ != nullptr ? descriptor_->elementType : nullptr);
        }

        [[nodiscard]] bool has_key_type() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->keyType != nullptr;
        }

        [[nodiscard]] TypeDescriptorView key_type() const noexcept
        {
            return TypeDescriptorView(descriptor_ != nullptr ? descriptor_->keyType : nullptr);
        }

        [[nodiscard]] bool has_value_type() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->valueType != nullptr;
        }

        [[nodiscard]] TypeDescriptorView value_type() const noexcept
        {
            return TypeDescriptorView(descriptor_ != nullptr ? descriptor_->valueType : nullptr);
        }

        [[nodiscard]] bool has_return_type() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->returnType != nullptr;
        }

        [[nodiscard]] TypeDescriptorView return_type() const noexcept
        {
            return TypeDescriptorView(descriptor_ != nullptr ? descriptor_->returnType : nullptr);
        }

        [[nodiscard]] std::uint32_t parameter_count() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->parameterCount : 0u;
        }

        [[nodiscard]] bool has_parameter_types() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->parameterCount > 0u && descriptor_->parameterTypes != nullptr;
        }

        [[nodiscard]] TypeDescriptorView parameter_type(std::uint32_t index) const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->parameterTypes == nullptr || index >= descriptor_->parameterCount)
                return TypeDescriptorView();
            return TypeDescriptorView(descriptor_->parameterTypes[index]);
        }

        [[nodiscard]] std::uint32_t enum_member_count() const noexcept
        {
            return descriptor_ != nullptr ? descriptor_->enumMemberCount : 0u;
        }

        [[nodiscard]] bool has_enum_members() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->enumMemberCount > 0u && descriptor_->enumMembers != nullptr;
        }

        [[nodiscard]] std::string_view enum_member_name(const std::uint32_t index) const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->enumMembers == nullptr || index >= descriptor_->enumMemberCount)
                return std::string_view{};
            return descriptor_->enumMembers[index].name != nullptr
                ? std::string_view(descriptor_->enumMembers[index].name)
                : std::string_view{};
        }

        [[nodiscard]] WioValue enum_member_scalar_value(const std::uint32_t index) const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->enumMembers == nullptr || index >= descriptor_->enumMemberCount)
                return {};
            return descriptor_->enumMembers[index].value;
        }

        [[nodiscard]] std::ptrdiff_t enum_index_of(const WioValue& value) const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->enumMembers == nullptr)
                return -1;

            for (std::uint32_t index = 0; index < descriptor_->enumMemberCount; ++index)
            {
                const WioValue memberValue = descriptor_->enumMembers[index].value;
                if (memberValue.type != value.type)
                    continue;

                bool matches = false;
                switch (value.type)
                {
                case WIO_ABI_BOOL: matches = memberValue.value.v_bool == value.value.v_bool; break;
                case WIO_ABI_CHAR: matches = memberValue.value.v_char == value.value.v_char; break;
                case WIO_ABI_UCHAR: matches = memberValue.value.v_uchar == value.value.v_uchar; break;
                case WIO_ABI_BYTE: matches = memberValue.value.v_byte == value.value.v_byte; break;
                case WIO_ABI_I8: matches = memberValue.value.v_i8 == value.value.v_i8; break;
                case WIO_ABI_I16: matches = memberValue.value.v_i16 == value.value.v_i16; break;
                case WIO_ABI_I32: matches = memberValue.value.v_i32 == value.value.v_i32; break;
                case WIO_ABI_I64: matches = memberValue.value.v_i64 == value.value.v_i64; break;
                case WIO_ABI_U8: matches = memberValue.value.v_u8 == value.value.v_u8; break;
                case WIO_ABI_U16: matches = memberValue.value.v_u16 == value.value.v_u16; break;
                case WIO_ABI_U32: matches = memberValue.value.v_u32 == value.value.v_u32; break;
                case WIO_ABI_U64: matches = memberValue.value.v_u64 == value.value.v_u64; break;
                case WIO_ABI_ISIZE: matches = memberValue.value.v_isize == value.value.v_isize; break;
                case WIO_ABI_USIZE: matches = memberValue.value.v_usize == value.value.v_usize; break;
                case WIO_ABI_F32: matches = memberValue.value.v_f32 == value.value.v_f32; break;
                case WIO_ABI_F64: matches = memberValue.value.v_f64 == value.value.v_f64; break;
                default: break;
                }

                if (matches)
                    return static_cast<std::ptrdiff_t>(index);
            }

            return -1;
        }

    private:
        const WioModuleTypeDescriptor* descriptor_ = nullptr;
    };

    struct FieldInfo
    {
        std::string_view name{};
        FieldAccess access = FieldAccess::Unknown;
        bool readable = false;
        bool writable = false;
        bool readOnly = false;
        TypeDescriptorView type{};
        const WioModuleField* descriptor = nullptr;

        [[nodiscard]] std::string_view type_name() const noexcept
        {
            return type.name();
        }

        [[nodiscard]] std::string_view logical_type_name() const noexcept
        {
            return type.logical_name();
        }

        [[nodiscard]] WioModuleTypeDescriptorKind kind() const noexcept
        {
            return type.kind();
        }

        [[nodiscard]] WioAbiType abi_type() const noexcept
        {
            return type.abi_type();
        }

        [[nodiscard]] bool can_read() const noexcept
        {
            return readable;
        }

        [[nodiscard]] bool can_write() const noexcept
        {
            return writable;
        }

        [[nodiscard]] bool is_read_only() const noexcept
        {
            return readOnly;
        }

        [[nodiscard]] bool is_primitive() const noexcept
        {
            return type.is_primitive();
        }

        [[nodiscard]] bool is_string() const noexcept
        {
            return type.is_string();
        }

        [[nodiscard]] bool is_text() const noexcept
        {
            return type.is_text();
        }

        [[nodiscard]] bool is_object() const noexcept
        {
            return type.is_object();
        }

        [[nodiscard]] bool is_component() const noexcept
        {
            return type.is_component();
        }

        [[nodiscard]] bool is_enum() const noexcept
        {
            return type.is_enum();
        }

        [[nodiscard]] bool is_flagset() const noexcept
        {
            return type.is_flagset();
        }

        [[nodiscard]] bool is_dynamic_array() const noexcept
        {
            return type.is_dynamic_array();
        }

        [[nodiscard]] bool is_static_array() const noexcept
        {
            return type.is_static_array();
        }

        [[nodiscard]] bool is_array() const noexcept
        {
            return type.is_array();
        }

        [[nodiscard]] bool is_dict() const noexcept
        {
            return type.is_dict();
        }

        [[nodiscard]] bool is_tree() const noexcept
        {
            return type.is_tree();
        }

        [[nodiscard]] bool is_container() const noexcept
        {
            return type.is_container();
        }

        [[nodiscard]] bool is_function() const noexcept
        {
            return type.is_function();
        }

        [[nodiscard]] bool is_numeric() const noexcept
        {
            return type.is_numeric();
        }

        [[nodiscard]] bool supports_dynamic_value() const noexcept
        {
            return type.is_dynamic_value_supported();
        }
    };

    template <typename T>
    class WioArray
    {
    public:
        using value_type = T;
        using container_type = wio::DArray<T>;
        using size_type = typename container_type::size_type;
        using iterator = typename container_type::iterator;
        using const_iterator = typename container_type::const_iterator;

        WioArray() = default;

        WioArray(container_type values)
            : values_(std::move(values))
        {
        }

        WioArray(std::initializer_list<T> values)
            : values_(values)
        {
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return values_.empty();
        }

        [[nodiscard]] size_type count() const noexcept
        {
            return values_.size();
        }

        [[nodiscard]] size_type size() const noexcept
        {
            return values_.size();
        }

        void clear() noexcept(noexcept(values_.clear()))
        {
            values_.clear();
        }

        void reserve(size_type capacity)
        {
            values_.reserve(capacity);
        }

        void push(const T& value)
        {
            values_.push_back(value);
        }

        void push(T&& value)
        {
            values_.push_back(std::move(value));
        }

        template <typename... TArgs>
        T& emplace(TArgs&&... args)
        {
            return values_.emplace_back(std::forward<TArgs>(args)...);
        }

        [[nodiscard]] T* data() noexcept
        {
            return values_.data();
        }

        [[nodiscard]] const T* data() const noexcept
        {
            return values_.data();
        }

        [[nodiscard]] T& front()
        {
            return values_.front();
        }

        [[nodiscard]] const T& front() const
        {
            return values_.front();
        }

        [[nodiscard]] T& back()
        {
            return values_.back();
        }

        [[nodiscard]] const T& back() const
        {
            return values_.back();
        }

        [[nodiscard]] T& operator[](const size_type index)
        {
            return values_[index];
        }

        [[nodiscard]] const T& operator[](const size_type index) const
        {
            return values_[index];
        }

        [[nodiscard]] T& at(const size_type index)
        {
            return values_.at(index);
        }

        [[nodiscard]] const T& at(const size_type index) const
        {
            return values_.at(index);
        }

        [[nodiscard]] bool contains(const T& value) const
        {
            return std::find(values_.begin(), values_.end(), value) != values_.end();
        }

        [[nodiscard]] iterator begin() noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] iterator end() noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator begin() const noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] const_iterator end() const noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator cbegin() const noexcept
        {
            return values_.cbegin();
        }

        [[nodiscard]] const_iterator cend() const noexcept
        {
            return values_.cend();
        }

        [[nodiscard]] container_type& raw() & noexcept
        {
            return values_;
        }

        [[nodiscard]] const container_type& raw() const & noexcept
        {
            return values_;
        }

        [[nodiscard]] container_type take() &&
        {
            return std::move(values_);
        }

    private:
        container_type values_{};
    };

    template <typename T, std::size_t N>
    class WioStaticArray
    {
    public:
        using value_type = T;
        using container_type = wio::SArray<T, N>;
        using size_type = typename container_type::size_type;
        using iterator = typename container_type::iterator;
        using const_iterator = typename container_type::const_iterator;

        WioStaticArray() = default;

        WioStaticArray(container_type values)
            : values_(std::move(values))
        {
        }

        WioStaticArray(std::initializer_list<T> values)
        {
            if (values.size() != N)
            {
                std::ostringstream message;
                message << "Wio SDK static array expected exactly " << N
                        << " element(s) but received " << values.size() << '.';
                throw Error(ErrorCode::InvalidArgument, message.str());
            }

            std::copy(values.begin(), values.end(), values_.begin());
        }

        [[nodiscard]] static constexpr size_type count() noexcept
        {
            return N;
        }

        [[nodiscard]] static constexpr size_type size() noexcept
        {
            return N;
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return N == 0u;
        }

        [[nodiscard]] T* data() noexcept
        {
            return values_.data();
        }

        [[nodiscard]] const T* data() const noexcept
        {
            return values_.data();
        }

        [[nodiscard]] T& front()
        {
            return values_.front();
        }

        [[nodiscard]] const T& front() const
        {
            return values_.front();
        }

        [[nodiscard]] T& back()
        {
            return values_.back();
        }

        [[nodiscard]] const T& back() const
        {
            return values_.back();
        }

        [[nodiscard]] T& operator[](const size_type index)
        {
            return values_[index];
        }

        [[nodiscard]] const T& operator[](const size_type index) const
        {
            return values_[index];
        }

        [[nodiscard]] T& at(const size_type index)
        {
            return values_.at(index);
        }

        [[nodiscard]] const T& at(const size_type index) const
        {
            return values_.at(index);
        }

        [[nodiscard]] iterator begin() noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] iterator end() noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator begin() const noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] const_iterator end() const noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator cbegin() const noexcept
        {
            return values_.cbegin();
        }

        [[nodiscard]] const_iterator cend() const noexcept
        {
            return values_.cend();
        }

        [[nodiscard]] container_type& raw() & noexcept
        {
            return values_;
        }

        [[nodiscard]] const container_type& raw() const & noexcept
        {
            return values_;
        }

        [[nodiscard]] container_type take() &&
        {
            return std::move(values_);
        }

    private:
        container_type values_{};
    };

    template <typename K, typename V>
    class WioDict
    {
    public:
        using key_type = K;
        using mapped_type = V;
        using value_type = typename wio::Dict<K, V>::value_type;
        using container_type = wio::Dict<K, V>;
        using size_type = typename container_type::size_type;
        using iterator = typename container_type::iterator;
        using const_iterator = typename container_type::const_iterator;

        WioDict() = default;

        WioDict(container_type values)
            : values_(std::move(values))
        {
        }

        WioDict(std::initializer_list<value_type> values)
            : values_(values)
        {
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return values_.empty();
        }

        [[nodiscard]] size_type count() const noexcept
        {
            return values_.size();
        }

        [[nodiscard]] size_type size() const noexcept
        {
            return values_.size();
        }

        void clear() noexcept(noexcept(values_.clear()))
        {
            values_.clear();
        }

        void reserve(const size_type capacity)
        {
            values_.reserve(capacity);
        }

        [[nodiscard]] bool contains_key(const K& key) const
        {
            return values_.find(key) != values_.end();
        }

        [[nodiscard]] std::optional<V> try_get(const K& key) const
        {
            const auto iterator = values_.find(key);
            if (iterator == values_.end())
                return std::nullopt;
            return iterator->second;
        }

        [[nodiscard]] V get_or(const K& key, V defaultValue) const
        {
            const auto iterator = values_.find(key);
            if (iterator == values_.end())
                return defaultValue;
            return iterator->second;
        }

        void set(K key, V value)
        {
            values_.insert_or_assign(std::move(key), std::move(value));
        }

        [[nodiscard]] bool remove(const K& key)
        {
            return values_.erase(key) > 0u;
        }

        [[nodiscard]] V& operator[](const K& key)
        {
            return values_[key];
        }

        [[nodiscard]] const V& at(const K& key) const
        {
            return values_.at(key);
        }

        [[nodiscard]] V& at(const K& key)
        {
            return values_.at(key);
        }

        [[nodiscard]] wio::DArray<K> keys() const
        {
            wio::DArray<K> result;
            result.reserve(values_.size());
            for (const auto& entry : values_)
                result.push_back(entry.first);
            return result;
        }

        [[nodiscard]] wio::DArray<V> values() const
        {
            wio::DArray<V> result;
            result.reserve(values_.size());
            for (const auto& entry : values_)
                result.push_back(entry.second);
            return result;
        }

        [[nodiscard]] iterator begin() noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] iterator end() noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator begin() const noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] const_iterator end() const noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator cbegin() const noexcept
        {
            return values_.cbegin();
        }

        [[nodiscard]] const_iterator cend() const noexcept
        {
            return values_.cend();
        }

        [[nodiscard]] container_type& raw() & noexcept
        {
            return values_;
        }

        [[nodiscard]] const container_type& raw() const & noexcept
        {
            return values_;
        }

        [[nodiscard]] container_type take() &&
        {
            return std::move(values_);
        }

    private:
        container_type values_{};
    };

    template <typename K, typename V>
    class WioTree
    {
    public:
        using key_type = K;
        using mapped_type = V;
        using value_type = typename wio::Tree<K, V>::value_type;
        using container_type = wio::Tree<K, V>;
        using size_type = typename container_type::size_type;
        using iterator = typename container_type::iterator;
        using const_iterator = typename container_type::const_iterator;

        WioTree() = default;

        WioTree(container_type values)
            : values_(std::move(values))
        {
        }

        WioTree(std::initializer_list<value_type> values)
            : values_(values)
        {
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return values_.empty();
        }

        [[nodiscard]] size_type count() const noexcept
        {
            return values_.size();
        }

        [[nodiscard]] size_type size() const noexcept
        {
            return values_.size();
        }

        void clear() noexcept(noexcept(values_.clear()))
        {
            values_.clear();
        }

        [[nodiscard]] bool contains_key(const K& key) const
        {
            return values_.find(key) != values_.end();
        }

        [[nodiscard]] std::optional<V> try_get(const K& key) const
        {
            const auto iterator = values_.find(key);
            if (iterator == values_.end())
                return std::nullopt;
            return iterator->second;
        }

        [[nodiscard]] V get_or(const K& key, V defaultValue) const
        {
            const auto iterator = values_.find(key);
            if (iterator == values_.end())
                return defaultValue;
            return iterator->second;
        }

        void set(K key, V value)
        {
            values_.insert_or_assign(std::move(key), std::move(value));
        }

        [[nodiscard]] bool remove(const K& key)
        {
            return values_.erase(key) > 0u;
        }

        [[nodiscard]] V& operator[](const K& key)
        {
            return values_[key];
        }

        [[nodiscard]] const V& at(const K& key) const
        {
            return values_.at(key);
        }

        [[nodiscard]] V& at(const K& key)
        {
            return values_.at(key);
        }

        [[nodiscard]] wio::DArray<K> keys() const
        {
            wio::DArray<K> result;
            result.reserve(values_.size());
            for (const auto& entry : values_)
                result.push_back(entry.first);
            return result;
        }

        [[nodiscard]] wio::DArray<V> values() const
        {
            wio::DArray<V> result;
            result.reserve(values_.size());
            for (const auto& entry : values_)
                result.push_back(entry.second);
            return result;
        }

        [[nodiscard]] iterator begin() noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] iterator end() noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator begin() const noexcept
        {
            return values_.begin();
        }

        [[nodiscard]] const_iterator end() const noexcept
        {
            return values_.end();
        }

        [[nodiscard]] const_iterator cbegin() const noexcept
        {
            return values_.cbegin();
        }

        [[nodiscard]] const_iterator cend() const noexcept
        {
            return values_.cend();
        }

        [[nodiscard]] container_type& raw() & noexcept
        {
            return values_;
        }

        [[nodiscard]] const container_type& raw() const & noexcept
        {
            return values_;
        }

        [[nodiscard]] container_type take() &&
        {
            return std::move(values_);
        }

    private:
        container_type values_{};
    };

    template <typename Signature>
    class WioFunction;

    template <typename TReturn, typename... TArgs>
    class WioFunction<TReturn(TArgs...)>
    {
    public:
        using function_type = std::function<TReturn(TArgs...)>;

        WioFunction() = default;

        WioFunction(function_type value)
            : value_(std::move(value))
        {
        }

        template <typename TCallable,
                  typename = std::enable_if_t<
                      !std::is_same_v<std::decay_t<TCallable>, WioFunction> &&
                      std::is_constructible_v<function_type, TCallable>>>
        WioFunction(TCallable&& callable)
            : value_(std::forward<TCallable>(callable))
        {
        }

        [[nodiscard]] bool valid() const noexcept
        {
            return static_cast<bool>(value_);
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return valid();
        }

        [[nodiscard]] function_type& raw() & noexcept
        {
            return value_;
        }

        [[nodiscard]] const function_type& raw() const & noexcept
        {
            return value_;
        }

        [[nodiscard]] function_type take() &&
        {
            return std::move(value_);
        }

        TReturn operator()(TArgs... args) const
        {
            return value_(std::forward<TArgs>(args)...);
        }

    private:
        function_type value_{};
    };

    template <typename TReturn, typename... TArgs>
    class WioFunction<TReturn(*)(TArgs...)> : public WioFunction<TReturn(TArgs...)>
    {
    public:
        using WioFunction<TReturn(TArgs...)>::WioFunction;
    };

    template <typename TReturn, typename... TArgs>
    class WioFunction<std::function<TReturn(TArgs...)>> : public WioFunction<TReturn(TArgs...)>
    {
    public:
        using WioFunction<TReturn(TArgs...)>::WioFunction;
    };

    namespace detail
    {
#if defined(_WIN32)
        using LibraryHandle = HMODULE;
#else
        using LibraryHandle = void*;
#endif

        template <typename>
        struct FunctionTraits;

        template <typename TReturn, typename... TArgs>
        struct FunctionTraits<TReturn(TArgs...)>
        {
            using ReturnType = TReturn;
            using ArgumentTuple = std::tuple<TArgs...>;
            using StdFunction = std::function<TReturn(TArgs...)>;
            static constexpr size_t Arity = sizeof...(TArgs);

            template <size_t Index>
            using Argument = std::tuple_element_t<Index, ArgumentTuple>;
        };

        template <typename TReturn, typename... TArgs>
        struct FunctionTraits<TReturn(*)(TArgs...)> : FunctionTraits<TReturn(TArgs...)>
        {
        };

        template <typename TReturn, typename... TArgs>
        struct FunctionTraits<std::function<TReturn(TArgs...)>> : FunctionTraits<TReturn(TArgs...)>
        {
        };

        template <typename T>
        using Decay = std::remove_cv_t<std::remove_reference_t<T>>;

        template <typename T>
        WioValue toWioValue(T&& value);

        template <typename T>
        T fromWioValue(const WioValue& value);

        const char* abiTypeName(WioAbiType type) noexcept;

        template <typename T>
        struct IsExplicitAbiInteger : std::false_type
        {
        };

        template <typename TStorage, WioAbiType TAbiType>
        struct IsExplicitAbiInteger<WioAbiInteger<TStorage, TAbiType>> : std::true_type
        {
            using Storage = TStorage;
            static constexpr WioAbiType AbiType = TAbiType;
        };

        inline FieldAccess toFieldAccess(const WioModuleAccessModifier accessModifier) noexcept
        {
            switch (accessModifier)
            {
            case WIO_MODULE_ACCESS_PUBLIC: return FieldAccess::Public;
            case WIO_MODULE_ACCESS_PROTECTED: return FieldAccess::Protected;
            case WIO_MODULE_ACCESS_PRIVATE: return FieldAccess::Private;
            default: return FieldAccess::Unknown;
            }
        }

        template <typename T>
        constexpr bool IsAbiScalarType =
            IsExplicitAbiInteger<Decay<T>>::value ||
            std::is_same_v<Decay<T>, bool> ||
            std::is_same_v<Decay<T>, char> ||
            std::is_same_v<Decay<T>, unsigned char> ||
            std::is_same_v<Decay<T>, std::byte> ||
            std::is_same_v<Decay<T>, std::intptr_t> ||
            std::is_same_v<Decay<T>, std::uintptr_t> ||
            std::is_floating_point_v<Decay<T>> ||
            std::is_integral_v<Decay<T>> ||
            std::is_enum_v<Decay<T>>;

        inline std::string dynamicLibraryErrorMessage()
        {
#if defined(_WIN32)
            const DWORD errorCode = GetLastError();
            if (errorCode == 0)
                return "Unknown Windows loader error.";

            LPSTR buffer = nullptr;
            const DWORD length = FormatMessageA(
                FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr,
                errorCode,
                MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                reinterpret_cast<LPSTR>(&buffer),
                0,
                nullptr
            );

            std::string result = length > 0 && buffer != nullptr ? std::string(buffer, length) : "Unknown Windows loader error.";
            if (buffer != nullptr)
                LocalFree(buffer);

            while (!result.empty() && (result.back() == '\r' || result.back() == '\n'))
                result.pop_back();

            return result;
#else
            const char* error = dlerror();
            return error != nullptr ? std::string(error) : "Unknown dynamic loader error.";
#endif
        }

        inline LibraryHandle openLibrary(const std::filesystem::path& path)
        {
#if defined(_WIN32)
            std::error_code error;
            auto absolute = std::filesystem::absolute(path, error);
            if (error)
            {
                SetLastError(ERROR_BAD_PATHNAME);
                return nullptr;
            }
            // The altered-search-path loader needs a native directory spelling
            // to locate private imports next to the DLL (not a slash-only path).
            absolute.make_preferred();
            DWORD previousMode = 0;
            const bool changed =
                SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &previousMode) != 0;
            const auto handle = LoadLibraryExW(absolute.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            const auto nativeError = GetLastError();
            if (changed)
                (void)SetThreadErrorMode(previousMode, nullptr);
            SetLastError(nativeError);
            return handle;
#else
            return dlopen(path.string().c_str(), RTLD_NOW);
#endif
        }

        inline void closeLibrary(LibraryHandle handle) noexcept
        {
            if (handle == nullptr)
                return;

#if defined(_WIN32)
            FreeLibrary(handle);
#else
            dlclose(handle);
#endif
        }

        template <typename TSymbol>
        TSymbol loadSymbol(LibraryHandle handle, const char* symbolName)
        {
#if defined(_WIN32)
            auto* rawSymbol = GetProcAddress(handle, symbolName);
#else
            dlerror();
            void* rawSymbol = dlsym(handle, symbolName);
#endif
            return reinterpret_cast<TSymbol>(rawSymbol);
        }

        template <typename T>
        constexpr bool AlwaysFalse = false;

        template <typename T>
        struct IsStdVector : std::false_type
        {
        };

        template <typename TElement, typename TAllocator>
        struct IsStdVector<std::vector<TElement, TAllocator>> : std::true_type
        {
            using Element = TElement;
        };

        template <typename T>
        struct IsStdArray : std::false_type
        {
        };

        template <typename TElement, std::size_t TExtent>
        struct IsStdArray<std::array<TElement, TExtent>> : std::true_type
        {
            using Element = TElement;
            static constexpr std::size_t Extent = TExtent;
        };

        template <typename T>
        struct IsStdTuple : std::false_type
        {
        };

        template <typename... TValues>
        struct IsStdTuple<std::tuple<TValues...>> : std::true_type
        {
            using Type = std::tuple<TValues...>;
            static constexpr std::size_t Size = sizeof...(TValues);
        };

        template <typename T>
        struct IsWioOption : std::false_type
        {
        };

        template <typename TValue>
        struct IsWioOption<WioOption<TValue>> : std::true_type
        {
            using Value = TValue;
        };

        template <typename T>
        struct IsWioResult : std::false_type
        {
        };

        template <typename TValue>
        struct IsWioResult<WioResult<TValue>> : std::true_type
        {
            using Value = TValue;
        };

        template <typename T>
        struct IsWioQueue : std::false_type
        {
        };

        template <typename TValue>
        struct IsWioQueue<WioQueue<TValue>> : std::true_type
        {
            using Value = TValue;
        };

        template <typename T>
        struct IsWioUnorderedSet : std::false_type
        {
        };

        template <typename TValue>
        struct IsWioUnorderedSet<WioUnorderedSet<TValue>> : std::true_type
        {
            using Value = TValue;
        };

        template <typename T>
        struct IsWioOrderedSet : std::false_type
        {
        };

        template <typename TValue>
        struct IsWioOrderedSet<WioOrderedSet<TValue>> : std::true_type
        {
            using Value = TValue;
        };

        template <typename T>
        struct IsStdUnorderedMap : std::false_type
        {
        };

        template <typename TKey, typename TValue, typename THash, typename TEqual, typename TAllocator>
        struct IsStdUnorderedMap<std::unordered_map<TKey, TValue, THash, TEqual, TAllocator>> : std::true_type
        {
            using Key = TKey;
            using Value = TValue;
        };

        template <typename T>
        struct IsStdMap : std::false_type
        {
        };

        template <typename TKey, typename TValue, typename TCompare, typename TAllocator>
        struct IsStdMap<std::map<TKey, TValue, TCompare, TAllocator>> : std::true_type
        {
            using Key = TKey;
            using Value = TValue;
        };

        template <typename T>
        struct IsStdFunction : std::false_type
        {
        };

        template <typename TReturn, typename... TArgs>
        struct IsStdFunction<std::function<TReturn(TArgs...)>> : std::true_type
        {
            using Signature = TReturn(TArgs...);
        };

        template <typename T>
        constexpr WioAbiType getAbiType()
        {
            using U = Decay<T>;

            if constexpr (IsExplicitAbiInteger<U>::value)
            {
                return IsExplicitAbiInteger<U>::AbiType;
            }
            else if constexpr (std::is_same_v<U, void>)
            {
                return WIO_ABI_VOID;
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                return WIO_ABI_BOOL;
            }
            else if constexpr (std::is_same_v<U, char>)
            {
                return WIO_ABI_CHAR;
            }
            else if constexpr (std::is_same_v<U, unsigned char>)
            {
                return WIO_ABI_UCHAR;
            }
            else if constexpr (std::is_same_v<U, std::byte>)
            {
                return WIO_ABI_BYTE;
            }
            else if constexpr (std::is_same_v<U, std::intptr_t>)
            {
                return WIO_ABI_ISIZE;
            }
            else if constexpr (std::is_same_v<U, std::uintptr_t>)
            {
                return WIO_ABI_USIZE;
            }
            else if constexpr (std::is_floating_point_v<U>)
            {
                if constexpr (sizeof(U) == sizeof(float))
                    return WIO_ABI_F32;
                else if constexpr (sizeof(U) == sizeof(double))
                    return WIO_ABI_F64;
            }
            else if constexpr (std::is_enum_v<U>)
            {
                return getAbiType<std::underlying_type_t<U>>();
            }
            else if constexpr (std::is_integral_v<U>)
            {
                if constexpr (std::is_same_v<U, signed char>)
                {
                    return WIO_ABI_I8;
                }
                else if constexpr (std::is_unsigned_v<U>)
                {
                    if constexpr (sizeof(U) == 1)
                        return WIO_ABI_U8;
                    else if constexpr (sizeof(U) == 2)
                        return WIO_ABI_U16;
                    else if constexpr (sizeof(U) == 4)
                        return WIO_ABI_U32;
                    else if constexpr (sizeof(U) == 8)
                        return WIO_ABI_U64;
                }
                else
                {
                    if constexpr (sizeof(U) == 1)
                        return WIO_ABI_I8;
                    else if constexpr (sizeof(U) == 2)
                        return WIO_ABI_I16;
                    else if constexpr (sizeof(U) == 4)
                        return WIO_ABI_I32;
                    else if constexpr (sizeof(U) == 8)
                        return WIO_ABI_I64;
                }
            }
            else
            {
                static_assert(AlwaysFalse<T>, "Unsupported Wio SDK ABI type.");
            }
        }

        inline const char* abiTypeName(WioAbiType type) noexcept
        {
            switch (type)
            {
            case WIO_ABI_UNKNOWN: return "unknown";
            case WIO_ABI_VOID: return "void";
            case WIO_ABI_BOOL: return "bool";
            case WIO_ABI_CHAR: return "char";
            case WIO_ABI_UCHAR: return "uchar";
            case WIO_ABI_BYTE: return "byte";
            case WIO_ABI_I8: return "i8";
            case WIO_ABI_I16: return "i16";
            case WIO_ABI_I32: return "i32";
            case WIO_ABI_I64: return "i64";
            case WIO_ABI_U8: return "u8";
            case WIO_ABI_U16: return "u16";
            case WIO_ABI_U32: return "u32";
            case WIO_ABI_U64: return "u64";
            case WIO_ABI_ISIZE: return "isize";
            case WIO_ABI_USIZE: return "usize";
            case WIO_ABI_F32: return "f32";
            case WIO_ABI_F64: return "f64";
            default: return "unknown";
            }
        }

        template <typename T>
        std::string hostFieldTypeName();

        template <typename TTuple, size_t... Indices>
        std::string hostTupleTypeName(std::index_sequence<Indices...>)
        {
            std::ostringstream message;
            message << "Tuple<";
            bool first = true;
            ((message << (std::exchange(first, false) ? "" : ", ")
                      << hostFieldTypeName<std::tuple_element_t<Indices, TTuple>>()), ...);
            message << ">";
            return message.str();
        }

        template <typename Signature, size_t... Indices>
        std::string hostFunctionTypeName(std::index_sequence<Indices...>)
        {
            using Traits = FunctionTraits<Signature>;

            std::ostringstream message;
            message << "fn(";
            bool first = true;
            ((message << (std::exchange(first, false) ? "" : ", ")
                      << hostFieldTypeName<typename Traits::template Argument<Indices>>()), ...);
            message << ") -> " << hostFieldTypeName<typename Traits::ReturnType>();
            return message.str();
        }

        template <typename T>
        std::string hostFieldTypeName()
        {
            using U = Decay<T>;

            if constexpr (std::is_same_v<U, void>)
            {
                return "void";
            }
            else if constexpr (std::is_same_v<U, wio::string>)
            {
                return "string";
            }
            else if constexpr (std::is_enum_v<U>)
            {
                return std::string("enum<") + abiTypeName(getAbiType<U>()) + ">";
            }
            else if constexpr (IsAbiScalarType<U>)
            {
                return std::string(abiTypeName(getAbiType<U>()));
            }
            else if constexpr (IsStdVector<U>::value)
            {
                return hostFieldTypeName<typename IsStdVector<U>::Element>() + "[]";
            }
            else if constexpr (IsStdArray<U>::value)
            {
                std::ostringstream message;
                message << "[" << hostFieldTypeName<typename IsStdArray<U>::Element>()
                        << "; " << IsStdArray<U>::Extent << "]";
                return message.str();
            }
            else if constexpr (IsWioOption<U>::value)
            {
                return "Option<" + hostFieldTypeName<typename IsWioOption<U>::Value>() + ">";
            }
            else if constexpr (IsStdTuple<U>::value)
            {
                return hostTupleTypeName<typename IsStdTuple<U>::Type>(
                    std::make_index_sequence<IsStdTuple<U>::Size>{}
                );
            }
            else if constexpr (std::is_same_v<U, WioSpanRange>)
            {
                return "Span";
            }
            else if constexpr (std::is_same_v<U, WioByteBuffer>)
            {
                return "ByteBuffer";
            }
            else if constexpr (IsWioResult<U>::value)
            {
                return "Result<" + hostFieldTypeName<typename IsWioResult<U>::Value>() + ">";
            }
            else if constexpr (std::is_same_v<U, WioUnit>)
            {
                return "ResultUnit";
            }
            else if constexpr (IsWioQueue<U>::value)
            {
                return "Queue<" + hostFieldTypeName<typename IsWioQueue<U>::Value>() + ">";
            }
            else if constexpr (IsWioUnorderedSet<U>::value)
            {
                return "UnorderedSet<" + hostFieldTypeName<typename IsWioUnorderedSet<U>::Value>() + ">";
            }
            else if constexpr (IsWioOrderedSet<U>::value)
            {
                return "OrderedSet<" + hostFieldTypeName<typename IsWioOrderedSet<U>::Value>() + ">";
            }
            else if constexpr (IsStdUnorderedMap<U>::value)
            {
                return "Dict<" + hostFieldTypeName<typename IsStdUnorderedMap<U>::Key>()
                    + ", " + hostFieldTypeName<typename IsStdUnorderedMap<U>::Value>() + ">";
            }
            else if constexpr (IsStdMap<U>::value)
            {
                return "Tree<" + hostFieldTypeName<typename IsStdMap<U>::Key>()
                    + ", " + hostFieldTypeName<typename IsStdMap<U>::Value>() + ">";
            }
            else if constexpr (IsStdFunction<U>::value)
            {
                return hostFunctionTypeName<typename IsStdFunction<U>::Signature>(
                    std::make_index_sequence<FunctionTraits<typename IsStdFunction<U>::Signature>::Arity>{}
                );
            }
            else
            {
                return "<unsupported host type>";
            }
        }

        inline std::string descriptorDisplayName(const TypeDescriptorView& type)
        {
            const auto displayName = type.name();
            if (!displayName.empty())
                return std::string(displayName);

            if (type.has_abi_type())
                return std::string(abiTypeName(type.abi_type()));

            return "<unknown>";
        }

        template <typename T>
        bool matchesTypeDescriptor(const TypeDescriptorView& type);

        template <typename TTuple, size_t... Indices>
        bool matchesTupleDescriptor(const TypeDescriptorView& type, std::index_sequence<Indices...>)
        {
            if (!type.is_tuple() || type.generic_argument_count() != sizeof...(Indices))
                return false;

            return (matchesTypeDescriptor<std::tuple_element_t<Indices, TTuple>>(
                type.generic_argument(static_cast<std::uint32_t>(Indices))) && ...);
        }

        template <typename Signature, size_t... Indices>
        bool matchesFunctionDescriptor(const TypeDescriptorView& type, std::index_sequence<Indices...>)
        {
            using Traits = FunctionTraits<Signature>;

            if (!type.is_function() ||
                !type.has_return_type() ||
                type.parameter_count() != static_cast<std::uint32_t>(Traits::Arity))
            {
                return false;
            }

            if (!matchesTypeDescriptor<typename Traits::ReturnType>(type.return_type()))
                return false;

            return (matchesTypeDescriptor<typename Traits::template Argument<Indices>>(type.parameter_type(static_cast<std::uint32_t>(Indices))) && ...);
        }

        template <typename T>
        bool matchesTypeDescriptor(const TypeDescriptorView& type)
        {
            using U = Decay<T>;

            if constexpr (std::is_same_v<U, void>)
            {
                return type.has_abi_type() && type.abi_type() == WIO_ABI_VOID;
            }
            else if constexpr (std::is_same_v<U, wio::string>)
            {
                return type.is_string();
            }
            else if constexpr (std::is_enum_v<U>)
            {
                return (type.is_enum() || type.is_flagset()) && type.abi_type() == getAbiType<U>();
            }
            else if constexpr (IsAbiScalarType<U>)
            {
                return type.is_primitive() && type.abi_type() == getAbiType<U>();
            }
            else if constexpr (IsStdVector<U>::value)
            {
                return type.is_dynamic_array() &&
                    type.has_element_type() &&
                    matchesTypeDescriptor<typename IsStdVector<U>::Element>(type.element_type());
            }
            else if constexpr (IsStdArray<U>::value)
            {
                return type.is_static_array() &&
                    type.static_extent() == IsStdArray<U>::Extent &&
                    type.has_element_type() &&
                    matchesTypeDescriptor<typename IsStdArray<U>::Element>(type.element_type());
            }
            else if constexpr (IsWioOption<U>::value)
            {
                return type.is_option() &&
                    type.generic_argument_count() == 1u &&
                    matchesTypeDescriptor<typename IsWioOption<U>::Value>(type.generic_argument(0u));
            }
            else if constexpr (IsStdTuple<U>::value)
            {
                return matchesTupleDescriptor<typename IsStdTuple<U>::Type>(
                    type,
                    std::make_index_sequence<IsStdTuple<U>::Size>{}
                );
            }
            else if constexpr (std::is_same_v<U, WioSpanRange>)
            {
                return type.is_span() && type.generic_argument_count() == 0u;
            }
            else if constexpr (std::is_same_v<U, WioByteBuffer>)
            {
                return type.is_byte_buffer() && type.generic_argument_count() == 0u;
            }
            else if constexpr (IsWioResult<U>::value)
            {
                return type.is_result() &&
                    type.generic_argument_count() == 1u &&
                    matchesTypeDescriptor<typename IsWioResult<U>::Value>(type.generic_argument(0u));
            }
            else if constexpr (std::is_same_v<U, WioUnit>)
            {
                return type.is_unit() && type.logical_name() == "std::ResultUnit";
            }
            else if constexpr (IsWioQueue<U>::value)
            {
                return type.is_queue() && type.generic_argument_count() == 1u &&
                    matchesTypeDescriptor<typename IsWioQueue<U>::Value>(type.generic_argument(0u));
            }
            else if constexpr (IsWioUnorderedSet<U>::value)
            {
                return type.is_unordered_set() && type.generic_argument_count() == 1u &&
                    matchesTypeDescriptor<typename IsWioUnorderedSet<U>::Value>(type.generic_argument(0u));
            }
            else if constexpr (IsWioOrderedSet<U>::value)
            {
                return type.is_ordered_set() && type.generic_argument_count() == 1u &&
                    matchesTypeDescriptor<typename IsWioOrderedSet<U>::Value>(type.generic_argument(0u));
            }
            else if constexpr (IsStdUnorderedMap<U>::value)
            {
                return type.is_dict() &&
                    type.has_key_type() &&
                    type.has_value_type() &&
                    matchesTypeDescriptor<typename IsStdUnorderedMap<U>::Key>(type.key_type()) &&
                    matchesTypeDescriptor<typename IsStdUnorderedMap<U>::Value>(type.value_type());
            }
            else if constexpr (IsStdMap<U>::value)
            {
                return type.is_tree() &&
                    type.has_key_type() &&
                    type.has_value_type() &&
                    matchesTypeDescriptor<typename IsStdMap<U>::Key>(type.key_type()) &&
                    matchesTypeDescriptor<typename IsStdMap<U>::Value>(type.value_type());
            }
            else if constexpr (IsStdFunction<U>::value)
            {
                return matchesFunctionDescriptor<typename IsStdFunction<U>::Signature>(
                    type,
                    std::make_index_sequence<FunctionTraits<typename IsStdFunction<U>::Signature>::Arity>{}
                );
            }
            else
            {
                return false;
            }
        }

        template <typename T>
        void validateFieldHostType(const WioModuleType* ownerType,
                                   const WioModuleField* fieldEntry,
                                   std::string_view fieldName,
                                   std::string_view bindingKind)
        {
            if (fieldEntry == nullptr)
                throw Error(ErrorCode::FieldNotFound, "Wio SDK expected a valid field descriptor.");

            const TypeDescriptorView exportedType(fieldEntry->typeDescriptor);
            if (matchesTypeDescriptor<T>(exportedType))
                return;

            std::ostringstream message;
            message << "Wio SDK host type mismatch for " << bindingKind << " field '" << fieldName << "'";
            if (ownerType != nullptr && ownerType->logicalName != nullptr)
                message << " on exported type '" << ownerType->logicalName << "'";
            message << ": field exports '" << descriptorDisplayName(exportedType)
                    << "' but host requested '" << hostFieldTypeName<T>() << "'.";
            throw Error(ErrorCode::SignatureMismatch, message.str());
        }

        inline const char* invokeStatusName(std::int32_t status) noexcept
        {
            switch (status)
            {
            case WIO_INVOKE_OK: return "ok";
            case WIO_INVOKE_EXPORT_NOT_FOUND: return "export_not_found";
            case WIO_INVOKE_BAD_ARGUMENTS: return "bad_arguments";
            case WIO_INVOKE_TYPE_MISMATCH: return "type_mismatch";
            case WIO_INVOKE_RESULT_REQUIRED: return "result_required";
            case WIO_INVOKE_NOT_CALLABLE: return "not_callable";
            default: return "unknown";
            }
        }

        template <typename T>
        WioValue toWioValue(T&& value)
        {
            using U = Decay<T>;

            WioValue result{};
            result.type = getAbiType<U>();

            if constexpr (IsExplicitAbiInteger<U>::value)
            {
                const auto raw = value.value();
                if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_UCHAR)
                    result.value.v_uchar = static_cast<unsigned char>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_BYTE)
                    result.value.v_byte = static_cast<std::uint8_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I8)
                    result.value.v_i8 = static_cast<std::int8_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I16)
                    result.value.v_i16 = static_cast<std::int16_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I32)
                    result.value.v_i32 = static_cast<std::int32_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I64)
                    result.value.v_i64 = static_cast<std::int64_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U8)
                    result.value.v_u8 = static_cast<std::uint8_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U16)
                    result.value.v_u16 = static_cast<std::uint16_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U32)
                    result.value.v_u32 = static_cast<std::uint32_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U64)
                    result.value.v_u64 = static_cast<std::uint64_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_ISIZE)
                    result.value.v_isize = static_cast<std::intptr_t>(raw);
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_USIZE)
                    result.value.v_usize = static_cast<std::uintptr_t>(raw);
                else
                    static_assert(AlwaysFalse<U>, "Unsupported explicit Wio ABI integer type.");
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                result.value.v_bool = value;
            }
            else if constexpr (std::is_same_v<U, char>)
            {
                result.value.v_char = value;
            }
            else if constexpr (std::is_same_v<U, unsigned char>)
            {
                result.value.v_uchar = value;
            }
            else if constexpr (std::is_same_v<U, std::byte>)
            {
                result.value.v_byte = std::to_integer<std::uint8_t>(value);
            }
            else if constexpr (std::is_same_v<U, std::intptr_t>)
            {
                result.value.v_isize = value;
            }
            else if constexpr (std::is_same_v<U, std::uintptr_t>)
            {
                result.value.v_usize = value;
            }
            else if constexpr (std::is_enum_v<U>)
            {
                return toWioValue(static_cast<std::underlying_type_t<U>>(value));
            }
            else if constexpr (std::is_floating_point_v<U>)
            {
                if constexpr (sizeof(U) == sizeof(float))
                    result.value.v_f32 = static_cast<float>(value);
                else
                    result.value.v_f64 = static_cast<double>(value);
            }
            else if constexpr (std::is_integral_v<U>)
            {
                if constexpr (std::is_same_v<U, signed char>)
                    result.value.v_i8 = static_cast<std::int8_t>(value);
                else if constexpr (std::is_unsigned_v<U>)
                {
                    if constexpr (sizeof(U) == 1)
                        result.value.v_u8 = static_cast<std::uint8_t>(value);
                    else if constexpr (sizeof(U) == 2)
                        result.value.v_u16 = static_cast<std::uint16_t>(value);
                    else if constexpr (sizeof(U) == 4)
                        result.value.v_u32 = static_cast<std::uint32_t>(value);
                    else
                        result.value.v_u64 = static_cast<std::uint64_t>(value);
                }
                else
                {
                    if constexpr (sizeof(U) == 1)
                        result.value.v_i8 = static_cast<std::int8_t>(value);
                    else if constexpr (sizeof(U) == 2)
                        result.value.v_i16 = static_cast<std::int16_t>(value);
                    else if constexpr (sizeof(U) == 4)
                        result.value.v_i32 = static_cast<std::int32_t>(value);
                    else
                        result.value.v_i64 = static_cast<std::int64_t>(value);
                }
            }

            return result;
        }

        template <typename T>
        T fromWioValue(const WioValue& value)
        {
            using U = Decay<T>;
            const WioAbiType expectedType = getAbiType<U>();
            if (value.type != expectedType)
            {
                std::ostringstream message;
                message << "Wio SDK type mismatch: expected '" << abiTypeName(expectedType)
                        << "' but received '" << abiTypeName(value.type) << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if constexpr (IsExplicitAbiInteger<U>::value)
            {
                using Storage = typename IsExplicitAbiInteger<U>::Storage;
                if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_UCHAR)
                    return U(static_cast<Storage>(value.value.v_uchar));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_BYTE)
                    return U(static_cast<Storage>(value.value.v_byte));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I8)
                    return U(static_cast<Storage>(value.value.v_i8));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I16)
                    return U(static_cast<Storage>(value.value.v_i16));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I32)
                    return U(static_cast<Storage>(value.value.v_i32));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_I64)
                    return U(static_cast<Storage>(value.value.v_i64));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U8)
                    return U(static_cast<Storage>(value.value.v_u8));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U16)
                    return U(static_cast<Storage>(value.value.v_u16));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U32)
                    return U(static_cast<Storage>(value.value.v_u32));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_U64)
                    return U(static_cast<Storage>(value.value.v_u64));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_ISIZE)
                    return U(static_cast<Storage>(value.value.v_isize));
                else if constexpr (IsExplicitAbiInteger<U>::AbiType == WIO_ABI_USIZE)
                    return U(static_cast<Storage>(value.value.v_usize));
                else
                    static_assert(AlwaysFalse<U>, "Unsupported explicit Wio ABI integer type.");
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                return static_cast<T>(value.value.v_bool);
            }
            else if constexpr (std::is_same_v<U, char>)
            {
                return static_cast<T>(value.value.v_char);
            }
            else if constexpr (std::is_same_v<U, unsigned char>)
            {
                return static_cast<T>(value.value.v_uchar);
            }
            else if constexpr (std::is_same_v<U, std::byte>)
            {
                return static_cast<T>(std::byte{ value.value.v_byte });
            }
            else if constexpr (std::is_same_v<U, std::intptr_t>)
            {
                return static_cast<T>(value.value.v_isize);
            }
            else if constexpr (std::is_same_v<U, std::uintptr_t>)
            {
                return static_cast<T>(value.value.v_usize);
            }
            else if constexpr (std::is_enum_v<U>)
            {
                return static_cast<T>(fromWioValue<std::underlying_type_t<U>>(value));
            }
            else if constexpr (std::is_floating_point_v<U>)
            {
                if constexpr (sizeof(U) == sizeof(float))
                    return static_cast<T>(value.value.v_f32);
                else
                    return static_cast<T>(value.value.v_f64);
            }
            else if constexpr (std::is_integral_v<U>)
            {
                if constexpr (std::is_same_v<U, signed char>)
                    return static_cast<T>(value.value.v_i8);
                else if constexpr (std::is_unsigned_v<U>)
                {
                    if constexpr (sizeof(U) == 1)
                        return static_cast<T>(value.value.v_u8);
                    else if constexpr (sizeof(U) == 2)
                        return static_cast<T>(value.value.v_u16);
                    else if constexpr (sizeof(U) == 4)
                        return static_cast<T>(value.value.v_u32);
                    else
                        return static_cast<T>(value.value.v_u64);
                }
                else
                {
                    if constexpr (sizeof(U) == 1)
                        return static_cast<T>(value.value.v_i8);
                    else if constexpr (sizeof(U) == 2)
                        return static_cast<T>(value.value.v_i16);
                    else if constexpr (sizeof(U) == 4)
                        return static_cast<T>(value.value.v_i32);
                    else
                        return static_cast<T>(value.value.v_i64);
                }
            }
        }

        template <typename Signature, size_t... Indices>
        void validateExportSignature(const WioModuleExport* exportEntry,
                                     std::string_view name,
                                     std::string_view bindingKind,
                                     std::index_sequence<Indices...>)
        {
            using Traits = FunctionTraits<Signature>;

            if (exportEntry == nullptr || exportEntry->invoke == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not resolve " << bindingKind << " '" << name << "'.";
                throw Error(ErrorCode::ExportNotFound, message.str());
            }

            constexpr std::uint32_t expectedCount = static_cast<std::uint32_t>(Traits::Arity);
            if (exportEntry->parameterCount != expectedCount)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " '" << name
                        << "': expected " << expectedCount << " parameters but module exports "
                        << exportEntry->parameterCount << ".";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            const WioAbiType expectedReturnType = getAbiType<typename Traits::ReturnType>();
            if (exportEntry->returnType != expectedReturnType)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " '" << name
                        << "': expected return type '" << abiTypeName(expectedReturnType)
                        << "' but module exports '" << abiTypeName(exportEntry->returnType) << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            const std::array<WioAbiType, Traits::Arity> expectedParameterTypes = {
                getAbiType<typename Traits::template Argument<Indices>>()...
            };

            for (size_t i = 0; i < expectedParameterTypes.size(); ++i)
            {
                const WioAbiType actualType = exportEntry->parameterTypes != nullptr
                    ? exportEntry->parameterTypes[i]
                    : WIO_ABI_UNKNOWN;

                if (actualType != expectedParameterTypes[i])
                {
                    std::ostringstream message;
                    message << "Wio SDK signature mismatch for " << bindingKind << " '" << name
                            << "': parameter " << i << " expected '" << abiTypeName(expectedParameterTypes[i])
                            << "' but module exports '" << abiTypeName(actualType) << "'.";
                    throw Error(ErrorCode::SignatureMismatch, message.str());
                }
            }
        }

        template <typename Signature>
        void validateExportSignature(const WioModuleExport* exportEntry,
                                     std::string_view name,
                                     std::string_view bindingKind)
        {
            using Traits = FunctionTraits<Signature>;
            validateExportSignature<Signature>(
                exportEntry,
                name,
                bindingKind,
                std::make_index_sequence<Traits::Arity>{}
            );
        }

        struct BindingState;
        void requireLiveBinding(const std::shared_ptr<BindingState>& state,
                                std::uint64_t expectedGeneration,
                                std::string_view bindingKind,
                                std::string_view bindingName);

        template <typename Signature, size_t... Indices>
        auto bindExport(const WioModuleExport* exportEntry,
                        std::string name,
                        std::string bindingKind,
                        std::index_sequence<Indices...>) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            validateExportSignature<Signature>(exportEntry, name, bindingKind);

            return typename Traits::StdFunction(
                [exportEntry, name = std::move(name), bindingKind = std::move(bindingKind)](typename Traits::template Argument<Indices>... args) -> typename Traits::ReturnType
                {
                    constexpr size_t argCount = Traits::Arity;
                    std::array<WioValue, argCount> wioArgs{ toWioValue(args)... };
                    WioValue result{};

                    const std::int32_t status = exportEntry->invoke(
                        argCount > 0 ? wioArgs.data() : nullptr,
                        static_cast<std::uint32_t>(argCount),
                        std::is_void_v<typename Traits::ReturnType> ? nullptr : &result
                    );

                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK invoke failure for " << bindingKind << " '" << name
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }

                    if constexpr (std::is_void_v<typename Traits::ReturnType>)
                    {
                        return;
                    }
                    else
                    {
                        return fromWioValue<typename Traits::ReturnType>(result);
                    }
                }
            );
        }

        template <typename Signature>
        auto bindExport(const WioModuleExport* exportEntry,
                        std::string name,
                        std::string bindingKind) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return bindExport<Signature>(
                exportEntry,
                std::move(name),
                std::move(bindingKind),
                std::make_index_sequence<Traits::Arity>{}
            );
        }

        template <typename Signature, size_t... Indices>
        auto bindExport(const WioModuleExport* exportEntry,
                        std::string name,
                        std::string bindingKind,
                        std::shared_ptr<BindingState> bindingState,
                        std::uint64_t bindingGeneration,
                        std::index_sequence<Indices...>) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            validateExportSignature<Signature>(exportEntry, name, bindingKind);

            return typename Traits::StdFunction(
                [exportEntry,
                 bindingState = std::move(bindingState),
                 bindingGeneration,
                 name = std::move(name),
                 bindingKind = std::move(bindingKind)](typename Traits::template Argument<Indices>... args) -> typename Traits::ReturnType
                {
                    requireLiveBinding(bindingState, bindingGeneration, bindingKind, name);

                    constexpr size_t argCount = Traits::Arity;
                    std::array<WioValue, argCount> wioArgs{ toWioValue(args)... };
                    WioValue result{};

                    const std::int32_t status = exportEntry->invoke(
                        argCount > 0 ? wioArgs.data() : nullptr,
                        static_cast<std::uint32_t>(argCount),
                        std::is_void_v<typename Traits::ReturnType> ? nullptr : &result
                    );

                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK invoke failure for " << bindingKind << " '" << name
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }

                    if constexpr (std::is_void_v<typename Traits::ReturnType>)
                    {
                        return;
                    }
                    else
                    {
                        return fromWioValue<typename Traits::ReturnType>(result);
                    }
                }
            );
        }

        template <typename Signature>
        auto bindExport(const WioModuleExport* exportEntry,
                        std::string name,
                        std::string bindingKind,
                        std::shared_ptr<BindingState> bindingState,
                        std::uint64_t bindingGeneration) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return bindExport<Signature>(
                exportEntry,
                std::move(name),
                std::move(bindingKind),
                std::move(bindingState),
                bindingGeneration,
                std::make_index_sequence<Traits::Arity>{}
            );
        }

        template <typename Signature, size_t... Indices>
        auto bindReloadable(std::function<typename FunctionTraits<Signature>::StdFunction(std::string_view)> resolver,
                            std::string name,
                            std::index_sequence<Indices...>) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return typename Traits::StdFunction(
                [resolver = std::move(resolver), name = std::move(name)](typename Traits::template Argument<Indices>... args) -> typename Traits::ReturnType
                {
                    auto callable = resolver(name);
                    if constexpr (std::is_void_v<typename Traits::ReturnType>)
                    {
                        callable(std::forward<typename Traits::template Argument<Indices>>(args)...);
                        return;
                    }
                    else
                    {
                        return callable(std::forward<typename Traits::template Argument<Indices>>(args)...);
                    }
                }
            );
        }

        template <typename Signature>
        auto bindReloadable(std::function<typename FunctionTraits<Signature>::StdFunction(std::string_view)> resolver,
                            std::string name) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return bindReloadable<Signature>(
                std::move(resolver),
                std::move(name),
                std::make_index_sequence<Traits::Arity>{}
            );
        }

        struct BindingState
        {
            const WioModuleApi* api = nullptr;
            std::uint64_t generation = 0;
            bool active = false;
            std::string ownerLabel{};
        };

        inline void publishBindingState(const std::shared_ptr<BindingState>& state,
                                        const WioModuleApi* api,
                                        std::string_view ownerLabel = {}) noexcept
        {
            if (!state)
                return;

            if (state->generation == 0 || !state->active || state->api != api)
                ++state->generation;

            state->api = api;
            state->active = api != nullptr;

            if (!ownerLabel.empty())
                state->ownerLabel = ownerLabel;
        }

        inline void retireBindingState(const std::shared_ptr<BindingState>& state) noexcept
        {
            if (!state)
                return;

            if (state->active || state->api != nullptr)
                ++state->generation;

            state->api = nullptr;
            state->active = false;
        }

        [[nodiscard]] inline std::uint64_t currentBindingGeneration(const std::shared_ptr<BindingState>& state) noexcept
        {
            return state ? state->generation : 0u;
        }

        [[nodiscard]] inline bool isBindingStale(const std::shared_ptr<BindingState>& state,
                                                 std::uint64_t expectedGeneration) noexcept
        {
            if (!state)
                return false;

            return !state->active || state->api == nullptr || state->generation != expectedGeneration;
        }

        [[noreturn]] inline void throwStaleBinding(std::string_view bindingKind,
                                                   std::string_view bindingName)
        {
            std::ostringstream message;
            message << "Wio SDK " << bindingKind;
            if (!bindingName.empty())
                message << " '" << bindingName << '\'';
            message << " is stale after module reload, unload, or close. Reacquire it from the current module generation before using it.";
            throw Error(ErrorCode::StaleBinding, message.str());
        }

        inline void requireLiveBinding(const std::shared_ptr<BindingState>& state,
                                       std::uint64_t expectedGeneration,
                                       std::string_view bindingKind,
                                       std::string_view bindingName)
        {
            if (isBindingStale(state, expectedGeneration))
                throwStaleBinding(bindingKind, bindingName);
        }

        [[nodiscard]] inline bool canDestroyThroughBinding(const std::shared_ptr<BindingState>& state,
                                                           std::uint64_t expectedGeneration) noexcept
        {
            return !isBindingStale(state, expectedGeneration);
        }

        inline bool hasText(const char* text) noexcept
        {
            return text != nullptr && text[0] != '\0';
        }

        [[noreturn]] inline void throwInvalidApiDescriptor(std::string_view context, const std::string& problem)
        {
            std::ostringstream message;
            message << "Wio SDK invalid module API descriptor";
            if (!context.empty())
                message << " for '" << context << '\'';
            message << ": " << problem;
            throw Error(ErrorCode::InvalidApiDescriptor, message.str());
        }

        inline bool hasCapability(const WioModuleApi* api, WioModuleCapability capability) noexcept
        {
            return api != nullptr && (api->capabilities & static_cast<std::uint32_t>(capability)) != 0u;
        }

        template <typename TEntry>
        bool isPointerInsideArray(const TEntry* pointer, const TEntry* base, std::uint32_t count) noexcept
        {
            if (pointer == nullptr || base == nullptr || count == 0u)
                return false;

            const auto begin = reinterpret_cast<std::uintptr_t>(base);
            const auto current = reinterpret_cast<std::uintptr_t>(pointer);
            const auto size = static_cast<std::uintptr_t>(sizeof(TEntry)) * static_cast<std::uintptr_t>(count);
            const auto end = begin + size;

            return current >= begin &&
                current < end &&
                ((current - begin) % static_cast<std::uintptr_t>(sizeof(TEntry)) == 0u);
        }

        inline void validateCapabilityContract(const WioModuleApi* api,
                                               WioModuleCapability capability,
                                               const void* functionPointer,
                                               std::string_view capabilityName,
                                               std::string_view context)
        {
            const bool enabled = hasCapability(api, capability);
            const bool available = functionPointer != nullptr;
            if (enabled == available)
                return;

            std::ostringstream problem;
            problem << capabilityName << " capability flag and function pointer are out of sync.";
            throwInvalidApiDescriptor(context, problem.str());
        }

        inline void validateTypeDescriptor(const WioModuleTypeDescriptor* descriptor,
                                           std::string_view context,
                                           std::unordered_set<const WioModuleTypeDescriptor*>& visited,
                                           const bool requireV2)
        {
            if (descriptor == nullptr)
                throwInvalidApiDescriptor(context, "Encountered a null type descriptor.");

            if (!visited.insert(descriptor).second)
                return;

            if (!hasText(descriptor->displayName))
                throwInvalidApiDescriptor(context, "A type descriptor is missing displayName.");

            if (descriptor->parameterCount > 0u && descriptor->parameterTypes == nullptr)
            {
                std::ostringstream problem;
                problem << "Type descriptor '" << descriptor->displayName << "' declares parameter types but does not provide a parameter type array.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (descriptor->genericArgumentCount > 0u && descriptor->genericArguments == nullptr)
            {
                std::ostringstream problem;
                problem << "Type descriptor '" << descriptor->displayName << "' declares generic arguments but does not provide a generic argument array.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (requireV2 && descriptor->stableTypeId == 0u)
            {
                std::ostringstream problem;
                problem << "Type descriptor '" << descriptor->displayName << "' is missing its stableTypeId.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (descriptor->stableTypeId != 0u && descriptor->stableTypeId != WioStableTypeId(descriptor->displayName))
            {
                std::ostringstream problem;
                problem << "Type descriptor '" << descriptor->displayName << "' reports an invalid stableTypeId.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            switch (descriptor->kind)
            {
            case WIO_MODULE_TYPE_DESC_PRIMITIVE:
                if (descriptor->abiType == WIO_ABI_UNKNOWN)
                {
                    std::ostringstream problem;
                    problem << "Primitive type descriptor '" << descriptor->displayName << "' must declare a concrete ABI type.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_STRING:
            case WIO_MODULE_TYPE_DESC_TEXT:
            case WIO_MODULE_TYPE_DESC_UNIT:
            case WIO_MODULE_TYPE_DESC_SPAN:
            case WIO_MODULE_TYPE_DESC_BYTE_BUFFER:
            case WIO_MODULE_TYPE_DESC_ANY:
                break;
            case WIO_MODULE_TYPE_DESC_OBJECT:
            case WIO_MODULE_TYPE_DESC_COMPONENT:
            case WIO_MODULE_TYPE_DESC_INTERFACE:
                if (!hasText(descriptor->logicalTypeName))
                {
                    std::ostringstream problem;
                    problem << "Type descriptor '" << descriptor->displayName << "' must declare logicalTypeName for exported object/component types.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_NULLABLE:
            case WIO_MODULE_TYPE_DESC_ASYNC_TASK:
                if (descriptor->elementType == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Type descriptor '" << descriptor->displayName << "' is missing its value type.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_OPTION:
            case WIO_MODULE_TYPE_DESC_QUEUE:
            case WIO_MODULE_TYPE_DESC_UNORDERED_SET:
            case WIO_MODULE_TYPE_DESC_ORDERED_SET:
            case WIO_MODULE_TYPE_DESC_BOX:
                if (descriptor->genericArgumentCount != 1u)
                {
                    std::ostringstream problem;
                    problem << "Type descriptor '" << descriptor->displayName << "' must expose exactly one generic argument.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_RESULT:
                if (descriptor->genericArgumentCount != 1u)
                {
                    std::ostringstream problem;
                    problem << "Result descriptor '" << descriptor->displayName << "' must expose its success type argument.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_TUPLE:
                break;
            case WIO_MODULE_TYPE_DESC_CONST_VALUE:
                if (descriptor->constValueType == nullptr || descriptor->constValue == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Const-generic descriptor '" << descriptor->displayName
                            << "' must expose its declared value type and canonical value.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_GENERIC_INSTANCE:
                if (!hasText(descriptor->logicalTypeName) || descriptor->genericArgumentCount == 0u)
                {
                    std::ostringstream problem;
                    problem << "Generic descriptor '" << descriptor->displayName << "' must expose logicalTypeName and concrete arguments.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_DYNAMIC_ARRAY:
                if (descriptor->elementType == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Dynamic array type descriptor '" << descriptor->displayName << "' is missing elementType.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_STATIC_ARRAY:
                if (descriptor->elementType == nullptr || descriptor->staticArraySize == 0u)
                {
                    std::ostringstream problem;
                    problem << "Static array type descriptor '" << descriptor->displayName << "' must declare elementType and a non-zero staticArraySize.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_DICT:
            case WIO_MODULE_TYPE_DESC_TREE:
                if (descriptor->keyType == nullptr || descriptor->valueType == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Associative container type descriptor '" << descriptor->displayName << "' must declare keyType and valueType.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_FUNCTION:
                if (descriptor->returnType == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Function type descriptor '" << descriptor->displayName << "' is missing returnType.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_ENUM:
            case WIO_MODULE_TYPE_DESC_FLAGSET:
                if (!TypeDescriptorView(descriptor).is_integer())
                {
                    std::ostringstream problem;
                    problem << "Enum-like type descriptor '" << descriptor->displayName << "' must use an integer ABI type.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                if (descriptor->enumMemberCount > 0u && descriptor->enumMembers == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Enum-like type descriptor '" << descriptor->displayName << "' declares members but does not provide enumMembers.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
                break;
            case WIO_MODULE_TYPE_DESC_OPAQUE:
                break;
            case WIO_MODULE_TYPE_DESC_UNKNOWN:
            default:
            {
                std::ostringstream problem;
                problem << "Type descriptor '" << descriptor->displayName << "' uses an unsupported descriptor kind.";
                throwInvalidApiDescriptor(context, problem.str());
            }
            }

            if (descriptor->elementType != nullptr)
                validateTypeDescriptor(descriptor->elementType, context, visited, requireV2);
            if (descriptor->keyType != nullptr)
                validateTypeDescriptor(descriptor->keyType, context, visited, requireV2);
            if (descriptor->valueType != nullptr)
                validateTypeDescriptor(descriptor->valueType, context, visited, requireV2);
            if (descriptor->returnType != nullptr)
                validateTypeDescriptor(descriptor->returnType, context, visited, requireV2);
            if (descriptor->constValueType != nullptr)
                validateTypeDescriptor(descriptor->constValueType, context, visited, requireV2);

            for (std::uint32_t parameterIndex = 0; parameterIndex < descriptor->parameterCount; ++parameterIndex)
                validateTypeDescriptor(descriptor->parameterTypes[parameterIndex], context, visited, requireV2);
            for (std::uint32_t argumentIndex = 0; argumentIndex < descriptor->genericArgumentCount; ++argumentIndex)
                validateTypeDescriptor(descriptor->genericArguments[argumentIndex], context, visited, requireV2);
        }

        inline void validateExportPointerOwnership(const WioModuleApi* api,
                                                   const WioModuleExport* exportEntry,
                                                   std::string_view context,
                                                   std::string_view ownerKind,
                                                   std::string_view ownerName)
        {
            if (isPointerInsideArray(exportEntry, api != nullptr ? api->exports : nullptr, api != nullptr ? api->exportCount : 0u))
                return;

            std::ostringstream problem;
            problem << ownerKind << " '" << ownerName << "' points to an export outside the module export table.";
            throwInvalidApiDescriptor(context, problem.str());
        }

        inline void validateExportEntryShape(const WioModuleExport& exportEntry,
                                             std::string_view context)
        {
            if (!hasText(exportEntry.logicalName))
                throwInvalidApiDescriptor(context, "An export entry is missing logicalName.");

            if (!hasText(exportEntry.symbolName))
            {
                std::ostringstream problem;
                problem << "Export '" << exportEntry.logicalName << "' is missing symbolName.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry.parameterCount > 0u && exportEntry.parameterTypes == nullptr)
            {
                std::ostringstream problem;
                problem << "Export '" << exportEntry.logicalName << "' declares parameters but does not provide parameterTypes.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry.invoke == nullptr && exportEntry.rawFunction == nullptr)
            {
                std::ostringstream problem;
                problem << "Export '" << exportEntry.logicalName << "' does not expose an invoke bridge or a raw host bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }
        }

        inline std::string formatDescriptorOwner(std::string_view ownerKind,
                                                 std::string_view ownerName)
        {
            std::ostringstream label;
            label << ownerKind;
            if (!ownerName.empty())
                label << " '" << ownerName << '\'';
            return label.str();
        }

        inline void validateExactExportContract(const WioModuleExport* exportEntry,
                                                std::string_view context,
                                                std::string_view ownerKind,
                                                std::string_view ownerName,
                                                WioAbiType expectedReturnType,
                                                std::uint32_t expectedParameterCount,
                                                const WioAbiType* expectedParameterTypes,
                                                bool requireInvoke,
                                                bool requireRaw)
        {
            const std::string ownerLabel = formatDescriptorOwner(ownerKind, ownerName);
            if (exportEntry == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " is missing its export bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            validateExportEntryShape(*exportEntry, context);

            if (requireInvoke && exportEntry->invoke == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " requires an invoke bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (requireRaw && exportEntry->rawFunction == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " requires a raw host bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry->returnType != expectedReturnType)
            {
                std::ostringstream problem;
                problem << ownerLabel << " must return '" << abiTypeName(expectedReturnType)
                        << "' but exports '" << abiTypeName(exportEntry->returnType) << "'.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry->parameterCount != expectedParameterCount)
            {
                std::ostringstream problem;
                problem << ownerLabel << " must declare " << expectedParameterCount
                        << " parameter(s) but exports " << exportEntry->parameterCount << '.';
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (expectedParameterCount > 0u && exportEntry->parameterTypes == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " does not provide parameterTypes.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            for (std::uint32_t parameterIndex = 0; parameterIndex < expectedParameterCount; ++parameterIndex)
            {
                if (exportEntry->parameterTypes[parameterIndex] != expectedParameterTypes[parameterIndex])
                {
                    std::ostringstream problem;
                    problem << ownerLabel << " parameter " << parameterIndex
                            << " must be '" << abiTypeName(expectedParameterTypes[parameterIndex])
                            << "' but exports '" << abiTypeName(exportEntry->parameterTypes[parameterIndex]) << "'.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
            }
        }

        inline void validateConcreteAbiExportContract(const WioModuleExport* exportEntry,
                                                      std::string_view context,
                                                      std::string_view ownerKind,
                                                      std::string_view ownerName,
                                                      WioAbiType expectedReturnType,
                                                      bool requireInvoke,
                                                      bool requireRaw,
                                                      std::uint32_t expectedLeadingParameterCount = 0u,
                                                      const WioAbiType* expectedLeadingParameterTypes = nullptr)
        {
            const std::string ownerLabel = formatDescriptorOwner(ownerKind, ownerName);
            if (exportEntry == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " is missing its export bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            validateExportEntryShape(*exportEntry, context);

            if (requireInvoke && exportEntry->invoke == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " requires an invoke bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (requireRaw && exportEntry->rawFunction == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " requires a raw host bridge.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry->returnType != expectedReturnType)
            {
                std::ostringstream problem;
                problem << ownerLabel << " must return '" << abiTypeName(expectedReturnType)
                        << "' but exports '" << abiTypeName(exportEntry->returnType) << "'.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (expectedLeadingParameterCount > exportEntry->parameterCount)
            {
                std::ostringstream problem;
                problem << ownerLabel << " must declare at least " << expectedLeadingParameterCount
                        << " parameter(s) but exports " << exportEntry->parameterCount << '.';
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (exportEntry->parameterCount > 0u && exportEntry->parameterTypes == nullptr)
            {
                std::ostringstream problem;
                problem << ownerLabel << " does not provide parameterTypes.";
                throwInvalidApiDescriptor(context, problem.str());
            }

            for (std::uint32_t parameterIndex = 0; parameterIndex < exportEntry->parameterCount; ++parameterIndex)
            {
                const WioAbiType parameterType = exportEntry->parameterTypes[parameterIndex];
                if (parameterType == WIO_ABI_UNKNOWN)
                {
                    std::ostringstream problem;
                    problem << ownerLabel << " parameter " << parameterIndex
                            << " must use a concrete ABI type.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                if (parameterIndex < expectedLeadingParameterCount &&
                    parameterType != expectedLeadingParameterTypes[parameterIndex])
                {
                    std::ostringstream problem;
                    problem << ownerLabel << " parameter " << parameterIndex
                            << " must be '" << abiTypeName(expectedLeadingParameterTypes[parameterIndex])
                            << "' but exports '" << abiTypeName(parameterType) << "'.";
                    throwInvalidApiDescriptor(context, problem.str());
                }
            }
        }

        inline void validateModuleApi(const WioModuleApi* api,
                                      std::string_view context = {})
        {
            if (api == nullptr)
                throw Error(ErrorCode::ApiUnavailable, "Wio SDK expected a valid module API pointer.");

            if (api->descriptorVersion != WIO_MODULE_API_DESCRIPTOR_VERSION)
            {
                std::ostringstream problem;
                problem << "descriptor version mismatch: expected " << WIO_MODULE_API_DESCRIPTOR_VERSION
                        << " but module reports " << api->descriptorVersion << '.';
                throwInvalidApiDescriptor(context, problem.str());
            }

            if (api->exportCount > 0u && api->exports == nullptr)
                throwInvalidApiDescriptor(context, "exportCount is non-zero but exports is null.");
            if (api->commandCount > 0u && api->commands == nullptr)
                throwInvalidApiDescriptor(context, "commandCount is non-zero but commands is null.");
            if (api->eventHookCount > 0u && api->eventHooks == nullptr)
                throwInvalidApiDescriptor(context, "eventHookCount is non-zero but eventHooks is null.");
            if (api->typeCount > 0u && api->types == nullptr)
                throwInvalidApiDescriptor(context, "typeCount is non-zero but types is null.");
            if (api->asyncExportCount > 0u && api->asyncExports == nullptr)
                throwInvalidApiDescriptor(context, "asyncExportCount is non-zero but asyncExports is null.");

            if (hasCapability(api, WIO_MODULE_CAP_PRODUCT_VERSION))
            {
                if (api->descriptorSize < sizeof(WioModuleApi))
                    throwInvalidApiDescriptor(context, "product-version capability requires a complete WioModuleApi descriptorSize.");

                if (api->productVersion.major != WIO_SDK_VERSION_MAJOR ||
                    api->productVersion.minor != WIO_SDK_VERSION_MINOR ||
                    api->productVersion.patch != WIO_SDK_VERSION_PATCH)
                {
                    std::ostringstream problem;
                    problem << "product version mismatch: SDK is " << WIO_SDK_VERSION_STRING
                            << " but module reports " << api->productVersion.major << '.'
                            << api->productVersion.minor << '.' << api->productVersion.patch << '.';
                    throwInvalidApiDescriptor(context, problem.str());
                }
            }

            if (hasCapability(api, WIO_MODULE_CAP_TYPE_METADATA_V2) && api->descriptorSize < sizeof(WioModuleApi))
                throwInvalidApiDescriptor(context, "type-metadata-v2 capability requires a complete WioModuleApi descriptorSize.");
            if (hasCapability(api, WIO_MODULE_CAP_ATTRIBUTE_METADATA_V1) && api->descriptorSize < sizeof(WioModuleApi))
                throwInvalidApiDescriptor(context, "attribute-metadata-v1 capability requires a complete WioModuleApi descriptorSize.");
            if (hasCapability(api, WIO_MODULE_CAP_APPLICATION_HOST_V1) && api->descriptorSize < sizeof(WioModuleApi))
                throwInvalidApiDescriptor(context, "application-host-v1 capability requires a complete WioModuleApi descriptorSize.");
            if (hasCapability(api, WIO_MODULE_CAP_ASYNC_TASK_HOST_V1) && api->descriptorSize < sizeof(WioModuleApi))
                throwInvalidApiDescriptor(context, "async-task-host-v1 capability requires a complete WioModuleApi descriptorSize.");

            auto validateAttributes = [&](const WioModuleAttributeDescriptor* attributes,
                                          const std::uint32_t count,
                                          const std::string_view owner)
            {
                if (count > 0u && attributes == nullptr)
                    throwInvalidApiDescriptor(context, std::string(owner) + " has a non-zero attributeCount but null attributes.");
                for (std::uint32_t index = 0u; index < count; ++index)
                {
                    const auto& attribute = attributes[index];
                    if (!hasText(attribute.canonicalName) || attribute.argumentText == nullptr)
                        throwInvalidApiDescriptor(context, std::string(owner) + " has an incomplete attribute descriptor.");
                    if (attribute.processorCount > 0u && attribute.processors == nullptr)
                        throwInvalidApiDescriptor(context, std::string(owner) + " has a null attribute processor table.");
                    for (std::uint32_t processorIndex = 0u; processorIndex < attribute.processorCount; ++processorIndex)
                    {
                        const auto& processor = attribute.processors[processorIndex];
                        if (!hasText(processor.canonicalTypeName) || processor.hookMode == nullptr)
                            throwInvalidApiDescriptor(context, std::string(owner) + " has an incomplete attribute processor descriptor.");
                    }
                }
            };

            validateCapabilityContract(api, WIO_MODULE_CAP_API_VERSION, reinterpret_cast<const void*>(api->apiVersion), "@ModuleApiVersion", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_LOAD, reinterpret_cast<const void*>(api->load), "@ModuleLoad", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_UPDATE, reinterpret_cast<const void*>(api->update), "@ModuleUpdate", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_UNLOAD, reinterpret_cast<const void*>(api->unload), "@ModuleUnload", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_SAVE_STATE, reinterpret_cast<const void*>(api->saveState), "@ModuleSaveState", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_RESTORE_STATE, reinterpret_cast<const void*>(api->restoreState), "@ModuleRestoreState", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_APPLICATION_HOST_V1,
                reinterpret_cast<const void*>(api->application), "application host", context);
            validateCapabilityContract(api, WIO_MODULE_CAP_ASYNC_TASK_HOST_V1,
                reinterpret_cast<const void*>(api->asyncHost), "async task host", context);

            if (api->application != nullptr)
            {
                const WioApplicationDescriptor& application = *api->application;
                if (!hasText(application.logicalName))
                    throwInvalidApiDescriptor(context, "Application host descriptor is missing logicalName.");
                if (application.stateSize == 0u || application.stateAlignment < alignof(void*) ||
                    (application.stateAlignment & (application.stateAlignment - 1u)) != 0u)
                    throwInvalidApiDescriptor(context, "Application host descriptor has an invalid state size or alignment.");
                if ((application.flags & WIO_APPLICATION_HOST_OWNS_STORAGE) == 0u ||
                    (application.flags & WIO_APPLICATION_MAIN_THREAD_AFFINE) == 0u)
                    throwInvalidApiDescriptor(context, "Application host descriptor must declare host-owned storage and main-thread affinity.");
                if (application.construct == nullptr || application.start == nullptr ||
                    application.update == nullptr || application.requestExit == nullptr ||
                    application.close == nullptr || application.destroy == nullptr ||
                    application.exitRequested == nullptr || application.exitCode == nullptr ||
                    application.pumpMain == nullptr || application.lastError == nullptr)
                    throwInvalidApiDescriptor(context, "Application host descriptor is missing a required operation.");
            }

            if (api->asyncHost != nullptr)
            {
                if (api->asyncHost->bindMain == nullptr || api->asyncHost->pumpMain == nullptr ||
                    api->asyncHost->pendingMain == nullptr || api->asyncHost->requestShutdown == nullptr)
                    throwInvalidApiDescriptor(context, "Async host descriptor is missing a required operation.");
            }

            for (std::uint32_t asyncIndex = 0u; asyncIndex < api->asyncExportCount; ++asyncIndex)
            {
                const WioModuleAsyncExport& asyncExport = api->asyncExports[asyncIndex];
                if (!hasText(asyncExport.logicalName) || asyncExport.invoke == nullptr)
                    throwInvalidApiDescriptor(context, "Async export descriptor is incomplete.");
                if (asyncExport.resultType == WIO_ABI_UNKNOWN)
                    throwInvalidApiDescriptor(context, "Async export result type must use a stable ABI scalar.");
                if (asyncExport.parameterCount > 0u && asyncExport.parameterTypes == nullptr)
                    throwInvalidApiDescriptor(context, "Async export parameterTypes is null.");
                for (std::uint32_t parameterIndex = 0u; parameterIndex < asyncExport.parameterCount; ++parameterIndex)
                {
                    if (asyncExport.parameterTypes[parameterIndex] == WIO_ABI_UNKNOWN)
                        throwInvalidApiDescriptor(context, "Async export parameter type must use a stable ABI scalar.");
                }
            }

            for (std::uint32_t exportIndex = 0; exportIndex < api->exportCount; ++exportIndex)
            {
                validateExportEntryShape(api->exports[exportIndex], context);
                if (hasCapability(api, WIO_MODULE_CAP_ATTRIBUTE_METADATA_V1))
                    validateAttributes(api->exports[exportIndex].attributes, api->exports[exportIndex].attributeCount, "An export");
            }

            std::unordered_set<std::string> commandNames;
            for (std::uint32_t commandIndex = 0; commandIndex < api->commandCount; ++commandIndex)
            {
                const WioModuleCommand& commandEntry = api->commands[commandIndex];
                if (!hasText(commandEntry.commandName))
                    throwInvalidApiDescriptor(context, "A command entry is missing commandName.");

                if (!commandNames.insert(commandEntry.commandName).second)
                {
                    std::ostringstream problem;
                    problem << "Command '" << commandEntry.commandName << "' is declared more than once.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                validateExportPointerOwnership(api, commandEntry.exportEntry, context, "Command", commandEntry.commandName);
            }

            std::unordered_set<std::string> hookNames;
            for (std::uint32_t hookIndex = 0; hookIndex < api->eventHookCount; ++hookIndex)
            {
                const WioModuleEventHook& hookEntry = api->eventHooks[hookIndex];
                if (!hasText(hookEntry.hookName) || !hasText(hookEntry.eventName))
                    throwInvalidApiDescriptor(context, "An event hook entry is missing hookName or eventName.");

                if (!hookNames.insert(hookEntry.hookName).second)
                {
                    std::ostringstream problem;
                    problem << "Event hook '" << hookEntry.hookName << "' is declared more than once.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                validateExportPointerOwnership(api, hookEntry.exportEntry, context, "Event hook", hookEntry.hookName);
            }

            std::unordered_set<std::string> typeNames;
            std::unordered_set<const WioModuleTypeDescriptor*> visitedDescriptors;
            for (std::uint32_t typeIndex = 0; typeIndex < api->typeCount; ++typeIndex)
            {
                const WioModuleType& typeEntry = api->types[typeIndex];
                if (hasCapability(api, WIO_MODULE_CAP_ATTRIBUTE_METADATA_V1))
                {
                    validateAttributes(typeEntry.attributes, typeEntry.attributeCount, "A type");
                    for (std::uint32_t fieldIndex = 0; fieldIndex < typeEntry.fieldCount; ++fieldIndex)
                        validateAttributes(typeEntry.fields[fieldIndex].attributes, typeEntry.fields[fieldIndex].attributeCount, "A field");
                    for (std::uint32_t methodIndex = 0; methodIndex < typeEntry.methodCount; ++methodIndex)
                        validateAttributes(typeEntry.methods[methodIndex].attributes, typeEntry.methods[methodIndex].attributeCount, "A method");
                }
                if (!hasText(typeEntry.logicalName) || !hasText(typeEntry.symbolName))
                    throwInvalidApiDescriptor(context, "An exported type entry is missing logicalName or symbolName.");

                if (!typeNames.insert(typeEntry.logicalName).second)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName << "' is declared more than once.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                if (typeEntry.kind != WIO_MODULE_TYPE_OBJECT && typeEntry.kind != WIO_MODULE_TYPE_COMPONENT)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName << "' uses an unsupported type kind.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                const WioAbiType handleParameter[] = { WIO_ABI_USIZE };
                if (typeEntry.createExport != nullptr)
                {
                    validateExportPointerOwnership(api, typeEntry.createExport, context, "Type constructor", typeEntry.logicalName);
                    validateExactExportContract(
                        typeEntry.createExport,
                        context,
                        "Type default constructor",
                        typeEntry.logicalName,
                        WIO_ABI_USIZE,
                        0u,
                        nullptr,
                        true,
                        false
                    );
                }

                validateExportPointerOwnership(api, typeEntry.destroyExport, context, "Type destructor", typeEntry.logicalName);
                validateExactExportContract(
                    typeEntry.destroyExport,
                    context,
                    "Type destructor",
                    typeEntry.logicalName,
                    WIO_ABI_VOID,
                    1u,
                    handleParameter,
                    true,
                    false
                );

                if (typeEntry.constructorCount > 0u && typeEntry.constructors == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName << "' has constructorCount but no constructor table.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                bool sawDefaultConstructor = false;
                for (std::uint32_t constructorIndex = 0; constructorIndex < typeEntry.constructorCount; ++constructorIndex)
                {
                    const WioModuleExport* constructorExport = typeEntry.constructors[constructorIndex].exportEntry;
                    validateExportPointerOwnership(api, constructorExport, context, "Type constructor", typeEntry.logicalName);
                    validateConcreteAbiExportContract(
                        constructorExport,
                        context,
                        "Type constructor",
                        typeEntry.logicalName,
                        WIO_ABI_USIZE,
                        true,
                        false
                    );

                    if (constructorExport != nullptr && constructorExport->parameterCount == 0u)
                    {
                        sawDefaultConstructor = true;
                        if (typeEntry.createExport != nullptr && constructorExport != typeEntry.createExport)
                        {
                            std::ostringstream problem;
                            problem << "Type default constructor '" << typeEntry.logicalName
                                    << "' must reuse the same export entry referenced by createExport.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }
                    }
                }

                if (typeEntry.createExport != nullptr && !sawDefaultConstructor)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName
                            << "' provides createExport but does not expose a matching zero-argument constructor entry.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                if (typeEntry.fieldCount > 0u && typeEntry.fields == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName << "' has fieldCount but no field table.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                std::unordered_set<std::string> fieldNames;
                for (std::uint32_t fieldIndex = 0; fieldIndex < typeEntry.fieldCount; ++fieldIndex)
                {
                    const WioModuleField& fieldEntry = typeEntry.fields[fieldIndex];
                    if (!hasText(fieldEntry.fieldName))
                    {
                        std::ostringstream problem;
                        problem << "Exported type '" << typeEntry.logicalName << "' contains a field with no fieldName.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if (!fieldNames.insert(fieldEntry.fieldName).second)
                    {
                        std::ostringstream problem;
                        problem << "Exported type '" << typeEntry.logicalName << "' declares field '" << fieldEntry.fieldName << "' more than once.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if (fieldEntry.typeDescriptor == nullptr)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' is missing a type descriptor.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    validateTypeDescriptor(
                        fieldEntry.typeDescriptor,
                        context,
                        visitedDescriptors,
                        hasCapability(api, WIO_MODULE_CAP_TYPE_METADATA_V2));

                    if (fieldEntry.accessModifier == WIO_MODULE_ACCESS_UNKNOWN)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                << "' is missing access modifier metadata.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    const std::uint32_t allowedFlags = WIO_MODULE_FIELD_READABLE | WIO_MODULE_FIELD_WRITABLE | WIO_MODULE_FIELD_READONLY;
                    if ((fieldEntry.flags & ~allowedFlags) != 0u)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' uses unknown field flags.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if ((fieldEntry.flags & WIO_MODULE_FIELD_READONLY) != 0u &&
                        (fieldEntry.flags & WIO_MODULE_FIELD_WRITABLE) != 0u)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' is marked both read-only and writable.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if ((fieldEntry.flags & WIO_MODULE_FIELD_READABLE) != 0u)
                        validateExportPointerOwnership(api, fieldEntry.getterExport, context, "Field getter", fieldEntry.fieldName);
                    else if (fieldEntry.getterExport != nullptr)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' provides a getter export without the readable flag.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if ((fieldEntry.flags & WIO_MODULE_FIELD_WRITABLE) != 0u)
                        validateExportPointerOwnership(api, fieldEntry.setterExport, context, "Field setter", fieldEntry.fieldName);
                    else if (fieldEntry.setterExport != nullptr)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' provides a setter export without the writable flag.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    const TypeDescriptorView fieldType(fieldEntry.typeDescriptor);
                    if (fieldType.is_primitive() || fieldType.is_enum() || fieldType.is_flagset())
                    {
                        if (fieldEntry.fieldType == WIO_ABI_UNKNOWN || fieldEntry.fieldType != fieldType.abi_type())
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' has a scalar descriptor/ABI mismatch.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }
                    }
                    else if (fieldEntry.fieldType != WIO_ABI_UNKNOWN)
                    {
                        std::ostringstream problem;
                        problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName << "' must use WIO_ABI_UNKNOWN for non-primitive field metadata.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    if (fieldType.is_object() || fieldType.is_component())
                    {
                        if (!hasText(fieldEntry.typeDescriptor->logicalTypeName))
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                    << "' is missing nested logical type metadata.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }

                        const WioModuleType* nestedType = WioFindModuleType(api, fieldEntry.typeDescriptor->logicalTypeName);
                        if (nestedType == nullptr)
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                    << "' refers to unknown exported type '" << fieldEntry.typeDescriptor->logicalTypeName << "'.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }

                        const WioModuleTypeKind expectedNestedKind = fieldType.is_object()
                            ? WIO_MODULE_TYPE_OBJECT
                            : WIO_MODULE_TYPE_COMPONENT;
                        if (nestedType->kind != expectedNestedKind)
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                    << "' points to exported type '" << fieldEntry.typeDescriptor->logicalTypeName
                                    << "' with the wrong type kind.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }
                    }

                    const WioAbiType fieldGetterParameters[] = { WIO_ABI_USIZE };
                    const WioAbiType fieldSetterPrimitiveParameters[] = { WIO_ABI_USIZE, fieldEntry.fieldType };
                    const WioAbiType fieldSetterHandleParameters[] = { WIO_ABI_USIZE, WIO_ABI_USIZE };
                    const WioAbiType fieldSetterOpaqueParameters[] = { WIO_ABI_USIZE, WIO_ABI_UNKNOWN };

                    if ((fieldEntry.flags & WIO_MODULE_FIELD_READABLE) != 0u)
                    {
                        if (fieldType.is_primitive() || fieldType.is_enum() || fieldType.is_flagset())
                        {
                            validateExactExportContract(fieldEntry.getterExport, context, "Field getter", fieldEntry.fieldName, fieldEntry.fieldType, 1u, fieldGetterParameters, true, false);
                        }
                        else if (fieldType.is_object() || fieldType.is_component())
                        {
                            validateExactExportContract(fieldEntry.getterExport, context, "Field getter", fieldEntry.fieldName, WIO_ABI_USIZE, 1u, fieldGetterParameters, true, false);
                        }
                        else if (fieldType.is_string() || fieldType.is_text() || fieldType.is_dynamic_array() || fieldType.is_static_array() ||
                                 fieldType.is_dict() || fieldType.is_tree() || fieldType.is_function() ||
                                 fieldType.is_option() || fieldType.is_result() || fieldType.is_unit() ||
                                 fieldType.is_queue() || fieldType.is_unordered_set() || fieldType.is_ordered_set())
                        {
                            validateExactExportContract(fieldEntry.getterExport, context, "Field getter", fieldEntry.fieldName, WIO_ABI_UNKNOWN, 1u, fieldGetterParameters, false, true);
                        }
                    }

                    if ((fieldEntry.flags & WIO_MODULE_FIELD_WRITABLE) != 0u)
                    {
                        if (fieldType.is_primitive() || fieldType.is_enum() || fieldType.is_flagset())
                        {
                            validateExactExportContract(fieldEntry.setterExport, context, "Field setter", fieldEntry.fieldName, WIO_ABI_VOID, 2u, fieldSetterPrimitiveParameters, true, false);
                        }
                        else if (fieldType.is_object() || fieldType.is_component())
                        {
                            validateExactExportContract(fieldEntry.setterExport, context, "Field setter", fieldEntry.fieldName, WIO_ABI_VOID, 2u, fieldSetterHandleParameters, true, false);
                        }
                        else if (fieldType.is_string() || fieldType.is_text() || fieldType.is_dynamic_array() || fieldType.is_static_array() ||
                                 fieldType.is_dict() || fieldType.is_tree() || fieldType.is_function() ||
                                 fieldType.is_option() || fieldType.is_result() || fieldType.is_unit() ||
                                 fieldType.is_queue() || fieldType.is_unordered_set() || fieldType.is_ordered_set())
                        {
                            validateExactExportContract(fieldEntry.setterExport, context, "Field setter", fieldEntry.fieldName, WIO_ABI_VOID, 2u, fieldSetterOpaqueParameters, false, true);
                        }
                    }

                    if (fieldType.is_text() || fieldType.is_dynamic_array() || fieldType.is_static_array() || fieldType.is_dict() ||
                        fieldType.is_tree() || fieldType.is_function() || fieldType.is_option() ||
                        fieldType.is_result() || fieldType.is_unit() || fieldType.is_queue() ||
                        fieldType.is_unordered_set() || fieldType.is_ordered_set())
                    {
                        if ((fieldEntry.flags & WIO_MODULE_FIELD_READABLE) != 0u && fieldEntry.dynamicGetter == nullptr)
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                    << "' requires a dynamicGetter bridge.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }

                        if ((fieldEntry.flags & WIO_MODULE_FIELD_WRITABLE) != 0u && fieldEntry.dynamicSetter == nullptr)
                        {
                            std::ostringstream problem;
                            problem << "Field '" << fieldEntry.fieldName << "' on exported type '" << typeEntry.logicalName
                                    << "' requires a dynamicSetter bridge.";
                            throwInvalidApiDescriptor(context, problem.str());
                        }
                    }
                }

                if (typeEntry.methodCount > 0u && typeEntry.methods == nullptr)
                {
                    std::ostringstream problem;
                    problem << "Exported type '" << typeEntry.logicalName << "' has methodCount but no method table.";
                    throwInvalidApiDescriptor(context, problem.str());
                }

                std::unordered_set<std::string> methodSignatures;
                for (std::uint32_t methodIndex = 0; methodIndex < typeEntry.methodCount; ++methodIndex)
                {
                    const WioModuleMethod& methodEntry = typeEntry.methods[methodIndex];
                    if (!hasText(methodEntry.methodName))
                    {
                        std::ostringstream problem;
                        problem << "Exported type '" << typeEntry.logicalName << "' contains a method with no methodName.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    std::ostringstream methodSignature;
                    methodSignature << methodEntry.methodName << '#';
                    if (methodEntry.exportEntry != nullptr)
                    {
                        methodSignature << static_cast<std::uint32_t>(methodEntry.exportEntry->returnType) << '(';
                        if (methodEntry.exportEntry->parameterTypes != nullptr)
                        {
                            for (std::uint32_t parameterIndex = 0;
                                 parameterIndex < methodEntry.exportEntry->parameterCount;
                                 ++parameterIndex)
                            {
                                if (parameterIndex > 0u)
                                    methodSignature << ',';
                                methodSignature << static_cast<std::uint32_t>(methodEntry.exportEntry->parameterTypes[parameterIndex]);
                            }
                        }
                        else if (methodEntry.exportEntry->parameterCount > 0u)
                        {
                            methodSignature << "missing-parameters:" << methodEntry.exportEntry->parameterCount;
                        }
                        methodSignature << ')';
                    }
                    else
                    {
                        methodSignature << "missing-export";
                    }

                    if (!methodSignatures.insert(methodSignature.str()).second)
                    {
                        std::ostringstream problem;
                        problem << "Exported type '" << typeEntry.logicalName
                                << "' declares method signature '" << methodEntry.methodName << "' more than once.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }

                    validateExportPointerOwnership(api, methodEntry.exportEntry, context, "Method", methodEntry.methodName);
                    validateConcreteAbiExportContract(
                        methodEntry.exportEntry,
                        context,
                        "Method",
                        methodEntry.methodName,
                        methodEntry.exportEntry != nullptr ? methodEntry.exportEntry->returnType : WIO_ABI_UNKNOWN,
                        true,
                        false,
                        1u,
                        handleParameter
                    );

                    if (methodEntry.exportEntry != nullptr && methodEntry.exportEntry->returnType == WIO_ABI_UNKNOWN)
                    {
                        std::ostringstream problem;
                        problem << "Method '" << methodEntry.methodName << "' on exported type '" << typeEntry.logicalName
                                << "' must return a concrete ABI type or void.";
                        throwInvalidApiDescriptor(context, problem.str());
                    }
                }
            }
        }

        inline const WioModuleType* requireModuleType(const WioModuleApi* api,
                                                      std::string_view logicalName,
                                                      WioModuleTypeKind expectedKind)
        {
            validateModuleApi(api);

            const std::string ownedName(logicalName);
            const WioModuleType* typeEntry = WioFindModuleType(api, ownedName.c_str());
            if (typeEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find exported type '" << ownedName << "'.";
                throw Error(ErrorCode::TypeNotFound, message.str());
            }

            if (typeEntry->kind != expectedKind)
            {
                std::ostringstream message;
                message << "Wio SDK resolved '" << ownedName << "' as the wrong exported type kind.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            return typeEntry;
        }

        inline const WioModuleField* requireTypeField(const WioModuleType* typeEntry,
                                                      std::string_view fieldName,
                                                      std::string_view bindingKind)
        {
            if (typeEntry == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK expected a valid exported type descriptor.");

            const std::string ownedFieldName(fieldName);
            const WioModuleField* fieldEntry = WioFindModuleField(typeEntry, ownedFieldName.c_str());
            if (fieldEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find " << bindingKind << " field '" << ownedFieldName
                        << "' on exported type '" << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::FieldNotFound, message.str());
            }

            return fieldEntry;
        }

        inline FieldInfo makeFieldInfo(const WioModuleField& fieldEntry)
        {
            return FieldInfo{
                fieldEntry.fieldName != nullptr ? std::string_view(fieldEntry.fieldName) : std::string_view{},
                toFieldAccess(fieldEntry.accessModifier),
                (fieldEntry.flags & WIO_MODULE_FIELD_READABLE) != 0u,
                (fieldEntry.flags & WIO_MODULE_FIELD_WRITABLE) != 0u,
                (fieldEntry.flags & WIO_MODULE_FIELD_READONLY) != 0u,
                TypeDescriptorView(fieldEntry.typeDescriptor),
                &fieldEntry
            };
        }

        inline std::vector<FieldInfo> listTypeFields(const WioModuleType* typeEntry)
        {
            std::vector<FieldInfo> fields;
            if (typeEntry == nullptr || typeEntry->fields == nullptr || typeEntry->fieldCount == 0u)
                return fields;

            fields.reserve(typeEntry->fieldCount);
            for (std::uint32_t index = 0; index < typeEntry->fieldCount; ++index)
                fields.push_back(makeFieldInfo(typeEntry->fields[index]));

            return fields;
        }

        inline FieldInfo getTypeFieldInfo(const WioModuleType* typeEntry,
                                          std::string_view fieldName,
                                          std::string_view bindingKind)
        {
            return makeFieldInfo(*requireTypeField(typeEntry, fieldName, bindingKind));
        }

        inline std::uintptr_t createModuleInstance(const WioModuleType* typeEntry, std::string_view bindingKind)
        {
            if (typeEntry == nullptr || typeEntry->createExport == nullptr || typeEntry->createExport->invoke == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not create exported " << bindingKind << " type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::InvokeFailed, message.str());
            }

            WioValue result{};
            const std::int32_t status = typeEntry->createExport->invoke(nullptr, 0u, &result);
            if (status != WIO_INVOKE_OK)
            {
                std::ostringstream message;
                message << "Wio SDK failed to create exported " << bindingKind << " type '"
                        << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "': " << invokeStatusName(status) << '.';
                throw Error(ErrorCode::InvokeFailed, message.str());
            }

            if (result.type != WIO_ABI_USIZE)
            {
                std::ostringstream message;
                message << "Wio SDK received an invalid instance handle result while creating exported "
                        << bindingKind << " type '" << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            return result.value.v_usize;
        }

        inline const WioModuleExport* requireTypeConstructor(const WioModuleType* typeEntry,
                                                             std::uint32_t parameterCount,
                                                             const WioAbiType* parameterTypes,
                                                             std::string_view bindingKind)
        {
            if (typeEntry == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK expected a valid exported type descriptor.");

            if (parameterCount == 0 && typeEntry->createExport != nullptr)
                return typeEntry->createExport;

            if (const WioModuleConstructor* constructorEntry = WioFindModuleConstructor(typeEntry, parameterCount, parameterTypes);
                constructorEntry != nullptr)
            {
                return constructorEntry->exportEntry;
            }

            std::ostringstream message;
            message << "Wio SDK could not find a matching " << bindingKind << " constructor for exported type '"
                    << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                    << "' with " << parameterCount << " parameters.";
            throw Error(ErrorCode::SignatureMismatch, message.str());
        }

        template <typename... TArgs>
        std::uintptr_t constructModuleInstance(const WioModuleType* typeEntry,
                                               std::string_view bindingKind,
                                               TArgs&&... args)
        {
            constexpr std::uint32_t parameterCount = static_cast<std::uint32_t>(sizeof...(TArgs));
            const std::array<WioAbiType, sizeof...(TArgs)> parameterTypes{ getAbiType<TArgs>()... };
            const WioModuleExport* constructorExport = requireTypeConstructor(
                typeEntry,
                parameterCount,
                parameterCount > 0 ? parameterTypes.data() : nullptr,
                bindingKind
            );

            if (constructorExport == nullptr || constructorExport->invoke == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not invoke a constructor for exported " << bindingKind
                        << " type '" << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::InvokeFailed, message.str());
            }

            if (constructorExport->returnType != WIO_ABI_USIZE)
            {
                std::ostringstream message;
                message << "Wio SDK received an invalid constructor signature for exported " << bindingKind
                        << " type '" << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            const std::array<WioValue, sizeof...(TArgs)> constructorArgs{ toWioValue(std::forward<TArgs>(args))... };
            WioValue result{};
            const std::int32_t status = constructorExport->invoke(
                parameterCount > 0 ? constructorArgs.data() : nullptr,
                parameterCount,
                &result
            );

            if (status != WIO_INVOKE_OK)
            {
                std::ostringstream message;
                message << "Wio SDK failed to construct exported " << bindingKind << " type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "': " << invokeStatusName(status) << '.';
                throw Error(ErrorCode::InvokeFailed, message.str());
            }

            if (result.type != WIO_ABI_USIZE)
            {
                std::ostringstream message;
                message << "Wio SDK received an invalid instance handle result while constructing exported "
                        << bindingKind << " type '" << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            return result.value.v_usize;
        }

        inline void destroyModuleInstance(const WioModuleType* typeEntry, std::uintptr_t handle) noexcept
        {
            if (typeEntry == nullptr || typeEntry->destroyExport == nullptr || typeEntry->destroyExport->invoke == nullptr || handle == 0)
                return;

            WioValue args[1]{};
            args[0] = toWioValue(handle);
            typeEntry->destroyExport->invoke(args, 1u, nullptr);
        }

        template <typename T>
        T getModuleFieldValue(const WioModuleType* typeEntry,
                              std::uintptr_t handle,
                              std::string_view fieldName,
                              std::string_view bindingKind)
        {
            const WioModuleField* fieldEntry = requireTypeField(typeEntry, fieldName, bindingKind);
            if ((fieldEntry->flags & WIO_MODULE_FIELD_READABLE) == 0u || fieldEntry->getterExport == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << fieldName << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "' is not readable.";
                throw Error(ErrorCode::FieldNotFound, message.str());
            }

            if constexpr (IsAbiScalarType<T>)
            {
                if (fieldEntry->getterExport->invoke != nullptr)
                {
                    WioValue args[1]{};
                    args[0] = toWioValue(handle);

                    WioValue result{};
                    const std::int32_t status = fieldEntry->getterExport->invoke(args, 1u, &result);
                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK failed to read field '" << fieldName << "' from exported type '"
                                << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }

                    return fromWioValue<T>(result);
                }
            }

            if (fieldEntry->dynamicGetter != nullptr)
            {
                std::unique_ptr<WioErasedValue> erasedValue(fieldEntry->dynamicGetter(handle));
                const auto* typedValue = dynamic_cast<const WioErasedValueModel<Decay<T>>*>(erasedValue.get());
                if (typedValue != nullptr)
                    return typedValue->value;

                std::ostringstream message;
                message << "Wio SDK dynamic getter payload mismatch for field '" << fieldName
                        << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if (fieldEntry->getterExport->rawFunction == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << fieldName << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "' does not expose a raw getter bridge for this host type.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            using Getter = T(*)(std::uintptr_t);
            auto getter = reinterpret_cast<Getter>(const_cast<void*>(fieldEntry->getterExport->rawFunction));
            return getter(handle);
        }

        template <typename T>
        void setModuleFieldValue(const WioModuleType* typeEntry,
                                 std::uintptr_t handle,
                                 std::string_view fieldName,
                                 T&& value,
                                 std::string_view bindingKind)
        {
            const WioModuleField* fieldEntry = requireTypeField(typeEntry, fieldName, bindingKind);
            if ((fieldEntry->flags & WIO_MODULE_FIELD_WRITABLE) == 0u || fieldEntry->setterExport == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << fieldName << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "' is not writable.";
                throw Error(ErrorCode::FieldNotWritable, message.str());
            }

            if constexpr (IsAbiScalarType<T>)
            {
                if (fieldEntry->setterExport->invoke != nullptr)
                {
                    WioValue args[2]{};
                    args[0] = toWioValue(handle);
                    args[1] = toWioValue(std::forward<T>(value));

                    const std::int32_t status = fieldEntry->setterExport->invoke(args, 2u, nullptr);
                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK failed to write field '" << fieldName << "' on exported type '"
                                << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }
                    return;
                }
            }

            if (fieldEntry->dynamicSetter != nullptr)
            {
                WioErasedValueModel<Decay<T>> erasedValue(fieldEntry->typeDescriptor, Decay<T>(std::forward<T>(value)));
                const std::int32_t status = fieldEntry->dynamicSetter(handle, &erasedValue);
                if (status == WIO_INVOKE_OK)
                    return;

                std::ostringstream message;
                message << "Wio SDK failed to write dynamic field '" << fieldName << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "': " << invokeStatusName(status) << '.';
                throw Error(status == WIO_INVOKE_TYPE_MISMATCH ? ErrorCode::SignatureMismatch : ErrorCode::InvokeFailed,
                            message.str());
            }

            if (fieldEntry->setterExport->rawFunction == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << fieldName << "' on exported type '"
                        << (typeEntry && typeEntry->logicalName ? typeEntry->logicalName : "<unknown>")
                        << "' does not expose a raw setter bridge for this host type.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            using Setter = void(*)(std::uintptr_t, Decay<T>);
            auto setter = reinterpret_cast<Setter>(const_cast<void*>(fieldEntry->setterExport->rawFunction));
            setter(handle, std::forward<T>(value));
        }

        inline std::uintptr_t getModuleFieldHandle(const WioModuleType* typeEntry,
                                                   std::uintptr_t handle,
                                                   std::string_view fieldName,
                                                   std::string_view bindingKind)
        {
            return getModuleFieldValue<std::uintptr_t>(typeEntry, handle, fieldName, bindingKind);
        }

        template <typename Signature, size_t... Indices>
        auto bindBoundMethod(const WioModuleType* typeEntry,
                             std::uintptr_t handle,
                             std::string methodName,
                             std::string bindingKind,
                             std::index_sequence<Indices...>) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            if (typeEntry == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK expected a valid exported type descriptor.");

            const WioAbiType expectedReturnType = getAbiType<typename Traits::ReturnType>();
            const std::array<WioAbiType, Traits::Arity + 1> expectedParameterTypes = {
                WIO_ABI_USIZE,
                getAbiType<typename Traits::template Argument<Indices>>()...
            };

            const WioModuleMethod* methodEntry = WioFindModuleMethodOverload(
                typeEntry,
                methodName.c_str(),
                expectedReturnType,
                static_cast<std::uint32_t>(expectedParameterTypes.size()),
                expectedParameterTypes.data()
            );

            if (methodEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find " << bindingKind << " method overload '" << methodName
                        << "' on exported type '" << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::MethodNotFound, message.str());
            }

            const WioModuleExport* exportEntry = methodEntry ? methodEntry->exportEntry : nullptr;

            if (exportEntry == nullptr || exportEntry->invoke == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not bind " << bindingKind << " method '" << methodName << "'.";
                throw Error(ErrorCode::MethodNotFound, message.str());
            }

            constexpr std::uint32_t expectedCount = static_cast<std::uint32_t>(Traits::Arity + 1);
            if (exportEntry->parameterCount != expectedCount)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': expected " << expectedCount << " parameters including the instance handle but module exports "
                        << exportEntry->parameterCount << '.';
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if (exportEntry->parameterTypes == nullptr || exportEntry->parameterTypes[0] != WIO_ABI_USIZE)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': first parameter must be an exported instance handle.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if (exportEntry->returnType != expectedReturnType)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': expected return type '" << abiTypeName(expectedReturnType)
                        << "' but module exports '" << abiTypeName(exportEntry->returnType) << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            for (size_t i = 0; i < Traits::Arity; ++i)
            {
                const WioAbiType actualType = exportEntry->parameterTypes[i + 1];
                if (actualType != expectedParameterTypes[i + 1])
                {
                    std::ostringstream message;
                    message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                            << "': parameter " << i << " expected '" << abiTypeName(expectedParameterTypes[i + 1])
                            << "' but module exports '" << abiTypeName(actualType) << "'.";
                    throw Error(ErrorCode::SignatureMismatch, message.str());
                }
            }

            return typename Traits::StdFunction(
                [exportEntry, handle, methodName = std::move(methodName), bindingKind = std::move(bindingKind)](typename Traits::template Argument<Indices>... args) -> typename Traits::ReturnType
                {
                    constexpr size_t argCount = Traits::Arity + 1;
                    std::array<WioValue, argCount> wioArgs{ toWioValue(handle), toWioValue(args)... };
                    WioValue result{};

                    const std::int32_t status = exportEntry->invoke(
                        wioArgs.data(),
                        static_cast<std::uint32_t>(argCount),
                        std::is_void_v<typename Traits::ReturnType> ? nullptr : &result
                    );

                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK invoke failure for " << bindingKind << " method '" << methodName
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }

                    if constexpr (std::is_void_v<typename Traits::ReturnType>)
                    {
                        return;
                    }
                    else
                    {
                        return fromWioValue<typename Traits::ReturnType>(result);
                    }
                }
            );
        }

        template <typename Signature, size_t... Indices>
        auto bindBoundMethod(const WioModuleType* typeEntry,
                             std::uintptr_t handle,
                             std::string methodName,
                             std::string bindingKind,
                             std::shared_ptr<BindingState> bindingState,
                             std::uint64_t bindingGeneration,
                             std::index_sequence<Indices...>) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            const std::string staleBindingKind = bindingKind + " method";
            requireLiveBinding(bindingState, bindingGeneration, staleBindingKind, methodName);

            if (typeEntry == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK expected a valid exported type descriptor.");

            const WioAbiType expectedReturnType = getAbiType<typename Traits::ReturnType>();
            const std::array<WioAbiType, Traits::Arity + 1> expectedParameterTypes = {
                WIO_ABI_USIZE,
                getAbiType<typename Traits::template Argument<Indices>>()...
            };

            const WioModuleMethod* methodEntry = WioFindModuleMethodOverload(
                typeEntry,
                methodName.c_str(),
                expectedReturnType,
                static_cast<std::uint32_t>(expectedParameterTypes.size()),
                expectedParameterTypes.data()
            );

            if (methodEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find " << bindingKind << " method overload '" << methodName
                        << "' on exported type '" << (typeEntry->logicalName ? typeEntry->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::MethodNotFound, message.str());
            }

            const WioModuleExport* exportEntry = methodEntry ? methodEntry->exportEntry : nullptr;

            if (exportEntry == nullptr || exportEntry->invoke == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not bind " << bindingKind << " method '" << methodName << "'.";
                throw Error(ErrorCode::MethodNotFound, message.str());
            }

            constexpr std::uint32_t expectedCount = static_cast<std::uint32_t>(Traits::Arity + 1);
            if (exportEntry->parameterCount != expectedCount)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': expected " << expectedCount << " parameters including the instance handle but module exports "
                        << exportEntry->parameterCount << '.';
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if (exportEntry->parameterTypes == nullptr || exportEntry->parameterTypes[0] != WIO_ABI_USIZE)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': first parameter must be an exported instance handle.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            if (exportEntry->returnType != expectedReturnType)
            {
                std::ostringstream message;
                message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                        << "': expected return type '" << abiTypeName(expectedReturnType)
                        << "' but module exports '" << abiTypeName(exportEntry->returnType) << "'.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            for (size_t i = 0; i < Traits::Arity; ++i)
            {
                const WioAbiType actualType = exportEntry->parameterTypes[i + 1];
                if (actualType != expectedParameterTypes[i + 1])
                {
                    std::ostringstream message;
                    message << "Wio SDK signature mismatch for " << bindingKind << " method '" << methodName
                            << "': parameter " << i << " expected '" << abiTypeName(expectedParameterTypes[i + 1])
                            << "' but module exports '" << abiTypeName(actualType) << "'.";
                    throw Error(ErrorCode::SignatureMismatch, message.str());
                }
            }

            return typename Traits::StdFunction(
                [exportEntry,
                 bindingState = std::move(bindingState),
                 bindingGeneration,
                 handle,
                 methodName = std::move(methodName),
                 bindingKind = std::move(bindingKind),
                 staleBindingKind = std::move(staleBindingKind)](typename Traits::template Argument<Indices>... args) -> typename Traits::ReturnType
                {
                    requireLiveBinding(bindingState, bindingGeneration, staleBindingKind, methodName);

                    constexpr size_t argCount = Traits::Arity + 1;
                    std::array<WioValue, argCount> wioArgs{ toWioValue(handle), toWioValue(args)... };
                    WioValue result{};

                    const std::int32_t status = exportEntry->invoke(
                        wioArgs.data(),
                        static_cast<std::uint32_t>(argCount),
                        std::is_void_v<typename Traits::ReturnType> ? nullptr : &result
                    );

                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK invoke failure for " << bindingKind << " method '" << methodName
                                << "': " << invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }

                    if constexpr (std::is_void_v<typename Traits::ReturnType>)
                    {
                        return;
                    }
                    else
                    {
                        return fromWioValue<typename Traits::ReturnType>(result);
                    }
                }
            );
        }

        template <typename Signature>
        auto bindBoundMethod(const WioModuleType* typeEntry,
                             std::uintptr_t handle,
                             std::string methodName,
                             std::string bindingKind,
                             std::shared_ptr<BindingState> bindingState,
                             std::uint64_t bindingGeneration) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return bindBoundMethod<Signature>(
                typeEntry,
                handle,
                std::move(methodName),
                std::move(bindingKind),
                std::move(bindingState),
                bindingGeneration,
                std::make_index_sequence<Traits::Arity>{}
            );
        }

        template <typename Signature>
        auto bindBoundMethod(const WioModuleType* typeEntry,
                             std::uintptr_t handle,
                             std::string methodName,
                             std::string bindingKind) -> typename FunctionTraits<Signature>::StdFunction
        {
            using Traits = FunctionTraits<Signature>;
            return bindBoundMethod<Signature>(
                typeEntry,
                handle,
                std::move(methodName),
                std::move(bindingKind),
                std::make_index_sequence<Traits::Arity>{}
            );
        }
    }

    class WioDynamicValue;
    class WioEnum;
    class WioFlagset;
    class WioFieldAccessor;
    class WioObject;
    class WioComponent;
    class WioObjectType;
    class WioComponentType;

    class WioEnum
    {
    public:
        WioEnum() = default;

        WioEnum(TypeDescriptorView type, WioValue value) noexcept
            : type_(type),
              value_(value)
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return type_.is_enum();
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] WioValue scalar_value() const noexcept
        {
            return value_;
        }

        [[nodiscard]] std::string_view name() const noexcept
        {
            const std::ptrdiff_t index = type_.enum_index_of(value_);
            return index >= 0 ? type_.enum_member_name(static_cast<std::uint32_t>(index)) : std::string_view{};
        }

        [[nodiscard]] std::ptrdiff_t index() const noexcept
        {
            return type_.enum_index_of(value_);
        }

        [[nodiscard]] std::string_view underlying_type_name() const noexcept
        {
            return detail::abiTypeName(type_.abi_type());
        }

        [[nodiscard]] std::uint32_t member_count() const noexcept
        {
            return type_.enum_member_count();
        }

        template <typename T>
        [[nodiscard]] T as() const
        {
            return detail::fromWioValue<T>(value_);
        }

    private:
        TypeDescriptorView type_{};
        WioValue value_{};
    };

    class WioFlagset
    {
    public:
        WioFlagset() = default;

        WioFlagset(TypeDescriptorView type, WioValue value) noexcept
            : type_(type),
              value_(value)
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return type_.is_flagset();
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] WioValue scalar_value() const noexcept
        {
            return value_;
        }

        [[nodiscard]] std::string_view name() const noexcept
        {
            const std::ptrdiff_t index = type_.enum_index_of(value_);
            return index >= 0 ? type_.enum_member_name(static_cast<std::uint32_t>(index)) : std::string_view{};
        }

        [[nodiscard]] std::ptrdiff_t index() const noexcept
        {
            return type_.enum_index_of(value_);
        }

        [[nodiscard]] std::string_view underlying_type_name() const noexcept
        {
            return detail::abiTypeName(type_.abi_type());
        }

        [[nodiscard]] std::uint32_t member_count() const noexcept
        {
            return type_.enum_member_count();
        }

        template <typename T>
        [[nodiscard]] T as() const
        {
            return detail::fromWioValue<T>(value_);
        }

    private:
        TypeDescriptorView type_{};
        WioValue value_{};
    };

    class WioFieldAccessor
    {
    public:
        WioFieldAccessor() = default;

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return fieldEntry_ != nullptr;
        }

        [[nodiscard]] bool is_stale() const noexcept
        {
            return detail::isBindingStale(bindingState_, bindingGeneration_);
        }

        [[nodiscard]] std::uint64_t bound_generation() const noexcept
        {
            return bindingGeneration_;
        }

        [[nodiscard]] const FieldInfo& info() const
        {
            ensure_live();
            return info_;
        }

        [[nodiscard]] std::string_view name() const noexcept
        {
            return fieldName_;
        }

        [[nodiscard]] TypeDescriptorView type() const
        {
            ensure_live();
            return info_.type;
        }

        [[nodiscard]] FieldAccess access() const noexcept
        {
            return info_.access;
        }

        [[nodiscard]] bool can_read() const noexcept
        {
            return info_.can_read();
        }

        [[nodiscard]] bool can_write() const noexcept
        {
            return info_.can_write();
        }

        [[nodiscard]] bool is_read_only() const noexcept
        {
            return info_.is_read_only();
        }

        [[nodiscard]] bool supports_dynamic_value() const
        {
            ensure_live();
            return info_.supports_dynamic_value();
        }

        template <typename T>
        [[nodiscard]] bool can_access_as() const
        {
            ensure_live();
            return detail::matchesTypeDescriptor<T>(info_.type);
        }

        template <typename T>
        [[nodiscard]] T get_as() const
        {
            ensure_live();
            detail::validateFieldHostType<T>(type_, fieldEntry_, name(), bindingKind_);
            return detail::getModuleFieldValue<T>(type_, handle_, name(), bindingKind_);
        }

        template <typename T>
        void set_as(T&& value) const
        {
            ensure_live();
            detail::validateFieldHostType<detail::Decay<T>>(type_, fieldEntry_, name(), bindingKind_);
            detail::setModuleFieldValue(type_, handle_, name(), std::forward<T>(value), bindingKind_);
        }

        [[nodiscard]] WioValue get_scalar_value() const;
        void set_scalar_value(const WioValue& value) const;
        [[nodiscard]] WioDynamicValue get_dynamic() const;
        void set_dynamic(WioDynamicValue value) const;
        [[nodiscard]] WioEnum get_enum() const;
        void set_enum(WioEnum value) const;
        [[nodiscard]] WioFlagset get_flagset() const;
        void set_flagset(WioFlagset value) const;

        [[nodiscard]] wio::string get_string() const
        {
            return get_as<wio::string>();
        }

        void set_string(wio::string value) const
        {
            set_as(std::move(value));
        }

        [[nodiscard]] WioText get_text() const;
        void set_text(WioText value) const;

        template <typename T>
        [[nodiscard]] WioArray<T> get_array() const
        {
            return WioArray<T>(get_as<wio::DArray<T>>());
        }

        template <typename T>
        void set_array(WioArray<T> value) const
        {
            set_as(std::move(value).take());
        }

        template <typename T>
        void set_array(wio::DArray<T> value) const
        {
            set_as(std::move(value));
        }

        template <typename T, std::size_t N>
        [[nodiscard]] WioStaticArray<T, N> get_static_array() const
        {
            return WioStaticArray<T, N>(get_as<wio::SArray<T, N>>());
        }

        template <typename T, std::size_t N>
        void set_static_array(WioStaticArray<T, N> value) const
        {
            set_as(std::move(value).take());
        }

        template <typename T, std::size_t N>
        void set_static_array(wio::SArray<T, N> value) const
        {
            set_as(std::move(value));
        }

        template <typename K, typename V>
        [[nodiscard]] WioDict<K, V> get_dict() const
        {
            return WioDict<K, V>(get_as<wio::Dict<K, V>>());
        }

        template <typename K, typename V>
        void set_dict(WioDict<K, V> value) const
        {
            set_as(std::move(value).take());
        }

        template <typename K, typename V>
        void set_dict(wio::Dict<K, V> value) const
        {
            set_as(std::move(value));
        }

        template <typename K, typename V>
        [[nodiscard]] WioTree<K, V> get_tree() const
        {
            return WioTree<K, V>(get_as<wio::Tree<K, V>>());
        }

        template <typename K, typename V>
        void set_tree(WioTree<K, V> value) const
        {
            set_as(std::move(value).take());
        }

        template <typename K, typename V>
        void set_tree(wio::Tree<K, V> value) const
        {
            set_as(std::move(value));
        }

        template <typename Signature>
        [[nodiscard]] WioFunction<Signature> get_function() const
        {
            using RawFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            return WioFunction<Signature>(get_as<RawFunction>());
        }

        template <typename Signature>
        void set_function(WioFunction<Signature> value) const
        {
            set_as(std::move(value).take());
        }

        template <typename Signature>
        void set_function(typename detail::FunctionTraits<Signature>::StdFunction value) const
        {
            set_as(std::move(value));
        }

        [[nodiscard]] WioObject get_object() const;
        [[nodiscard]] WioComponent get_component() const;
        void set_object(const WioObject& value) const;
        void set_component(const WioComponent& value) const;

    private:
        friend class WioObject;
        friend class WioComponent;

        WioFieldAccessor(const WioModuleApi* api,
                         const WioModuleType* typeEntry,
                         std::uintptr_t handle,
                         const WioModuleField* fieldEntry,
                         std::string_view bindingKind,
                         std::shared_ptr<detail::BindingState> bindingState = {},
                         std::uint64_t bindingGeneration = 0u) noexcept
            : api_(api),
              type_(typeEntry),
              handle_(handle),
              fieldEntry_(fieldEntry),
              bindingKind_(bindingKind),
              info_(fieldEntry != nullptr ? detail::makeFieldInfo(*fieldEntry) : FieldInfo{})
        {
            bindingState_ = std::move(bindingState);
            bindingGeneration_ = bindingGeneration;
            if (fieldEntry != nullptr && fieldEntry->fieldName != nullptr)
                fieldName_ = fieldEntry->fieldName;
            info_.name = fieldName_;
        }

        void ensure_live() const
        {
            detail::requireLiveBinding(bindingState_, bindingGeneration_, bindingKind_ == "component" ? "component field" : "object field", fieldName_);
        }

        const WioModuleApi* api_ = nullptr;
        const WioModuleType* type_ = nullptr;
        std::uintptr_t handle_ = 0;
        const WioModuleField* fieldEntry_ = nullptr;
        std::string_view bindingKind_{};
        FieldInfo info_{};
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::string fieldName_{};
    };

    class WioObject
    {
    public:
        WioObject() = default;

        WioObject(const WioObject&) = delete;
        WioObject& operator=(const WioObject&) = delete;

        WioObject(WioObject&& other) noexcept;
        WioObject& operator=(WioObject&& other) noexcept;
        ~WioObject();

        [[nodiscard]] explicit operator bool() const noexcept;
        [[nodiscard]] bool is_stale() const noexcept
        {
            return detail::isBindingStale(bindingState_, bindingGeneration_);
        }
        [[nodiscard]] std::uint64_t bound_generation() const noexcept
        {
            return bindingGeneration_;
        }
        [[nodiscard]] std::uintptr_t handle() const noexcept;
        [[nodiscard]] bool owns_handle() const noexcept;
        [[nodiscard]] bool is_borrowed() const noexcept;
        [[nodiscard]] const WioModuleType& descriptor() const;
        [[nodiscard]] std::vector<FieldInfo> list_fields() const;
        [[nodiscard]] FieldInfo field_info(std::string_view fieldName) const;
        [[nodiscard]] WioFieldAccessor field(std::string_view fieldName) const;

        template <typename T>
        T get(std::string_view fieldName) const
        {
            ensure_live();
            detail::validateFieldHostType<T>(type_, detail::requireTypeField(type_, fieldName, "object"), fieldName, "object");
            return detail::getModuleFieldValue<T>(type_, handle_, fieldName, "object");
        }

        template <typename T>
        [[nodiscard]] WioArray<T> get_array(std::string_view fieldName) const
        {
            return WioArray<T>(get<wio::DArray<T>>(fieldName));
        }

        template <typename T, std::size_t N>
        [[nodiscard]] WioStaticArray<T, N> get_static_array(std::string_view fieldName) const
        {
            return WioStaticArray<T, N>(get<wio::SArray<T, N>>(fieldName));
        }

        template <typename K, typename V>
        [[nodiscard]] WioDict<K, V> get_dict(std::string_view fieldName) const
        {
            return WioDict<K, V>(get<wio::Dict<K, V>>(fieldName));
        }

        template <typename K, typename V>
        [[nodiscard]] WioTree<K, V> get_tree(std::string_view fieldName) const
        {
            return WioTree<K, V>(get<wio::Tree<K, V>>(fieldName));
        }

        template <typename Signature>
        [[nodiscard]] WioFunction<Signature> get_function(std::string_view fieldName) const
        {
            using RawFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            return WioFunction<Signature>(get<RawFunction>(fieldName));
        }

        [[nodiscard]] WioEnum get_enum(std::string_view fieldName) const
        {
            return field(fieldName).get_enum();
        }

        [[nodiscard]] WioFlagset get_flagset(std::string_view fieldName) const
        {
            return field(fieldName).get_flagset();
        }

        template <typename T>
        void set(std::string_view fieldName, T&& value) const
        {
            ensure_live();
            detail::validateFieldHostType<detail::Decay<T>>(type_, detail::requireTypeField(type_, fieldName, "object"), fieldName, "object");
            detail::setModuleFieldValue(type_, handle_, fieldName, std::forward<T>(value), "object");
        }

        template <typename T>
        void set_array(std::string_view fieldName, WioArray<T> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename T>
        void set_array(std::string_view fieldName, wio::DArray<T> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename T, std::size_t N>
        void set_static_array(std::string_view fieldName, WioStaticArray<T, N> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename T, std::size_t N>
        void set_static_array(std::string_view fieldName, wio::SArray<T, N> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename K, typename V>
        void set_dict(std::string_view fieldName, WioDict<K, V> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename K, typename V>
        void set_dict(std::string_view fieldName, wio::Dict<K, V> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename K, typename V>
        void set_tree(std::string_view fieldName, WioTree<K, V> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename K, typename V>
        void set_tree(std::string_view fieldName, wio::Tree<K, V> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename Signature>
        void set_function(std::string_view fieldName, WioFunction<Signature> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename Signature>
        void set_function(std::string_view fieldName, typename detail::FunctionTraits<Signature>::StdFunction value) const
        {
            set(fieldName, std::move(value));
        }

        [[nodiscard]] WioObject get_object(std::string_view fieldName) const;
        [[nodiscard]] WioComponent get_component(std::string_view fieldName) const;
        void set_object(std::string_view fieldName, const WioObject& value) const;
        void set_component(std::string_view fieldName, const WioComponent& value) const;

        void set_enum(std::string_view fieldName, WioEnum value) const
        {
            field(fieldName).set_enum(std::move(value));
        }

        void set_flagset(std::string_view fieldName, WioFlagset value) const
        {
            field(fieldName).set_flagset(std::move(value));
        }

        template <typename Signature>
        auto method(std::string_view methodName) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            ensure_live();
            return detail::bindBoundMethod<Signature>(type_, handle_, std::string(methodName), "object", bindingState_, bindingGeneration_);
        }

        void reset() noexcept;

    private:
        friend class WioObjectType;
        friend class WioComponent;
        friend class WioFieldAccessor;

        void ensure_live() const
        {
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "object", typeName_);
        }

        WioObject(const WioModuleApi* api,
                  const WioModuleType* typeEntry,
                  std::uintptr_t instanceHandle,
                  bool ownsHandle,
                  std::shared_ptr<detail::BindingState> bindingState = {},
                  std::uint64_t bindingGeneration = 0u) noexcept
            : api_(api),
              type_(typeEntry),
              handle_(instanceHandle),
              ownsHandle_(ownsHandle),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              typeName_(typeEntry != nullptr && typeEntry->logicalName != nullptr ? typeEntry->logicalName : "")
        {
        }

        const WioModuleApi* api_ = nullptr;
        const WioModuleType* type_ = nullptr;
        std::uintptr_t handle_ = 0;
        bool ownsHandle_ = false;
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::string typeName_{};
    };

    class WioComponent
    {
    public:
        WioComponent() = default;

        WioComponent(const WioComponent&) = delete;
        WioComponent& operator=(const WioComponent&) = delete;

        WioComponent(WioComponent&& other) noexcept;
        WioComponent& operator=(WioComponent&& other) noexcept;
        ~WioComponent();

        [[nodiscard]] explicit operator bool() const noexcept;
        [[nodiscard]] bool is_stale() const noexcept
        {
            return detail::isBindingStale(bindingState_, bindingGeneration_);
        }
        [[nodiscard]] std::uint64_t bound_generation() const noexcept
        {
            return bindingGeneration_;
        }
        [[nodiscard]] std::uintptr_t handle() const noexcept;
        [[nodiscard]] bool owns_handle() const noexcept;
        [[nodiscard]] bool is_borrowed() const noexcept;
        [[nodiscard]] const WioModuleType& descriptor() const;
        [[nodiscard]] std::vector<FieldInfo> list_fields() const;
        [[nodiscard]] FieldInfo field_info(std::string_view fieldName) const;
        [[nodiscard]] WioFieldAccessor field(std::string_view fieldName) const;

        template <typename T>
        T get(std::string_view fieldName) const
        {
            ensure_live();
            detail::validateFieldHostType<T>(type_, detail::requireTypeField(type_, fieldName, "component"), fieldName, "component");
            return detail::getModuleFieldValue<T>(type_, handle_, fieldName, "component");
        }

        template <typename T>
        [[nodiscard]] WioArray<T> get_array(std::string_view fieldName) const
        {
            return WioArray<T>(get<wio::DArray<T>>(fieldName));
        }

        template <typename T, std::size_t N>
        [[nodiscard]] WioStaticArray<T, N> get_static_array(std::string_view fieldName) const
        {
            return WioStaticArray<T, N>(get<wio::SArray<T, N>>(fieldName));
        }

        template <typename K, typename V>
        [[nodiscard]] WioDict<K, V> get_dict(std::string_view fieldName) const
        {
            return WioDict<K, V>(get<wio::Dict<K, V>>(fieldName));
        }

        template <typename K, typename V>
        [[nodiscard]] WioTree<K, V> get_tree(std::string_view fieldName) const
        {
            return WioTree<K, V>(get<wio::Tree<K, V>>(fieldName));
        }

        template <typename Signature>
        [[nodiscard]] WioFunction<Signature> get_function(std::string_view fieldName) const
        {
            using RawFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            return WioFunction<Signature>(get<RawFunction>(fieldName));
        }

        [[nodiscard]] WioEnum get_enum(std::string_view fieldName) const
        {
            return field(fieldName).get_enum();
        }

        [[nodiscard]] WioFlagset get_flagset(std::string_view fieldName) const
        {
            return field(fieldName).get_flagset();
        }

        template <typename T>
        void set(std::string_view fieldName, T&& value) const
        {
            ensure_live();
            detail::validateFieldHostType<detail::Decay<T>>(type_, detail::requireTypeField(type_, fieldName, "component"), fieldName, "component");
            detail::setModuleFieldValue(type_, handle_, fieldName, std::forward<T>(value), "component");
        }

        template <typename T>
        void set_array(std::string_view fieldName, WioArray<T> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename T>
        void set_array(std::string_view fieldName, wio::DArray<T> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename T, std::size_t N>
        void set_static_array(std::string_view fieldName, WioStaticArray<T, N> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename T, std::size_t N>
        void set_static_array(std::string_view fieldName, wio::SArray<T, N> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename K, typename V>
        void set_dict(std::string_view fieldName, WioDict<K, V> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename K, typename V>
        void set_dict(std::string_view fieldName, wio::Dict<K, V> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename K, typename V>
        void set_tree(std::string_view fieldName, WioTree<K, V> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename K, typename V>
        void set_tree(std::string_view fieldName, wio::Tree<K, V> value) const
        {
            set(fieldName, std::move(value));
        }

        template <typename Signature>
        void set_function(std::string_view fieldName, WioFunction<Signature> value) const
        {
            set(fieldName, std::move(value).take());
        }

        template <typename Signature>
        void set_function(std::string_view fieldName, typename detail::FunctionTraits<Signature>::StdFunction value) const
        {
            set(fieldName, std::move(value));
        }

        [[nodiscard]] WioObject get_object(std::string_view fieldName) const;
        [[nodiscard]] WioComponent get_component(std::string_view fieldName) const;
        void set_object(std::string_view fieldName, const WioObject& value) const;
        void set_component(std::string_view fieldName, const WioComponent& value) const;

        void set_enum(std::string_view fieldName, WioEnum value) const
        {
            field(fieldName).set_enum(std::move(value));
        }

        void set_flagset(std::string_view fieldName, WioFlagset value) const
        {
            field(fieldName).set_flagset(std::move(value));
        }

        void reset() noexcept;

    private:
        friend class WioComponentType;
        friend class WioObject;
        friend class WioFieldAccessor;

        void ensure_live() const
        {
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "component", typeName_);
        }

        WioComponent(const WioModuleApi* api,
                     const WioModuleType* typeEntry,
                     std::uintptr_t instanceHandle,
                     bool ownsHandle,
                     std::shared_ptr<detail::BindingState> bindingState = {},
                     std::uint64_t bindingGeneration = 0u) noexcept
            : api_(api),
              type_(typeEntry),
              handle_(instanceHandle),
              ownsHandle_(ownsHandle),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              typeName_(typeEntry != nullptr && typeEntry->logicalName != nullptr ? typeEntry->logicalName : "")
        {
        }

        const WioModuleApi* api_ = nullptr;
        const WioModuleType* type_ = nullptr;
        std::uintptr_t handle_ = 0;
        bool ownsHandle_ = false;
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::string typeName_{};
    };

    class WioDynamicArray
    {
    public:
        WioDynamicArray() = default;

        WioDynamicArray(const WioDynamicArray&) = delete;
        WioDynamicArray& operator=(const WioDynamicArray&) = delete;
        WioDynamicArray(WioDynamicArray&&) noexcept = default;
        WioDynamicArray& operator=(WioDynamicArray&&) noexcept = default;

        template <typename T>
        explicit WioDynamicArray(wio::DArray<T> value)
            : value_(std::make_unique<WioErasedValueModel<wio::DArray<T>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return value_ != nullptr;
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        template <typename T>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            return dynamic_cast<const WioErasedValueModel<wio::DArray<T>>*>(value_.get()) != nullptr;
        }

        template <typename T>
        [[nodiscard]] WioArray<T> as_array() const
        {
            auto* typedValue = dynamic_cast<const WioErasedValueModel<wio::DArray<T>>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic array does not hold the requested host array type.");
            return WioArray<T>(typedValue->value);
        }

    private:
        friend class WioFieldAccessor;
        friend class WioDynamicValue;

        WioDynamicArray(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type),
              value_(std::move(value))
        {
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    class WioDynamicStaticArray
    {
    public:
        WioDynamicStaticArray() = default;

        WioDynamicStaticArray(const WioDynamicStaticArray&) = delete;
        WioDynamicStaticArray& operator=(const WioDynamicStaticArray&) = delete;
        WioDynamicStaticArray(WioDynamicStaticArray&&) noexcept = default;
        WioDynamicStaticArray& operator=(WioDynamicStaticArray&&) noexcept = default;

        template <typename T, std::size_t N>
        explicit WioDynamicStaticArray(wio::SArray<T, N> value)
            : value_(std::make_unique<WioErasedValueModel<wio::SArray<T, N>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return value_ != nullptr;
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] std::uint64_t static_extent() const noexcept
        {
            return type_.static_extent();
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        template <typename T, std::size_t N>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            return dynamic_cast<const WioErasedValueModel<wio::SArray<T, N>>*>(value_.get()) != nullptr;
        }

        template <typename T, std::size_t N>
        [[nodiscard]] WioStaticArray<T, N> as_array() const
        {
            auto* typedValue = dynamic_cast<const WioErasedValueModel<wio::SArray<T, N>>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic static array does not hold the requested host array type.");
            return WioStaticArray<T, N>(typedValue->value);
        }

    private:
        friend class WioFieldAccessor;
        friend class WioDynamicValue;

        WioDynamicStaticArray(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type),
              value_(std::move(value))
        {
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    class WioDynamicDict
    {
    public:
        WioDynamicDict() = default;

        WioDynamicDict(const WioDynamicDict&) = delete;
        WioDynamicDict& operator=(const WioDynamicDict&) = delete;
        WioDynamicDict(WioDynamicDict&&) noexcept = default;
        WioDynamicDict& operator=(WioDynamicDict&&) noexcept = default;

        template <typename K, typename V>
        explicit WioDynamicDict(wio::Dict<K, V> value)
            : value_(std::make_unique<WioErasedValueModel<wio::Dict<K, V>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return value_ != nullptr;
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        template <typename K, typename V>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            return dynamic_cast<const WioErasedValueModel<wio::Dict<K, V>>*>(value_.get()) != nullptr;
        }

        template <typename K, typename V>
        [[nodiscard]] WioDict<K, V> as_dict() const
        {
            auto* typedValue = dynamic_cast<const WioErasedValueModel<wio::Dict<K, V>>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic dictionary does not hold the requested host dictionary type.");
            return WioDict<K, V>(typedValue->value);
        }

    private:
        friend class WioFieldAccessor;
        friend class WioDynamicValue;

        WioDynamicDict(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type),
              value_(std::move(value))
        {
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    class WioDynamicTree
    {
    public:
        WioDynamicTree() = default;

        WioDynamicTree(const WioDynamicTree&) = delete;
        WioDynamicTree& operator=(const WioDynamicTree&) = delete;
        WioDynamicTree(WioDynamicTree&&) noexcept = default;
        WioDynamicTree& operator=(WioDynamicTree&&) noexcept = default;

        template <typename K, typename V>
        explicit WioDynamicTree(wio::Tree<K, V> value)
            : value_(std::make_unique<WioErasedValueModel<wio::Tree<K, V>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return value_ != nullptr;
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        template <typename K, typename V>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            return dynamic_cast<const WioErasedValueModel<wio::Tree<K, V>>*>(value_.get()) != nullptr;
        }

        template <typename K, typename V>
        [[nodiscard]] WioTree<K, V> as_tree() const
        {
            auto* typedValue = dynamic_cast<const WioErasedValueModel<wio::Tree<K, V>>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic tree does not hold the requested host tree type.");
            return WioTree<K, V>(typedValue->value);
        }

    private:
        friend class WioFieldAccessor;
        friend class WioDynamicValue;

        WioDynamicTree(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type),
              value_(std::move(value))
        {
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    class WioDynamicFunction
    {
    public:
        WioDynamicFunction() = default;

        WioDynamicFunction(const WioDynamicFunction&) = delete;
        WioDynamicFunction& operator=(const WioDynamicFunction&) = delete;
        WioDynamicFunction(WioDynamicFunction&&) noexcept = default;
        WioDynamicFunction& operator=(WioDynamicFunction&&) noexcept = default;

        template <typename TReturn, typename... TArgs>
        explicit WioDynamicFunction(std::function<TReturn(TArgs...)> value)
            : value_(std::make_unique<WioErasedValueModel<std::function<TReturn(TArgs...)>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return value_ != nullptr;
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        [[nodiscard]] std::uint32_t parameter_count() const noexcept
        {
            return type_.parameter_count();
        }

        template <typename Signature>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            using RawFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            return dynamic_cast<const WioErasedValueModel<RawFunction>*>(value_.get()) != nullptr;
        }

        template <typename Signature>
        [[nodiscard]] WioFunction<Signature> as_function() const
        {
            using RawFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            auto* typedValue = dynamic_cast<const WioErasedValueModel<RawFunction>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic function does not hold the requested host function signature.");
            return WioFunction<Signature>(typedValue->value);
        }

    private:
        friend class WioFieldAccessor;
        friend class WioDynamicValue;

        WioDynamicFunction(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type),
              value_(std::move(value))
        {
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    class WioDynamicTypedValue
    {
    public:
        WioDynamicTypedValue() = default;
        WioDynamicTypedValue(const WioDynamicTypedValue&) = delete;
        WioDynamicTypedValue& operator=(const WioDynamicTypedValue&) = delete;
        WioDynamicTypedValue(WioDynamicTypedValue&&) noexcept = default;
        WioDynamicTypedValue& operator=(WioDynamicTypedValue&&) noexcept = default;

        template <typename T>
        explicit WioDynamicTypedValue(T value)
            : value_(std::make_unique<WioErasedValueModel<detail::Decay<T>>>(nullptr, std::move(value)))
        {
        }

        [[nodiscard]] TypeDescriptorView type() const noexcept
        {
            return type_;
        }

        template <typename T>
        [[nodiscard]] bool can_access_as() const noexcept
        {
            return dynamic_cast<const WioErasedValueModel<detail::Decay<T>>*>(value_.get()) != nullptr;
        }

        template <typename T>
        [[nodiscard]] T get_as() const
        {
            const auto* typedValue = dynamic_cast<const WioErasedValueModel<detail::Decay<T>>*>(value_.get());
            if (typedValue == nullptr)
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic typed value has a different host representation.");
            return typedValue->value;
        }

    private:
        friend class WioDynamicValue;
        friend class WioFieldAccessor;

        WioDynamicTypedValue(TypeDescriptorView type, std::unique_ptr<WioErasedValue> value) noexcept
            : type_(type), value_(std::move(value))
        {
        }

        [[nodiscard]] const WioErasedValue* raw_erased() const noexcept
        {
            return value_.get();
        }

        TypeDescriptorView type_{};
        std::unique_ptr<WioErasedValue> value_{};
    };

    enum class WioDynamicValueKind
    {
        Empty,
        Primitive,
        Enum,
        Flagset,
        String,
        Text,
        Object,
        Component,
        DynamicArray,
        StaticArray,
        Dict,
        Tree,
        Function,
        Typed
    };

    class WioDynamicValue
    {
    public:
        WioDynamicValue() = default;

        WioDynamicValue(const WioDynamicValue&) = delete;
        WioDynamicValue& operator=(const WioDynamicValue&) = delete;
        WioDynamicValue(WioDynamicValue&&) noexcept = default;
        WioDynamicValue& operator=(WioDynamicValue&&) noexcept = default;

        explicit WioDynamicValue(WioValue value)
            : value_(value)
        {
        }

        template <typename T,
                  typename = std::enable_if_t<detail::IsAbiScalarType<T>>>
        explicit WioDynamicValue(T value)
            : value_(detail::toWioValue(value))
        {
        }

        explicit WioDynamicValue(WioEnum value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioFlagset value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(wio::string value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioText value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioObject value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioComponent value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioDynamicArray value)
            : value_(std::move(value))
        {
        }

        template <typename T>
        explicit WioDynamicValue(wio::DArray<T> value)
            : value_(WioDynamicArray(std::move(value)))
        {
        }

        explicit WioDynamicValue(WioDynamicStaticArray value)
            : value_(std::move(value))
        {
        }

        template <typename T, std::size_t N>
        explicit WioDynamicValue(wio::SArray<T, N> value)
            : value_(WioDynamicStaticArray(std::move(value)))
        {
        }

        explicit WioDynamicValue(WioDynamicDict value)
            : value_(std::move(value))
        {
        }

        template <typename K, typename V>
        explicit WioDynamicValue(wio::Dict<K, V> value)
            : value_(WioDynamicDict(std::move(value)))
        {
        }

        explicit WioDynamicValue(WioDynamicTree value)
            : value_(std::move(value))
        {
        }

        template <typename K, typename V>
        explicit WioDynamicValue(wio::Tree<K, V> value)
            : value_(WioDynamicTree(std::move(value)))
        {
        }

        explicit WioDynamicValue(WioDynamicFunction value)
            : value_(std::move(value))
        {
        }

        explicit WioDynamicValue(WioDynamicTypedValue value)
            : value_(std::move(value))
        {
        }

        template <typename TReturn, typename... TArgs>
        explicit WioDynamicValue(std::function<TReturn(TArgs...)> value)
            : value_(WioDynamicFunction(std::move(value)))
        {
        }

        template <typename T>
        [[nodiscard]] static WioDynamicValue typed(T value)
        {
            return WioDynamicValue(WioDynamicTypedValue(std::move(value)));
        }

        [[nodiscard]] WioDynamicValueKind kind() const noexcept
        {
            if (std::holds_alternative<WioValue>(value_))
                return WioDynamicValueKind::Primitive;
            if (std::holds_alternative<WioEnum>(value_))
                return WioDynamicValueKind::Enum;
            if (std::holds_alternative<WioFlagset>(value_))
                return WioDynamicValueKind::Flagset;
            if (std::holds_alternative<wio::string>(value_))
                return WioDynamicValueKind::String;
            if (std::holds_alternative<WioText>(value_))
                return WioDynamicValueKind::Text;
            if (std::holds_alternative<WioObject>(value_))
                return WioDynamicValueKind::Object;
            if (std::holds_alternative<WioComponent>(value_))
                return WioDynamicValueKind::Component;
            if (std::holds_alternative<WioDynamicArray>(value_))
                return WioDynamicValueKind::DynamicArray;
            if (std::holds_alternative<WioDynamicStaticArray>(value_))
                return WioDynamicValueKind::StaticArray;
            if (std::holds_alternative<WioDynamicDict>(value_))
                return WioDynamicValueKind::Dict;
            if (std::holds_alternative<WioDynamicTree>(value_))
                return WioDynamicValueKind::Tree;
            if (std::holds_alternative<WioDynamicFunction>(value_))
                return WioDynamicValueKind::Function;
            if (std::holds_alternative<WioDynamicTypedValue>(value_))
                return WioDynamicValueKind::Typed;
            return WioDynamicValueKind::Empty;
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return kind() == WioDynamicValueKind::Empty;
        }

        [[nodiscard]] bool is_primitive() const noexcept
        {
            return kind() == WioDynamicValueKind::Primitive;
        }

        [[nodiscard]] bool is_string() const noexcept
        {
            return kind() == WioDynamicValueKind::String;
        }

        [[nodiscard]] bool is_text() const noexcept
        {
            return kind() == WioDynamicValueKind::Text;
        }

        [[nodiscard]] bool is_enum() const noexcept
        {
            return kind() == WioDynamicValueKind::Enum;
        }

        [[nodiscard]] bool is_flagset() const noexcept
        {
            return kind() == WioDynamicValueKind::Flagset;
        }

        [[nodiscard]] bool is_object() const noexcept
        {
            return kind() == WioDynamicValueKind::Object;
        }

        [[nodiscard]] bool is_component() const noexcept
        {
            return kind() == WioDynamicValueKind::Component;
        }

        [[nodiscard]] bool is_dynamic_array() const noexcept
        {
            return kind() == WioDynamicValueKind::DynamicArray;
        }

        [[nodiscard]] bool is_static_array() const noexcept
        {
            return kind() == WioDynamicValueKind::StaticArray;
        }

        [[nodiscard]] bool is_dict() const noexcept
        {
            return kind() == WioDynamicValueKind::Dict;
        }

        [[nodiscard]] bool is_tree() const noexcept
        {
            return kind() == WioDynamicValueKind::Tree;
        }

        [[nodiscard]] bool is_function() const noexcept
        {
            return kind() == WioDynamicValueKind::Function;
        }

        [[nodiscard]] bool is_typed() const noexcept
        {
            return kind() == WioDynamicValueKind::Typed;
        }

        [[nodiscard]] const WioValue& as_scalar_value() const
        {
            if (!is_primitive())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a primitive scalar.");
            return std::get<WioValue>(value_);
        }

        template <typename T>
        [[nodiscard]] T as_scalar() const
        {
            return detail::fromWioValue<T>(as_scalar_value());
        }

        [[nodiscard]] const wio::string& as_string() const
        {
            if (!is_string())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a string.");
            return std::get<wio::string>(value_);
        }

        [[nodiscard]] const WioEnum& as_enum() const
        {
            if (!is_enum())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold an enum.");
            return std::get<WioEnum>(value_);
        }

        [[nodiscard]] WioEnum take_enum() &&
        {
            if (!is_enum())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold an enum.");
            return std::get<WioEnum>(std::move(value_));
        }

        [[nodiscard]] const WioFlagset& as_flagset() const
        {
            if (!is_flagset())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a flagset.");
            return std::get<WioFlagset>(value_);
        }

        [[nodiscard]] WioFlagset take_flagset() &&
        {
            if (!is_flagset())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a flagset.");
            return std::get<WioFlagset>(std::move(value_));
        }

        [[nodiscard]] wio::string take_string() &&
        {
            if (!is_string())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a string.");
            return std::get<wio::string>(std::move(value_));
        }

        [[nodiscard]] const WioText& as_text() const
        {
            if (!is_text())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold text.");
            return std::get<WioText>(value_);
        }

        [[nodiscard]] WioText take_text() &&
        {
            if (!is_text())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold text.");
            return std::get<WioText>(std::move(value_));
        }

        [[nodiscard]] const WioObject& as_object() const
        {
            if (!is_object())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold an object.");
            return std::get<WioObject>(value_);
        }

        [[nodiscard]] WioObject take_object() &&
        {
            if (!is_object())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold an object.");
            return std::get<WioObject>(std::move(value_));
        }

        [[nodiscard]] const WioComponent& as_component() const
        {
            if (!is_component())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a component.");
            return std::get<WioComponent>(value_);
        }

        [[nodiscard]] WioComponent take_component() &&
        {
            if (!is_component())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a component.");
            return std::get<WioComponent>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicArray& as_dynamic_array() const
        {
            if (!is_dynamic_array())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a dynamic array.");
            return std::get<WioDynamicArray>(value_);
        }

        [[nodiscard]] WioDynamicArray take_dynamic_array() &&
        {
            if (!is_dynamic_array())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a dynamic array.");
            return std::get<WioDynamicArray>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicStaticArray& as_dynamic_static_array() const
        {
            if (!is_static_array())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a static array.");
            return std::get<WioDynamicStaticArray>(value_);
        }

        [[nodiscard]] WioDynamicStaticArray take_dynamic_static_array() &&
        {
            if (!is_static_array())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a static array.");
            return std::get<WioDynamicStaticArray>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicDict& as_dynamic_dict() const
        {
            if (!is_dict())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a dictionary.");
            return std::get<WioDynamicDict>(value_);
        }

        [[nodiscard]] WioDynamicDict take_dynamic_dict() &&
        {
            if (!is_dict())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a dictionary.");
            return std::get<WioDynamicDict>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicTree& as_dynamic_tree() const
        {
            if (!is_tree())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a tree.");
            return std::get<WioDynamicTree>(value_);
        }

        [[nodiscard]] WioDynamicTree take_dynamic_tree() &&
        {
            if (!is_tree())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a tree.");
            return std::get<WioDynamicTree>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicFunction& as_dynamic_function() const
        {
            if (!is_function())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a function.");
            return std::get<WioDynamicFunction>(value_);
        }

        [[nodiscard]] WioDynamicFunction take_dynamic_function() &&
        {
            if (!is_function())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a function.");
            return std::get<WioDynamicFunction>(std::move(value_));
        }

        [[nodiscard]] const WioDynamicTypedValue& as_typed() const
        {
            if (!is_typed())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a typed value.");
            return std::get<WioDynamicTypedValue>(value_);
        }

        [[nodiscard]] WioDynamicTypedValue take_typed() &&
        {
            if (!is_typed())
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK dynamic value does not hold a typed value.");
            return std::get<WioDynamicTypedValue>(std::move(value_));
        }

    private:
        std::variant<
            std::monostate,
            WioValue,
            WioEnum,
            WioFlagset,
            wio::string,
            WioText,
            WioObject,
            WioComponent,
            WioDynamicArray,
            WioDynamicStaticArray,
            WioDynamicDict,
            WioDynamicTree,
            WioDynamicFunction,
            WioDynamicTypedValue> value_{};
    };

    class WioObjectType
    {
    public:
        WioObjectType() = default;

        WioObjectType(const WioModuleApi* api,
                      const WioModuleType* typeEntry,
                      std::shared_ptr<detail::BindingState> bindingState = {},
                      std::uint64_t bindingGeneration = 0u) noexcept
            : api_(api),
              type_(typeEntry),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              typeName_(typeEntry != nullptr && typeEntry->logicalName != nullptr ? typeEntry->logicalName : "")
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return type_ != nullptr;
        }

        [[nodiscard]] bool is_stale() const noexcept
        {
            return detail::isBindingStale(bindingState_, bindingGeneration_);
        }

        [[nodiscard]] std::uint64_t bound_generation() const noexcept
        {
            return bindingGeneration_;
        }

        [[nodiscard]] const WioModuleType& descriptor() const
        {
            ensure_live();
            if (type_ == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK object type descriptor is not available.");
            return *type_;
        }

        [[nodiscard]] std::vector<FieldInfo> list_fields() const
        {
            ensure_live();
            return detail::listTypeFields(type_);
        }

        [[nodiscard]] FieldInfo field_info(std::string_view fieldName) const
        {
            ensure_live();
            return detail::getTypeFieldInfo(type_, fieldName, "object");
        }

        [[nodiscard]] WioObject create() const
        {
            ensure_live();
            return WioObject(api_, type_, detail::constructModuleInstance(type_, "object"), true, bindingState_, bindingGeneration_);
        }

        template <typename... TArgs>
        [[nodiscard]] WioObject create(TArgs&&... args) const
        {
            ensure_live();
            return WioObject(api_, type_, detail::constructModuleInstance(type_, "object", std::forward<TArgs>(args)...), true, bindingState_, bindingGeneration_);
        }

    private:
        void ensure_live() const
        {
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "object type", typeName_);
        }

        const WioModuleApi* api_ = nullptr;
        const WioModuleType* type_ = nullptr;
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::string typeName_{};
    };

    class WioComponentType
    {
    public:
        WioComponentType() = default;

        WioComponentType(const WioModuleApi* api,
                         const WioModuleType* typeEntry,
                         std::shared_ptr<detail::BindingState> bindingState = {},
                         std::uint64_t bindingGeneration = 0u) noexcept
            : api_(api),
              type_(typeEntry),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              typeName_(typeEntry != nullptr && typeEntry->logicalName != nullptr ? typeEntry->logicalName : "")
        {
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return type_ != nullptr;
        }

        [[nodiscard]] bool is_stale() const noexcept
        {
            return detail::isBindingStale(bindingState_, bindingGeneration_);
        }

        [[nodiscard]] std::uint64_t bound_generation() const noexcept
        {
            return bindingGeneration_;
        }

        [[nodiscard]] const WioModuleType& descriptor() const
        {
            ensure_live();
            if (type_ == nullptr)
                throw Error(ErrorCode::TypeNotFound, "Wio SDK component type descriptor is not available.");
            return *type_;
        }

        [[nodiscard]] std::vector<FieldInfo> list_fields() const
        {
            ensure_live();
            return detail::listTypeFields(type_);
        }

        [[nodiscard]] FieldInfo field_info(std::string_view fieldName) const
        {
            ensure_live();
            return detail::getTypeFieldInfo(type_, fieldName, "component");
        }

        [[nodiscard]] WioComponent create() const
        {
            ensure_live();
            return WioComponent(api_, type_, detail::constructModuleInstance(type_, "component"), true, bindingState_, bindingGeneration_);
        }

        template <typename... TArgs>
        [[nodiscard]] WioComponent create(TArgs&&... args) const
        {
            ensure_live();
            return WioComponent(api_, type_, detail::constructModuleInstance(type_, "component", std::forward<TArgs>(args)...), true, bindingState_, bindingGeneration_);
        }

    private:
        void ensure_live() const
        {
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "component type", typeName_);
        }

        const WioModuleApi* api_ = nullptr;
        const WioModuleType* type_ = nullptr;
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::string typeName_{};
    };

    inline WioObject::WioObject(WioObject&& other) noexcept
    {
        *this = std::move(other);
    }

    inline WioObject& WioObject::operator=(WioObject&& other) noexcept
    {
        if (this == &other)
            return *this;

        reset();
        api_ = other.api_;
        type_ = other.type_;
        handle_ = other.handle_;
        ownsHandle_ = other.ownsHandle_;
        bindingState_ = std::move(other.bindingState_);
        bindingGeneration_ = other.bindingGeneration_;
        typeName_ = std::move(other.typeName_);
        other.api_ = nullptr;
        other.type_ = nullptr;
        other.handle_ = 0;
        other.ownsHandle_ = false;
        other.bindingGeneration_ = 0u;
        return *this;
    }

    inline WioObject::~WioObject()
    {
        reset();
    }

    inline WioObject::operator bool() const noexcept
    {
        return type_ != nullptr && handle_ != 0;
    }

    inline std::uintptr_t WioObject::handle() const noexcept
    {
        return handle_;
    }

    inline bool WioObject::owns_handle() const noexcept
    {
        return ownsHandle_;
    }

    inline bool WioObject::is_borrowed() const noexcept
    {
        return *this && !ownsHandle_;
    }

    inline const WioModuleType& WioObject::descriptor() const
    {
        ensure_live();
        if (type_ == nullptr)
            throw Error(ErrorCode::TypeNotFound, "Wio SDK object handle is not bound to an exported object type.");
        return *type_;
    }

    inline std::vector<FieldInfo> WioObject::list_fields() const
    {
        ensure_live();
        return detail::listTypeFields(type_);
    }

    inline FieldInfo WioObject::field_info(std::string_view fieldName) const
    {
        ensure_live();
        return detail::getTypeFieldInfo(type_, fieldName, "object");
    }

    inline WioFieldAccessor WioObject::field(std::string_view fieldName) const
    {
        ensure_live();
        return WioFieldAccessor(
            api_,
            type_,
            handle_,
            detail::requireTypeField(type_, fieldName, "object"),
            "object",
            bindingState_,
            bindingGeneration_
        );
    }

    inline void WioObject::reset() noexcept
    {
        if (ownsHandle_ && detail::canDestroyThroughBinding(bindingState_, bindingGeneration_))
            detail::destroyModuleInstance(type_, handle_);

        api_ = nullptr;
        type_ = nullptr;
        handle_ = 0;
        ownsHandle_ = false;
        bindingState_.reset();
        bindingGeneration_ = 0u;
        typeName_.clear();
    }

    inline WioComponent::WioComponent(WioComponent&& other) noexcept
    {
        *this = std::move(other);
    }

    inline WioComponent& WioComponent::operator=(WioComponent&& other) noexcept
    {
        if (this == &other)
            return *this;

        reset();
        api_ = other.api_;
        type_ = other.type_;
        handle_ = other.handle_;
        ownsHandle_ = other.ownsHandle_;
        bindingState_ = std::move(other.bindingState_);
        bindingGeneration_ = other.bindingGeneration_;
        typeName_ = std::move(other.typeName_);
        other.api_ = nullptr;
        other.type_ = nullptr;
        other.handle_ = 0;
        other.ownsHandle_ = false;
        other.bindingGeneration_ = 0u;
        return *this;
    }

    inline WioComponent::~WioComponent()
    {
        reset();
    }

    inline WioComponent::operator bool() const noexcept
    {
        return type_ != nullptr && handle_ != 0;
    }

    inline std::uintptr_t WioComponent::handle() const noexcept
    {
        return handle_;
    }

    inline bool WioComponent::owns_handle() const noexcept
    {
        return ownsHandle_;
    }

    inline bool WioComponent::is_borrowed() const noexcept
    {
        return *this && !ownsHandle_;
    }

    inline const WioModuleType& WioComponent::descriptor() const
    {
        ensure_live();
        if (type_ == nullptr)
            throw Error(ErrorCode::TypeNotFound, "Wio SDK component handle is not bound to an exported component type.");
        return *type_;
    }

    inline std::vector<FieldInfo> WioComponent::list_fields() const
    {
        ensure_live();
        return detail::listTypeFields(type_);
    }

    inline FieldInfo WioComponent::field_info(std::string_view fieldName) const
    {
        ensure_live();
        return detail::getTypeFieldInfo(type_, fieldName, "component");
    }

    inline WioFieldAccessor WioComponent::field(std::string_view fieldName) const
    {
        ensure_live();
        return WioFieldAccessor(
            api_,
            type_,
            handle_,
            detail::requireTypeField(type_, fieldName, "component"),
            "component",
            bindingState_,
            bindingGeneration_
        );
    }

    inline void WioComponent::reset() noexcept
    {
        if (ownsHandle_ && detail::canDestroyThroughBinding(bindingState_, bindingGeneration_))
            detail::destroyModuleInstance(type_, handle_);

        api_ = nullptr;
        type_ = nullptr;
        handle_ = 0;
        ownsHandle_ = false;
        bindingState_.reset();
        bindingGeneration_ = 0u;
        typeName_.clear();
    }

    inline WioValue WioFieldAccessor::get_scalar_value() const
    {
        ensure_live();
        if (!info_.is_primitive() && !info_.is_enum() && !info_.is_flagset())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a scalar-backed field descriptor for scalar access.");

        if (!info_.can_read() || fieldEntry_ == nullptr || fieldEntry_->getterExport == nullptr || fieldEntry_->getterExport->invoke == nullptr)
            throw Error(ErrorCode::FieldNotFound, "Wio SDK scalar field is not readable.");

        WioValue args[1]{};
        args[0] = detail::toWioValue(handle_);

        WioValue result{};
        const std::int32_t status = fieldEntry_->getterExport->invoke(args, 1u, &result);
        if (status != WIO_INVOKE_OK)
        {
            std::ostringstream message;
            message << "Wio SDK failed to read scalar field '" << name() << "' from exported type '"
                    << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                    << "': " << detail::invokeStatusName(status) << '.';
            throw Error(ErrorCode::InvokeFailed, message.str());
        }

        return result;
    }

    inline void WioFieldAccessor::set_scalar_value(const WioValue& value) const
    {
        ensure_live();
        if (!info_.is_primitive() && !info_.is_enum() && !info_.is_flagset())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a scalar-backed field descriptor for scalar access.");

        if (!info_.can_write() || fieldEntry_ == nullptr || fieldEntry_->setterExport == nullptr || fieldEntry_->setterExport->invoke == nullptr)
            throw Error(ErrorCode::FieldNotWritable, "Wio SDK scalar field is not writable.");

        if (value.type != info_.abi_type())
        {
            std::ostringstream message;
            message << "Wio SDK scalar field '" << name() << "' expected '"
                    << detail::abiTypeName(info_.abi_type()) << "' but host provided '"
                    << detail::abiTypeName(value.type) << "'.";
            throw Error(ErrorCode::SignatureMismatch, message.str());
        }

        WioValue args[2]{};
        args[0] = detail::toWioValue(handle_);
        args[1] = value;

        const std::int32_t status = fieldEntry_->setterExport->invoke(args, 2u, nullptr);
        if (status != WIO_INVOKE_OK)
        {
            std::ostringstream message;
            message << "Wio SDK failed to write scalar field '" << name() << "' on exported type '"
                    << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                    << "': " << detail::invokeStatusName(status) << '.';
            throw Error(ErrorCode::InvokeFailed, message.str());
        }
    }

    inline WioText WioFieldAccessor::get_text() const
    {
        ensure_live();
        if (!info_.is_text())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a text field descriptor.");
        if (!info_.can_read() || fieldEntry_ == nullptr || fieldEntry_->dynamicGetter == nullptr)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK text field does not expose a dynamic getter bridge.");

        std::unique_ptr<WioErasedValue> erasedValue(fieldEntry_->dynamicGetter(handle_));
        const auto* typedValue = dynamic_cast<const WioErasedValueModel<std::string>*>(erasedValue.get());
        if (typedValue == nullptr)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK text field bridge returned an incompatible payload.");
        return WioText::from_utf8(typedValue->value);
    }

    inline void WioFieldAccessor::set_text(WioText value) const
    {
        ensure_live();
        if (!info_.is_text())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a text field descriptor.");
        if (!info_.can_write() || fieldEntry_ == nullptr || fieldEntry_->dynamicSetter == nullptr)
            throw Error(ErrorCode::FieldNotWritable, "Wio SDK text field is not writable.");

        WioErasedValueModel<std::string> erasedValue(fieldEntry_->typeDescriptor, value.utf8());
        const std::int32_t status = fieldEntry_->dynamicSetter(handle_, &erasedValue);
        if (status != WIO_INVOKE_OK)
            throw Error(status == WIO_INVOKE_TYPE_MISMATCH ? ErrorCode::SignatureMismatch : ErrorCode::InvokeFailed,
                        "Wio SDK failed to write a text field.");
    }

    inline WioDynamicValue WioFieldAccessor::get_dynamic() const
    {
        ensure_live();
        if (info_.is_enum())
            return WioDynamicValue(get_enum());
        if (info_.is_flagset())
            return WioDynamicValue(get_flagset());
        if (info_.is_primitive())
            return WioDynamicValue(get_scalar_value());
        if (info_.is_string())
            return WioDynamicValue(get_string());
        if (info_.is_text())
            return WioDynamicValue(get_text());
        if (info_.is_object())
            return WioDynamicValue(get_object());
        if (info_.is_component())
            return WioDynamicValue(get_component());
        if (info_.is_dynamic_array() || info_.is_static_array() || info_.is_dict() || info_.is_tree() || info_.is_function())
        {
            if (fieldEntry_ == nullptr || fieldEntry_->dynamicGetter == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << name() << "' on exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                        << "' does not expose a dynamic getter bridge.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            std::unique_ptr<WioErasedValue> erasedValue(fieldEntry_->dynamicGetter(handle_));
            if (!erasedValue)
            {
                std::ostringstream message;
                message << "Wio SDK failed to read dynamic field '" << name() << "' from exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::InvokeFailed, message.str());
            }

            if (info_.is_dynamic_array())
                return WioDynamicValue(WioDynamicArray(type(), std::move(erasedValue)));
            if (info_.is_static_array())
                return WioDynamicValue(WioDynamicStaticArray(type(), std::move(erasedValue)));
            if (info_.is_dict())
                return WioDynamicValue(WioDynamicDict(type(), std::move(erasedValue)));
            if (info_.is_tree())
                return WioDynamicValue(WioDynamicTree(type(), std::move(erasedValue)));
            return WioDynamicValue(WioDynamicFunction(type(), std::move(erasedValue)));
        }

        if (info_.type.is_option() || info_.type.is_result() || info_.type.is_tuple() || info_.type.is_queue() ||
            info_.type.is_unordered_set() || info_.type.is_ordered_set() || info_.type.is_span() ||
            info_.type.is_byte_buffer() || info_.type.is_unit())
        {
            if (fieldEntry_ == nullptr || fieldEntry_->dynamicGetter == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << name() << "' on exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                        << "' does not expose a dynamic getter bridge.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            std::unique_ptr<WioErasedValue> erasedValue(fieldEntry_->dynamicGetter(handle_));
            if (!erasedValue)
            {
                std::ostringstream message;
                message << "Wio SDK failed to read dynamic field '" << name() << "' from exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>") << "'.";
                throw Error(ErrorCode::InvokeFailed, message.str());
            }
            return WioDynamicValue(WioDynamicTypedValue(type(), std::move(erasedValue)));
        }

        std::ostringstream message;
        message << "Wio SDK dynamic field access is not yet supported for field '" << name()
                << "' with exported type '" << detail::descriptorDisplayName(type()) << "'.";
        throw Error(ErrorCode::SignatureMismatch, message.str());
    }

    inline void WioFieldAccessor::set_dynamic(WioDynamicValue value) const
    {
        ensure_live();
        if (!supports_dynamic_value())
        {
            std::ostringstream message;
            message << "Wio SDK dynamic field assignment is not yet supported for field '" << name()
                    << "' with exported type '" << detail::descriptorDisplayName(type()) << "'.";
            throw Error(ErrorCode::SignatureMismatch, message.str());
        }

        switch (value.kind())
        {
        case WioDynamicValueKind::Primitive:
            set_scalar_value(value.as_scalar_value());
            return;
        case WioDynamicValueKind::Enum:
            set_enum(value.as_enum());
            return;
        case WioDynamicValueKind::Flagset:
            set_flagset(value.as_flagset());
            return;
        case WioDynamicValueKind::String:
            set_string(std::move(value).take_string());
            return;
        case WioDynamicValueKind::Text:
            set_text(std::move(value).take_text());
            return;
        case WioDynamicValueKind::Object:
            set_object(value.as_object());
            return;
        case WioDynamicValueKind::Component:
            set_component(value.as_component());
            return;
        case WioDynamicValueKind::DynamicArray:
        case WioDynamicValueKind::StaticArray:
        case WioDynamicValueKind::Dict:
        case WioDynamicValueKind::Tree:
        case WioDynamicValueKind::Function:
        case WioDynamicValueKind::Typed:
        {
            if (fieldEntry_ == nullptr || fieldEntry_->dynamicSetter == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK field '" << name() << "' on exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                        << "' does not expose a dynamic setter bridge.";
                throw Error(ErrorCode::SignatureMismatch, message.str());
            }

            const WioErasedValue* erasedValue = nullptr;
            switch (value.kind())
            {
            case WioDynamicValueKind::DynamicArray:
                erasedValue = value.as_dynamic_array().raw_erased();
                break;
            case WioDynamicValueKind::StaticArray:
                erasedValue = value.as_dynamic_static_array().raw_erased();
                break;
            case WioDynamicValueKind::Dict:
                erasedValue = value.as_dynamic_dict().raw_erased();
                break;
            case WioDynamicValueKind::Tree:
                erasedValue = value.as_dynamic_tree().raw_erased();
                break;
            case WioDynamicValueKind::Function:
                erasedValue = value.as_dynamic_function().raw_erased();
                break;
            case WioDynamicValueKind::Typed:
                erasedValue = value.as_typed().raw_erased();
                break;
            default:
                break;
            }

            const std::int32_t status = fieldEntry_->dynamicSetter(handle_, erasedValue);
            if (status != WIO_INVOKE_OK)
            {
                std::ostringstream message;
                message << "Wio SDK failed to write dynamic field '" << name() << "' on exported type '"
                        << (type_ && type_->logicalName ? type_->logicalName : "<unknown>")
                        << "': " << detail::invokeStatusName(status) << '.';
                throw Error(status == WIO_INVOKE_TYPE_MISMATCH ? ErrorCode::SignatureMismatch : ErrorCode::InvokeFailed, message.str());
            }
            return;
        }
        case WioDynamicValueKind::Empty:
        default:
            throw Error(ErrorCode::InvalidArgument, "Wio SDK cannot assign an empty dynamic value to a field.");
        }
    }

    inline WioObject WioFieldAccessor::get_object() const
    {
        ensure_live();
        const auto* typeDescriptor = fieldEntry_ != nullptr ? fieldEntry_->typeDescriptor : nullptr;
        if (typeDescriptor == nullptr || typeDescriptor->kind != WIO_MODULE_TYPE_DESC_OBJECT)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected an object field descriptor.");

        const WioModuleType* nestedType = detail::requireModuleType(api_, typeDescriptor->logicalTypeName, WIO_MODULE_TYPE_OBJECT);
        const std::uintptr_t nestedHandle = detail::getModuleFieldHandle(type_, handle_, name(), bindingKind_);
        return WioObject(api_, nestedType, nestedHandle, false, bindingState_, bindingGeneration_);
    }

    inline WioComponent WioFieldAccessor::get_component() const
    {
        ensure_live();
        const auto* typeDescriptor = fieldEntry_ != nullptr ? fieldEntry_->typeDescriptor : nullptr;
        if (typeDescriptor == nullptr || typeDescriptor->kind != WIO_MODULE_TYPE_DESC_COMPONENT)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a component field descriptor.");

        const WioModuleType* nestedType = detail::requireModuleType(api_, typeDescriptor->logicalTypeName, WIO_MODULE_TYPE_COMPONENT);
        const std::uintptr_t nestedHandle = detail::getModuleFieldHandle(type_, handle_, name(), bindingKind_);
        return WioComponent(api_, nestedType, nestedHandle, false, bindingState_, bindingGeneration_);
    }

    inline WioEnum WioFieldAccessor::get_enum() const
    {
        ensure_live();
        if (!info_.is_enum())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected an enum field descriptor.");
        return WioEnum(type(), get_scalar_value());
    }

    inline void WioFieldAccessor::set_enum(WioEnum value) const
    {
        ensure_live();
        if (!info_.is_enum())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected an enum field descriptor.");
        if (!value || value.type().logical_name() != type().logical_name())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK enum field assignment type mismatch.");
        set_scalar_value(value.scalar_value());
    }

    inline WioFlagset WioFieldAccessor::get_flagset() const
    {
        ensure_live();
        if (!info_.is_flagset())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a flagset field descriptor.");
        return WioFlagset(type(), get_scalar_value());
    }

    inline void WioFieldAccessor::set_flagset(WioFlagset value) const
    {
        ensure_live();
        if (!info_.is_flagset())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a flagset field descriptor.");
        if (!value || value.type().logical_name() != type().logical_name())
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK flagset field assignment type mismatch.");
        set_scalar_value(value.scalar_value());
    }

    inline void WioFieldAccessor::set_object(const WioObject& value) const
    {
        ensure_live();
        const auto* typeDescriptor = fieldEntry_ != nullptr ? fieldEntry_->typeDescriptor : nullptr;
        if (typeDescriptor == nullptr || typeDescriptor->kind != WIO_MODULE_TYPE_DESC_OBJECT)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected an object field descriptor.");

        if (!value || value.descriptor().logicalName == nullptr || std::string_view(value.descriptor().logicalName) != std::string_view(typeDescriptor->logicalTypeName))
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK object field assignment type mismatch.");

        detail::setModuleFieldValue(type_, handle_, name(), value.handle(), bindingKind_);
    }

    inline void WioFieldAccessor::set_component(const WioComponent& value) const
    {
        ensure_live();
        const auto* typeDescriptor = fieldEntry_ != nullptr ? fieldEntry_->typeDescriptor : nullptr;
        if (typeDescriptor == nullptr || typeDescriptor->kind != WIO_MODULE_TYPE_DESC_COMPONENT)
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK expected a component field descriptor.");

        if (!value || value.descriptor().logicalName == nullptr || std::string_view(value.descriptor().logicalName) != std::string_view(typeDescriptor->logicalTypeName))
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK component field assignment type mismatch.");

        detail::setModuleFieldValue(type_, handle_, name(), value.handle(), bindingKind_);
    }

    inline WioObject WioObject::get_object(std::string_view fieldName) const
    {
        return field(fieldName).get_object();
    }

    inline WioComponent WioObject::get_component(std::string_view fieldName) const
    {
        return field(fieldName).get_component();
    }

    inline void WioObject::set_object(std::string_view fieldName, const WioObject& value) const
    {
        field(fieldName).set_object(value);
    }

    inline void WioObject::set_component(std::string_view fieldName, const WioComponent& value) const
    {
        field(fieldName).set_component(value);
    }

    inline WioObject WioComponent::get_object(std::string_view fieldName) const
    {
        return field(fieldName).get_object();
    }

    inline WioComponent WioComponent::get_component(std::string_view fieldName) const
    {
        return field(fieldName).get_component();
    }

    inline void WioComponent::set_object(std::string_view fieldName, const WioObject& value) const
    {
        field(fieldName).set_object(value);
    }

    inline void WioComponent::set_component(std::string_view fieldName, const WioComponent& value) const
    {
        field(fieldName).set_component(value);
    }

    class UniqueNativeResource
    {
    public:
        UniqueNativeResource() noexcept = default;

        explicit UniqueNativeResource(WioOwnedNativeResource resource)
            : resource_(resource)
        {
            if (resource_.state != nullptr && resource_.release == nullptr)
            {
                resource_ = {};
                throw Error(ErrorCode::InvalidArgument,
                    "An owned native resource requires a release operation.");
            }
        }

        UniqueNativeResource(const UniqueNativeResource&) = delete;
        UniqueNativeResource& operator=(const UniqueNativeResource&) = delete;

        UniqueNativeResource(UniqueNativeResource&& other) noexcept
            : resource_(WioTakeNativeResource(&other.resource_))
        {
        }

        UniqueNativeResource& operator=(UniqueNativeResource&& other) noexcept
        {
            if (this == &other)
                return *this;
            reset();
            resource_ = WioTakeNativeResource(&other.resource_);
            return *this;
        }

        ~UniqueNativeResource() { reset(); }

        [[nodiscard]] explicit operator bool() const noexcept { return resource_.state != nullptr; }
        [[nodiscard]] void* get() const noexcept { return resource_.state; }
        [[nodiscard]] std::string_view type_name() const noexcept
        {
            return resource_.typeName == nullptr ? std::string_view{} : std::string_view(resource_.typeName);
        }
        [[nodiscard]] bool release_is_thread_safe() const noexcept
        {
            return (resource_.flags & WIO_NATIVE_RESOURCE_RELEASE_THREAD_SAFE) != 0u;
        }
        [[nodiscard]] WioBorrowedNativeResource borrow() const noexcept
        {
            return WioBorrowNativeResource(&resource_);
        }
        [[nodiscard]] WioOwnedNativeResource into_abi() noexcept
        {
            return WioTakeNativeResource(&resource_);
        }

        void reset(WioOwnedNativeResource replacement = {}) noexcept
        {
            WioReleaseNativeResource(&resource_);
            resource_ = replacement;
        }

    private:
        WioOwnedNativeResource resource_{};
    };

    template <typename Signature>
    class HostCallback;

    template <typename TReturn, typename... TArgs>
    class HostCallback<TReturn(TArgs...)>
    {
    public:
        explicit HostCallback(std::function<TReturn(TArgs...)> callback, const bool threadSafe = false)
            : state_(new State(std::move(callback), threadSafe))
        {
            if (!state_->callback)
            {
                delete state_;
                state_ = nullptr;
                throw Error(ErrorCode::InvalidArgument, "Wio host callback cannot be empty.");
            }
        }

        HostCallback() = default;
        HostCallback(const HostCallback& other) noexcept : state_(other.state_) { retain_state(state_); }
        HostCallback& operator=(const HostCallback& other) noexcept
        {
            if (this == &other)
                return *this;
            release_state(state_);
            state_ = other.state_;
            retain_state(state_);
            return *this;
        }
        HostCallback(HostCallback&& other) noexcept : state_(std::exchange(other.state_, nullptr)) {}
        HostCallback& operator=(HostCallback&& other) noexcept
        {
            if (this == &other)
                return *this;
            release_state(state_);
            state_ = std::exchange(other.state_, nullptr);
            return *this;
        }
        ~HostCallback() { release_state(state_); }

        [[nodiscard]] explicit operator bool() const noexcept { return state_ != nullptr; }

        // The returned descriptor borrows this wrapper's reference. Native
        // code must retain it before storing it beyond the current call.
        [[nodiscard]] WioHostCallback borrowed() const noexcept
        {
            static const std::array<WioAbiType, sizeof...(TArgs)> parameterTypes{
                detail::getAbiType<TArgs>()...
            };
            return WioHostCallback{
                state_,
                detail::getAbiType<TReturn>(),
                static_cast<std::uint32_t>(parameterTypes.size()),
                parameterTypes.empty() ? nullptr : parameterTypes.data(),
                static_cast<std::uint32_t>(WIO_CALLBACK_CONTAINS_FAILURES |
                    WIO_CALLBACK_RETAINABLE_USERDATA |
                    (state_ != nullptr && state_->threadSafe ? WIO_CALLBACK_THREAD_SAFE : 0u)),
                &retain_abi,
                &release_abi,
                &invoke_abi,
                &last_error_abi
            };
        }

        // Returns one independently owned ABI reference. Pair it with
        // WioReleaseHostCallback when the native registration is removed.
        [[nodiscard]] WioHostCallback retained() const noexcept
        {
            WioHostCallback descriptor = borrowed();
            WioRetainHostCallback(&descriptor);
            return descriptor;
        }

    private:
        struct State
        {
            State(std::function<TReturn(TArgs...)> value, const bool safe)
                : callback(std::move(value)), threadSafe(safe) {}

            std::atomic<std::uint64_t> references{1u};
            std::function<TReturn(TArgs...)> callback;
            bool threadSafe = false;
            mutable std::mutex errorMutex{};
            std::string lastError{};
        };

        static void retain_state(State* state) noexcept
        {
            if (state != nullptr)
                state->references.fetch_add(1u, std::memory_order_relaxed);
        }

        static void release_state(State* state) noexcept
        {
            if (state != nullptr && state->references.fetch_sub(1u, std::memory_order_acq_rel) == 1u)
                delete state;
        }

        static void retain_abi(void* opaque) noexcept { retain_state(static_cast<State*>(opaque)); }
        static void release_abi(void* opaque) noexcept { release_state(static_cast<State*>(opaque)); }

        template <size_t... Indices>
        static std::int32_t invoke_values(State* state,
                                          const WioValue* args,
                                          WioValue* outResult,
                                          std::index_sequence<Indices...>)
        {
            if constexpr (std::is_void_v<TReturn>)
            {
                state->callback(detail::fromWioValue<TArgs>(args[Indices])...);
                if (outResult != nullptr)
                    outResult->type = WIO_ABI_VOID;
            }
            else
            {
                const TReturn result = state->callback(detail::fromWioValue<TArgs>(args[Indices])...);
                *outResult = detail::toWioValue(result);
            }
            return WIO_CALLBACK_OK;
        }

        static std::int32_t invoke_abi(void* opaque,
                                       const WioValue* args,
                                       const std::uint32_t argCount,
                                       WioValue* outResult) noexcept
        {
            auto* state = static_cast<State*>(opaque);
            if (state == nullptr || argCount != sizeof...(TArgs) || (argCount > 0u && args == nullptr))
                return WIO_CALLBACK_BAD_ARGUMENTS;
            if constexpr (!std::is_void_v<TReturn>)
            {
                if (outResult == nullptr)
                    return WIO_CALLBACK_RESULT_REQUIRED;
            }
            const std::array<WioAbiType, sizeof...(TArgs)> expected{ detail::getAbiType<TArgs>()... };
            for (size_t index = 0; index < expected.size(); ++index)
            {
                if (args[index].type != expected[index])
                    return WIO_CALLBACK_TYPE_MISMATCH;
            }
            try
            {
                return invoke_values(state, args, outResult, std::index_sequence_for<TArgs...>{});
            }
            catch (const std::exception& error)
            {
                std::lock_guard lock(state->errorMutex);
                state->lastError = error.what();
                return WIO_CALLBACK_FAULTED;
            }
            catch (...)
            {
                std::lock_guard lock(state->errorMutex);
                state->lastError = "unhandled non-standard callback exception";
                return WIO_CALLBACK_FAULTED;
            }
        }

        static const char* last_error_abi(const void* opaque) noexcept
        {
            const auto* state = static_cast<const State*>(opaque);
            if (state == nullptr)
                return "callback state is null";
            thread_local std::string snapshot;
            std::lock_guard lock(state->errorMutex);
            snapshot = state->lastError;
            return snapshot.c_str();
        }

        State* state_ = nullptr;
    };

    template <typename Signature>
    auto wio_load_export(const WioModuleApi* api, std::string_view logicalName) -> typename detail::FunctionTraits<Signature>::StdFunction;

    template <typename Signature>
    auto wio_load_command(const WioModuleApi* api, std::string_view commandName) -> typename detail::FunctionTraits<Signature>::StdFunction;

    template <typename Signature>
    auto wio_load_event_hook(const WioModuleApi* api, std::string_view hookName) -> typename detail::FunctionTraits<Signature>::StdFunction;

    template <typename Signature>
    auto wio_load_event(const WioModuleApi* api, std::string_view eventName) -> typename detail::FunctionTraits<Signature>::StdFunction;

    template <typename Signature>
    auto wio_load_function(const WioModuleApi* api, std::string_view name) -> typename detail::FunctionTraits<Signature>::StdFunction;

    [[nodiscard]] WioObjectType wio_load_object(const WioModuleApi* api, std::string_view logicalName);
    [[nodiscard]] WioComponentType wio_load_component(const WioModuleApi* api, std::string_view logicalName);

    struct ModuleInfo
    {
        std::uint32_t descriptor_version = 0u;
        std::uint32_t descriptor_size = 0u;
        std::uint32_t capabilities = 0u;
        std::optional<ProductVersion> product_version{};
        std::uint32_t state_schema_version = 0u;
        std::vector<std::string> exports{};
        std::vector<std::string> commands{};
        std::vector<std::string> event_hooks{};
        std::vector<std::string> types{};
        std::vector<std::string> async_exports{};
        std::optional<std::string> application{};

        [[nodiscard]] bool has_capability(const WioModuleCapability capability) const noexcept
        {
            return (capabilities & static_cast<std::uint32_t>(capability)) != 0u;
        }
    };

    [[nodiscard]] inline ModuleInfo inspect_module_api(const WioModuleApi* api)
    {
        detail::validateModuleApi(api);
        ModuleInfo info{};
        info.descriptor_version = api->descriptorVersion;
        info.descriptor_size = api->descriptorSize;
        info.capabilities = api->capabilities;
        info.state_schema_version = api->stateSchemaVersion;
        if (detail::hasCapability(api, WIO_MODULE_CAP_PRODUCT_VERSION))
            info.product_version = ProductVersion{ api->productVersion.major, api->productVersion.minor, api->productVersion.patch, {} };

        info.exports.reserve(api->exportCount);
        for (std::uint32_t index = 0u; index < api->exportCount; ++index)
            info.exports.emplace_back(api->exports[index].logicalName);
        info.commands.reserve(api->commandCount);
        for (std::uint32_t index = 0u; index < api->commandCount; ++index)
            info.commands.emplace_back(api->commands[index].commandName);
        info.event_hooks.reserve(api->eventHookCount);
        for (std::uint32_t index = 0u; index < api->eventHookCount; ++index)
            info.event_hooks.emplace_back(api->eventHooks[index].hookName);
        info.types.reserve(api->typeCount);
        for (std::uint32_t index = 0u; index < api->typeCount; ++index)
            info.types.emplace_back(api->types[index].logicalName);
        info.async_exports.reserve(api->asyncExportCount);
        for (std::uint32_t index = 0u; index < api->asyncExportCount; ++index)
            info.async_exports.emplace_back(api->asyncExports[index].logicalName);
        if (detail::hasCapability(api, WIO_MODULE_CAP_APPLICATION_HOST_V1) &&
            api->application != nullptr && api->application->logicalName != nullptr)
            info.application = api->application->logicalName;
        return info;
    }

    enum class AsyncTaskState
    {
        Pending,
        Ready,
        Cancelled,
        Faulted
    };

    enum class AsyncCompletionTarget
    {
        CurrentExecutor,
        MainExecutor
    };

    template <typename T>
    class AsyncTask
    {
    public:
        AsyncTask() = default;

        AsyncTask(const AsyncTask& other)
            : handle_(other.handle_),
              bindingState_(other.bindingState_),
              bindingGeneration_(other.bindingGeneration_),
              libraryLease_(other.libraryLease_)
        {
            retain();
        }

        AsyncTask& operator=(const AsyncTask& other)
        {
            if (this == &other)
                return *this;
            reset();
            handle_ = other.handle_;
            bindingState_ = other.bindingState_;
            bindingGeneration_ = other.bindingGeneration_;
            libraryLease_ = other.libraryLease_;
            retain();
            return *this;
        }

        AsyncTask(AsyncTask&& other) noexcept
        {
            *this = std::move(other);
        }

        AsyncTask& operator=(AsyncTask&& other) noexcept
        {
            if (this == &other)
                return *this;
            reset();
            handle_ = other.handle_;
            bindingState_ = std::move(other.bindingState_);
            bindingGeneration_ = other.bindingGeneration_;
            libraryLease_ = std::move(other.libraryLease_);
            other.handle_ = {};
            other.bindingGeneration_ = 0u;
            return *this;
        }

        ~AsyncTask()
        {
            reset();
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return handle_.state != nullptr && handle_.ops != nullptr;
        }

        [[nodiscard]] AsyncTaskState status() const
        {
            require_operation("status");
            switch (handle_.ops->status(handle_.state))
            {
            case WIO_ASYNC_TASK_READY: return AsyncTaskState::Ready;
            case WIO_ASYNC_TASK_CANCELLED: return AsyncTaskState::Cancelled;
            case WIO_ASYNC_TASK_FAULTED: return AsyncTaskState::Faulted;
            case WIO_ASYNC_TASK_PENDING:
            default: return AsyncTaskState::Pending;
            }
        }

        [[nodiscard]] bool ready() const { return status() != AsyncTaskState::Pending; }
        [[nodiscard]] bool cancelled() const { return status() == AsyncTaskState::Cancelled; }
        [[nodiscard]] bool faulted() const { return status() == AsyncTaskState::Faulted; }

        void cancel()
        {
            require_operation("cancel");
            handle_.ops->cancel(handle_.state);
        }

        template <typename TRep, typename TPeriod>
        [[nodiscard]] bool wait_for(const std::chrono::duration<TRep, TPeriod>& timeout)
        {
            require_operation("wait_for");
            const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(timeout);
            const std::uint64_t count = milliseconds.count() <= 0
                ? 0u
                : static_cast<std::uint64_t>(milliseconds.count());
            const std::int32_t operation = handle_.ops->waitFor(handle_.state, count);
            if (operation == WIO_ASYNC_TIMED_OUT)
                return false;
            if (operation == WIO_ASYNC_CANCELLED || operation == WIO_ASYNC_FAULTED)
                return true;
            accept_operation(operation, "wait_for");
            return true;
        }

        template <typename TRep, typename TPeriod>
        [[nodiscard]] bool wait_until_or_cancel(const std::chrono::duration<TRep, TPeriod>& timeout)
        {
            if (wait_for(timeout))
                return true;
            cancel();
            return false;
        }

        template <typename U = T>
            requires (!std::is_void_v<U>)
        [[nodiscard]] U get()
        {
            require_operation("get");
            WioValue result{};
            accept_operation(handle_.ops->getResult(handle_.state, &result), "get");
            return detail::fromWioValue<U>(result);
        }

        template <typename U = T>
            requires (std::is_void_v<U>)
        void get()
        {
            require_operation("get");
            WioValue result{};
            accept_operation(handle_.ops->getResult(handle_.state, &result), "get");
            if (result.type != WIO_ABI_VOID)
                throw Error(ErrorCode::SignatureMismatch, "Wio async task returned a non-void result to a void host binding.");
        }

        template <typename U = T>
            requires (!std::is_void_v<U>)
        [[nodiscard]] std::optional<U> poll()
        {
            const AsyncTaskState current = status();
            if (current == AsyncTaskState::Pending)
                return std::nullopt;
            return get<U>();
        }

        void on_complete(std::function<void(AsyncTaskState)> callback,
                         const AsyncCompletionTarget target = AsyncCompletionTarget::CurrentExecutor)
        {
            require_operation("on_complete");
            if (!callback)
                throw Error(ErrorCode::InvalidArgument, "Wio async completion callback cannot be empty.");
            auto* context = new CompletionContext{std::move(callback)};
            const auto abiTarget = target == AsyncCompletionTarget::MainExecutor
                ? WIO_ASYNC_COMPLETION_MAIN_EXECUTOR
                : WIO_ASYNC_COMPLETION_CURRENT_EXECUTOR;
            const std::int32_t operation = handle_.ops->onComplete(
                handle_.state, &complete_callback, context, abiTarget);
            if (operation != WIO_ASYNC_OK)
            {
                delete context;
                accept_operation(operation, "on_complete");
            }
        }

        [[nodiscard]] std::string last_error() const
        {
            if (!*this || handle_.ops->lastError == nullptr)
                return {};
            const char* error = handle_.ops->lastError(handle_.state);
            return error != nullptr ? std::string(error) : std::string{};
        }

    private:
        friend class Module;

        struct CompletionContext
        {
            std::function<void(AsyncTaskState)> callback;
        };

        AsyncTask(WioAsyncTaskHandle handle,
                  std::shared_ptr<detail::BindingState> bindingState,
                  const std::uint64_t bindingGeneration,
                  std::shared_ptr<void> libraryLease)
            : handle_(handle),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              libraryLease_(std::move(libraryLease))
        {
            try
            {
                validate_handle();
            }
            catch (...)
            {
                if (handle_.state != nullptr && handle_.ops != nullptr && handle_.ops->release != nullptr)
                    handle_.ops->release(handle_.state);
                handle_ = {};
                throw;
            }
        }

        static void complete_callback(void* opaque, const WioAsyncTaskStatus status) noexcept
        {
            std::unique_ptr<CompletionContext> context(static_cast<CompletionContext*>(opaque));
            if (!context || !context->callback)
                return;
            AsyncTaskState state = AsyncTaskState::Pending;
            switch (status)
            {
            case WIO_ASYNC_TASK_READY: state = AsyncTaskState::Ready; break;
            case WIO_ASYNC_TASK_CANCELLED: state = AsyncTaskState::Cancelled; break;
            case WIO_ASYNC_TASK_FAULTED: state = AsyncTaskState::Faulted; break;
            case WIO_ASYNC_TASK_PENDING: state = AsyncTaskState::Pending; break;
            }
            try { context->callback(state); }
            catch (...) { }
        }

        void validate_handle() const
        {
            if (handle_.state == nullptr || handle_.ops == nullptr ||
                handle_.ops->retain == nullptr || handle_.ops->release == nullptr ||
                handle_.ops->status == nullptr || handle_.ops->cancel == nullptr ||
                handle_.ops->waitFor == nullptr || handle_.ops->getResult == nullptr ||
                handle_.ops->onComplete == nullptr || handle_.ops->lastError == nullptr)
                throw Error(ErrorCode::InvalidApiDescriptor, "Wio async export returned an incomplete task handle.");
            if (handle_.resultType != detail::getAbiType<T>())
                throw Error(ErrorCode::SignatureMismatch, "Wio async task result type does not match the requested host type.");
        }

        void require_operation(const std::string_view operation) const
        {
            if (!*this)
                throw Error(ErrorCode::LifecycleFailed, "Wio async task is empty.");
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "async task", operation);
        }

        void accept_operation(const std::int32_t operation, const std::string_view name) const
        {
            if (operation == WIO_ASYNC_OK)
                return;
            std::ostringstream message;
            message << "Wio async task " << name << " failed with status " << operation;
            const std::string detail = last_error();
            if (!detail.empty())
                message << ": " << detail;
            message << '.';
            throw Error(operation == WIO_ASYNC_TYPE_MISMATCH
                ? ErrorCode::SignatureMismatch
                : ErrorCode::InvokeFailed, message.str());
        }

        void retain() noexcept
        {
            if (*this)
                handle_.ops->retain(handle_.state);
        }

        void reset() noexcept
        {
            if (*this)
                handle_.ops->release(handle_.state);
            handle_ = {};
            bindingState_.reset();
            libraryLease_.reset();
            bindingGeneration_ = 0u;
        }

        WioAsyncTaskHandle handle_{};
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::shared_ptr<void> libraryLease_{};
    };

    enum class ApplicationFrameStatus
    {
        Running,
        ExitRequested
    };

    class ApplicationHost
    {
    public:
        ApplicationHost() = default;
        ApplicationHost(const ApplicationHost&) = delete;
        ApplicationHost& operator=(const ApplicationHost&) = delete;

        ApplicationHost(ApplicationHost&& other) noexcept
        {
            *this = std::move(other);
        }

        ApplicationHost& operator=(ApplicationHost&& other) noexcept
        {
            if (this == &other)
                return *this;
            reset();
            descriptor_ = other.descriptor_;
            storage_ = other.storage_;
            bindingState_ = std::move(other.bindingState_);
            bindingGeneration_ = other.bindingGeneration_;
            libraryLease_ = std::move(other.libraryLease_);
            ownerThread_ = other.ownerThread_;
            started_ = other.started_;
            closed_ = other.closed_;

            other.descriptor_ = nullptr;
            other.storage_ = nullptr;
            other.bindingGeneration_ = 0u;
            other.started_ = false;
            other.closed_ = true;
            return *this;
        }

        ~ApplicationHost()
        {
            reset();
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return descriptor_ != nullptr && storage_ != nullptr;
        }

        [[nodiscard]] std::string_view name() const noexcept
        {
            return descriptor_ != nullptr && descriptor_->logicalName != nullptr
                ? std::string_view(descriptor_->logicalName)
                : std::string_view{};
        }

        [[nodiscard]] bool started() const noexcept { return started_; }
        [[nodiscard]] bool closed() const noexcept { return closed_; }

        [[nodiscard]] std::span<const WioApplicationStageDescriptor> stages() const noexcept
        {
            if (descriptor_ == nullptr || descriptor_->stages == nullptr)
                return {};
            return { descriptor_->stages, descriptor_->stageCount };
        }

        void start()
        {
            require_operation("start");
            if (started_ || closed_)
                throw Error(ErrorCode::LifecycleFailed, "Wio application start() requires a fresh host state.");
            const std::int32_t status = descriptor_->start(storage_);
            if (status == WIO_APPLICATION_FAULTED)
                closed_ = true;
            accept_status(status, "start", true, false);
            started_ = true;
        }

        [[nodiscard]] ApplicationFrameStatus update(const double deltaSeconds = 0.0)
        {
            require_operation("update");
            if (!started_ || closed_)
                throw Error(ErrorCode::LifecycleFailed, "Wio application update() requires a started, open host state.");
            const std::int32_t status = descriptor_->update(storage_, deltaSeconds);
            accept_status(status, "update", true, false);
            return status == WIO_APPLICATION_EXIT_REQUESTED
                ? ApplicationFrameStatus::ExitRequested
                : ApplicationFrameStatus::Running;
        }

        void request_exit(const std::int32_t exitCode = 0)
        {
            require_operation("request_exit");
            if (closed_)
                throw Error(ErrorCode::LifecycleFailed, "Wio application request_exit() cannot target a closed host state.");
            accept_status(descriptor_->requestExit(storage_, exitCode), "request_exit", true, false);
        }

        void close()
        {
            require_operation("close");
            if (closed_)
                return;
            if (!started_)
                throw Error(ErrorCode::LifecycleFailed, "Wio application close() requires start() to complete first.");
            const std::int32_t status = descriptor_->close(storage_);
            accept_status(status, "close", false, true);
            closed_ = true;
        }

        [[nodiscard]] bool exit_requested() const
        {
            require_operation("exit_requested");
            return descriptor_->exitRequested(storage_);
        }

        [[nodiscard]] std::int32_t exit_code() const
        {
            require_operation("exit_code");
            return descriptor_->exitCode(storage_);
        }

        [[nodiscard]] std::uint64_t pump_main()
        {
            require_operation("pump_main");
            return descriptor_->pumpMain(storage_);
        }

        [[nodiscard]] std::string last_error() const
        {
            if (descriptor_ == nullptr || storage_ == nullptr || descriptor_->lastError == nullptr)
                return {};
            const char* message = descriptor_->lastError(storage_);
            return message != nullptr ? std::string(message) : std::string{};
        }

    private:
        friend class Module;

        friend class NativeModule;
        ApplicationHost(const WioApplicationDescriptor* descriptor,
                        std::shared_ptr<detail::BindingState> bindingState,
                        const std::uint64_t bindingGeneration,
                        std::shared_ptr<void> libraryLease)
            : descriptor_(descriptor),
              bindingState_(std::move(bindingState)),
              bindingGeneration_(bindingGeneration),
              libraryLease_(std::move(libraryLease)),
              ownerThread_(std::this_thread::get_id())
        {
            if (descriptor_ == nullptr)
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose an application host descriptor.");

            storage_ = ::operator new(
                static_cast<std::size_t>(descriptor_->stateSize),
                std::align_val_t(static_cast<std::size_t>(descriptor_->stateAlignment))
            );
            const std::int32_t status = descriptor_->construct(storage_);
            if (status != WIO_APPLICATION_OK)
            {
                ::operator delete(storage_, std::align_val_t(static_cast<std::size_t>(descriptor_->stateAlignment)));
                storage_ = nullptr;
                throw Error(ErrorCode::LifecycleFailed, "Wio application state construction failed.");
            }
        }

        void require_operation(const std::string_view operation) const
        {
            if (descriptor_ == nullptr || storage_ == nullptr)
                throw Error(ErrorCode::LifecycleFailed, "Wio application host is empty.");
            detail::requireLiveBinding(bindingState_, bindingGeneration_, "application", name());
            if (ownerThread_ != std::this_thread::get_id())
            {
                std::ostringstream message;
                message << "Wio application " << operation << "() must run on the thread that created the host.";
                throw Error(ErrorCode::LifecycleFailed, message.str());
            }
        }

        void accept_status(const std::int32_t status,
                           const std::string_view operation,
                           const bool allowExit,
                           const bool allowClosed) const
        {
            if (status == WIO_APPLICATION_OK ||
                (allowExit && status == WIO_APPLICATION_EXIT_REQUESTED) ||
                (allowClosed && status == WIO_APPLICATION_ALREADY_CLOSED))
                return;

            std::ostringstream message;
            message << "Wio application " << operation << "() failed with status " << status;
            const std::string detail = last_error();
            if (!detail.empty())
                message << ": " << detail;
            message << '.';
            throw Error(ErrorCode::LifecycleFailed, message.str());
        }

        void reset() noexcept
        {
            if (descriptor_ == nullptr || storage_ == nullptr)
                return;
            if (started_ && !closed_ && ownerThread_ == std::this_thread::get_id())
            {
                try { (void)descriptor_->close(storage_); }
                catch (...) { }
            }
            descriptor_->destroy(storage_);
            ::operator delete(storage_, std::align_val_t(static_cast<std::size_t>(descriptor_->stateAlignment)));
            descriptor_ = nullptr;
            storage_ = nullptr;
            bindingState_.reset();
            libraryLease_.reset();
            bindingGeneration_ = 0u;
            started_ = false;
            closed_ = true;
        }

        const WioApplicationDescriptor* descriptor_ = nullptr;
        void* storage_ = nullptr;
        std::shared_ptr<detail::BindingState> bindingState_{};
        std::uint64_t bindingGeneration_ = 0u;
        std::shared_ptr<void> libraryLease_{};
        std::thread::id ownerThread_{};
        bool started_ = false;
        bool closed_ = false;
    };

    class Module
    {
    public:
        Module() = default;

        Module(const Module&) = delete;
        Module& operator=(const Module&) = delete;

        Module(Module&& other) noexcept
        {
            *this = std::move(other);
        }

        Module& operator=(Module&& other) noexcept
        {
            if (this == &other)
                return *this;

            close();
            handle_ = other.handle_;
            api_ = other.api_;
            globals_ = std::move(other.globals_);
            path_ = std::move(other.path_);
            started_ = other.started_;
            bindingState_ = std::move(other.bindingState_);

            other.handle_ = nullptr;
            other.api_ = nullptr;
            other.started_ = false;
            return *this;
        }

        ~Module()
        {
            close();
        }

        [[nodiscard]] static Module open(const std::filesystem::path& libraryPath)
        {
            if (libraryPath.empty())
                throw Error(ErrorCode::InvalidArgument, "Wio SDK expected a non-empty library path.");

            std::filesystem::path absolutePath = std::filesystem::absolute(libraryPath).make_preferred();
            if (!std::filesystem::exists(absolutePath))
            {
                std::ostringstream message;
                message << "Wio SDK could not find module library '" << absolutePath.string() << "'.";
                throw Error(ErrorCode::LibraryOpenFailed, message.str());
            }

            Module module;
            module.path_ = absolutePath;
            module.handle_ = detail::openLibrary(absolutePath);
            if (module.handle_ == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK failed to open '" << absolutePath.string() << "': "
                        << detail::dynamicLibraryErrorMessage();
                throw Error(ErrorCode::LibraryOpenFailed, message.str());
            }

            if (const auto getGlobals =
                    detail::loadSymbol<WioGetModuleGlobalsApiFn>(module.handle_, "WioGetModuleGlobalsApi"))
            {
                try
                {
                    module.globals_.acquire(getGlobals());
                }
                catch (const std::exception& error)
                {
                    throw Error(ErrorCode::LifecycleFailed, error.what());
                }
            }
            WioModuleGetApiFn getApi = detail::loadSymbol<WioModuleGetApiFn>(module.handle_, "WioModuleGetApi");
            if (getApi == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not load WioModuleGetApi from '" << absolutePath.string() << "': "
                        << detail::dynamicLibraryErrorMessage();
                throw Error(ErrorCode::SymbolLookupFailed, message.str());
            }

            module.api_ = getApi();
            if (module.api_ == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK received a null module API pointer from '" << absolutePath.string() << "'.";
                throw Error(ErrorCode::ApiUnavailable, message.str());
            }

            detail::validateModuleApi(module.api_, absolutePath.string());
            module.bindingState_ = std::make_shared<detail::BindingState>();
            detail::publishBindingState(module.bindingState_, module.api_, absolutePath.string());

            return module;
        }

        [[nodiscard]] static Module load(const std::filesystem::path& libraryPath)
        {
            Module module = open(libraryPath);
            module.start();
            return module;
        }

        void start()
        {
            if (started_)
                return;

            if (api_ == nullptr)
                throw Error(ErrorCode::ApiUnavailable, "Wio SDK module API is not available.");

            if (api_ != nullptr && api_->load != nullptr)
            {
                const std::int32_t status = api_->load();
                if (status != 0)
                {
                    std::ostringstream message;
                    message << "Wio SDK module load failed for '" << path_.string()
                            << "' with status " << status << '.';
                    throw Error(ErrorCode::LifecycleFailed, message.str());
                }
            }

            detail::publishBindingState(bindingState_, api_, path_.string());
            started_ = true;
        }

        void unload() noexcept
        {
            if (!started_)
                return;

            if (api_ != nullptr && api_->unload != nullptr)
                api_->unload();

            detail::retireBindingState(bindingState_);
            started_ = false;
        }

        void close() noexcept
        {
            unload();
            detail::retireBindingState(bindingState_);
            globals_.reset();
            detail::closeLibrary(handle_);
            handle_ = nullptr;
            api_ = nullptr;
            path_.clear();
        }

        [[nodiscard]] const WioModuleApi* raw_api() const noexcept
        {
            return api_;
        }

        [[nodiscard]] const WioModuleApi& api() const
        {
            if (api_ == nullptr)
                throw Error(ErrorCode::ApiUnavailable, "Wio SDK module API is not available.");
            return *api_;
        }

        [[nodiscard]] bool has_api() const noexcept
        {
            return api_ != nullptr;
        }

        [[nodiscard]] ModuleInfo inspect() const
        {
            return inspect_module_api(api_);
        }

        [[nodiscard]] bool has_capability(const WioModuleCapability capability) const noexcept
        {
            return detail::hasCapability(api_, capability);
        }

        [[nodiscard]] std::optional<ProductVersion> module_product_version() const noexcept
        {
            if (!has_capability(WIO_MODULE_CAP_PRODUCT_VERSION))
                return std::nullopt;
            return ProductVersion{ api_->productVersion.major, api_->productVersion.minor, api_->productVersion.patch, {} };
        }

        void validate_api() const
        {
            detail::validateModuleApi(api_, path_.string());
        }

        [[nodiscard]] bool started() const noexcept
        {
            return started_;
        }

        [[nodiscard]] bool supports_save_state() const noexcept
        {
            return api_ != nullptr && api_->saveState != nullptr;
        }

        [[nodiscard]] bool supports_restore_state() const noexcept
        {
            return api_ != nullptr && api_->restoreState != nullptr;
        }

        [[nodiscard]] bool supports_application() const noexcept
        {
            return has_capability(WIO_MODULE_CAP_APPLICATION_HOST_V1) &&
                api_ != nullptr && api_->application != nullptr;
        }

        [[nodiscard]] ApplicationHost application() const
        {
            ensure_binding_live();
            if (!started_)
                throw Error(ErrorCode::LifecycleFailed, "Wio module must be started before creating its application host.");
            if (!supports_application())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose an application host.");

            detail::LibraryHandle leaseHandle = detail::openLibrary(path_);
            if (leaseHandle == nullptr)
                throw Error(ErrorCode::LibraryOpenFailed, "Wio SDK could not retain the module library for an application host.");
            auto lease = std::shared_ptr<void>(reinterpret_cast<void*>(leaseHandle), [leaseHandle](void*) noexcept
            {
                detail::closeLibrary(leaseHandle);
            });
            return ApplicationHost(api_->application, bindingState_, current_binding_generation(), std::move(lease));
        }

        [[nodiscard]] bool supports_async() const noexcept
        {
            return has_capability(WIO_MODULE_CAP_ASYNC_TASK_HOST_V1) && api_ != nullptr &&
                api_->asyncHost != nullptr && api_->asyncExportCount > 0u;
        }

        void bind_async_main() const
        {
            ensure_binding_live();
            if (!supports_async())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose the async task host.");
            api_->asyncHost->bindMain();
        }

        [[nodiscard]] std::uint64_t pump_async_main() const
        {
            ensure_binding_live();
            if (!supports_async())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose the async task host.");
            return api_->asyncHost->pumpMain();
        }

        [[nodiscard]] std::uint64_t pending_async_main() const
        {
            ensure_binding_live();
            if (!supports_async())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose the async task host.");
            return api_->asyncHost->pendingMain();
        }

        void request_async_shutdown() const
        {
            ensure_binding_live();
            if (!supports_async())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose the async task host.");
            api_->asyncHost->requestShutdown();
        }

        template <typename Signature>
        auto load_async(std::string_view logicalName) const
        {
            ensure_binding_live();
            if (!started_)
                throw Error(ErrorCode::LifecycleFailed, "Wio module must be started before loading an async export.");
            if (!supports_async())
                throw Error(ErrorCode::ApiUnavailable, "Wio module does not expose async exports.");
            const std::string ownedName(logicalName);
            const WioModuleAsyncExport* entry = WioFindModuleAsyncExport(api_, ownedName.c_str());
            if (entry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find async export '" << ownedName << "'.";
                throw Error(ErrorCode::ExportNotFound, message.str());
            }
            return bind_async_entry(entry, ownedName, std::type_identity<Signature>{});
        }

        void update(float deltaTime) const
        {
            if (api_ != nullptr && api_->update != nullptr)
                api_->update(deltaTime);
        }

        [[nodiscard]] std::int32_t save_state() const
        {
            if (api_ == nullptr || api_->saveState == nullptr)
                throw Error(ErrorCode::LifecycleFailed, "Wio SDK save_state() is not available for this module.");

            return api_->saveState();
        }

        void restore_state(std::int32_t snapshot) const
        {
            if (api_ == nullptr || api_->restoreState == nullptr)
                throw Error(ErrorCode::LifecycleFailed, "Wio SDK restore_state() is not available for this module.");

            const std::int32_t status = api_->restoreState(snapshot);
            if (status != 0)
            {
                std::ostringstream message;
                message << "Wio SDK restore_state() failed for '" << path_.string()
                        << "' with status " << status << '.';
                throw Error(ErrorCode::LifecycleFailed, message.str());
            }
        }

        template <typename Signature>
        auto load_export(std::string_view logicalName) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            ensure_binding_live();

            const std::string ownedName(logicalName);
            const WioModuleExport* exportEntry = WioFindModuleExport(api_, ownedName.c_str());
            if (exportEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find export '" << ownedName << "'.";
                throw Error(ErrorCode::ExportNotFound, message.str());
            }

            return detail::bindExport<Signature>(
                exportEntry,
                ownedName,
                "export",
                bindingState_,
                current_binding_generation()
            );
        }

        template <typename Signature>
        auto load_command(std::string_view commandName) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            ensure_binding_live();

            const std::string ownedName(commandName);
            const WioModuleCommand* commandEntry = WioFindModuleCommand(api_, ownedName.c_str());
            if (commandEntry == nullptr || commandEntry->exportEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find command '" << ownedName << "'.";
                throw Error(ErrorCode::CommandNotFound, message.str());
            }

            return detail::bindExport<Signature>(
                commandEntry->exportEntry,
                ownedName,
                "command",
                bindingState_,
                current_binding_generation()
            );
        }

        template <typename Signature>
        auto load_event_hook(std::string_view hookName) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            ensure_binding_live();

            const std::string ownedName(hookName);
            const WioModuleEventHook* hookEntry = WioFindModuleEventHook(api_, ownedName.c_str());
            if (hookEntry == nullptr || hookEntry->exportEntry == nullptr)
            {
                std::ostringstream message;
                message << "Wio SDK could not find event hook '" << ownedName << "'.";
                throw Error(ErrorCode::EventHookNotFound, message.str());
            }

            return detail::bindExport<Signature>(
                hookEntry->exportEntry,
                ownedName,
                "event hook",
                bindingState_,
                current_binding_generation()
            );
        }

        template <typename Signature>
        auto load_event(std::string_view eventName) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using Traits = detail::FunctionTraits<Signature>;
            if constexpr (!std::is_void_v<typename Traits::ReturnType>)
            {
                throw Error(ErrorCode::SignatureMismatch, "Wio SDK event broadcasters currently require a void return type.");
            }

            ensure_binding_live();

            const std::string ownedName(eventName);
            bool foundAny = false;
            if (api_->eventHooks != nullptr)
            {
                for (std::uint32_t i = 0; i < api_->eventHookCount; ++i)
                {
                    const WioModuleEventHook& hook = api_->eventHooks[i];
                    if (hook.eventName == nullptr || std::strcmp(hook.eventName, ownedName.c_str()) != 0)
                        continue;

                    foundAny = true;
                    detail::validateExportSignature<Signature>(hook.exportEntry, ownedName, "event hook");
                }
            }

            if (!foundAny)
            {
                std::ostringstream message;
                message << "Wio SDK could not find any event hooks for event '" << ownedName << "'.";
                throw Error(ErrorCode::EventNotFound, message.str());
            }

            const std::uint64_t bindingGeneration = current_binding_generation();
            return typename Traits::StdFunction(
                [api = api_,
                 bindingState = bindingState_,
                 bindingGeneration,
                 ownedName](auto... args) -> void
                {
                    detail::requireLiveBinding(bindingState, bindingGeneration, "event", ownedName);

                    std::array<WioValue, sizeof...(args)> wioArgs{ detail::toWioValue(args)... };
                    const std::int32_t status = WioBroadcastModuleEvent(
                        api,
                        ownedName.c_str(),
                        sizeof...(args) > 0 ? wioArgs.data() : nullptr,
                        static_cast<std::uint32_t>(sizeof...(args))
                    );

                    if (status != WIO_INVOKE_OK)
                    {
                        std::ostringstream message;
                        message << "Wio SDK failed to broadcast event '" << ownedName
                                << "': " << detail::invokeStatusName(status) << '.';
                        throw Error(ErrorCode::InvokeFailed, message.str());
                    }
                }
            );
        }

        template <typename Signature>
        auto load_function(std::string_view name) const -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            ensure_binding_live();

            const std::string ownedName(name);
            const std::uint64_t bindingGeneration = current_binding_generation();

            if (const WioModuleExport* exportEntry = WioFindModuleExport(api_, ownedName.c_str()); exportEntry != nullptr)
            {
                return detail::bindExport<Signature>(
                    exportEntry,
                    ownedName,
                    "export",
                    bindingState_,
                    bindingGeneration
                );
            }

            if (const WioModuleCommand* commandEntry = WioFindModuleCommand(api_, ownedName.c_str());
                commandEntry != nullptr && commandEntry->exportEntry != nullptr)
            {
                return detail::bindExport<Signature>(
                    commandEntry->exportEntry,
                    ownedName,
                    "command",
                    bindingState_,
                    bindingGeneration
                );
            }

            if (const WioModuleEventHook* hookEntry = WioFindModuleEventHook(api_, ownedName.c_str());
                hookEntry != nullptr && hookEntry->exportEntry != nullptr)
            {
                return detail::bindExport<Signature>(
                    hookEntry->exportEntry,
                    ownedName,
                    "event hook",
                    bindingState_,
                    bindingGeneration
                );
            }

            std::ostringstream message;
            message << "Wio SDK could not resolve function '" << ownedName
                    << "' as an export, command, or event hook.";
            throw Error(ErrorCode::ExportNotFound, message.str());
        }

        [[nodiscard]] WioObjectType load_object(std::string_view logicalName) const
        {
            ensure_binding_live();
            return WioObjectType(
                api_,
                detail::requireModuleType(api_, logicalName, WIO_MODULE_TYPE_OBJECT),
                bindingState_,
                current_binding_generation()
            );
        }

        [[nodiscard]] WioComponentType load_component(std::string_view logicalName) const
        {
            ensure_binding_live();
            return WioComponentType(
                api_,
                detail::requireModuleType(api_, logicalName, WIO_MODULE_TYPE_COMPONENT),
                bindingState_,
                current_binding_generation()
            );
        }

    private:
        template <typename TReturn, typename... TArgs>
        auto bind_async_entry(const WioModuleAsyncExport* entry,
                              const std::string& logicalName,
                              std::type_identity<TReturn(TArgs...)>) const
            -> std::function<AsyncTask<TReturn>(TArgs...)>
        {
            const std::array<WioAbiType, sizeof...(TArgs)> expectedParameters{ detail::getAbiType<TArgs>()... };
            if (entry->resultType != detail::getAbiType<TReturn>() ||
                entry->parameterCount != expectedParameters.size())
                throw Error(ErrorCode::SignatureMismatch, "Wio async export signature does not match the requested host signature.");
            for (size_t index = 0; index < expectedParameters.size(); ++index)
            {
                if (entry->parameterTypes[index] != expectedParameters[index])
                    throw Error(ErrorCode::SignatureMismatch, "Wio async export parameter type does not match the requested host signature.");
            }

            const auto bindingState = bindingState_;
            const std::uint64_t bindingGeneration = current_binding_generation();
            const std::filesystem::path modulePath = path_;
            return [entry, logicalName, bindingState, bindingGeneration, modulePath](TArgs... args) -> AsyncTask<TReturn>
            {
                detail::requireLiveBinding(bindingState, bindingGeneration, "async export", logicalName);
                std::array<WioValue, sizeof...(TArgs)> values{ detail::toWioValue(args)... };
                WioAsyncTaskHandle handle{};
                const std::int32_t operation = entry->invoke(
                    values.empty() ? nullptr : values.data(),
                    static_cast<std::uint32_t>(values.size()),
                    &handle);
                if (operation != WIO_ASYNC_OK)
                {
                    std::ostringstream message;
                    message << "Wio async export '" << logicalName << "' failed to create a task with status " << operation << '.';
                    throw Error(ErrorCode::InvokeFailed, message.str());
                }

                detail::LibraryHandle leaseHandle = detail::openLibrary(modulePath);
                if (leaseHandle == nullptr)
                {
                    if (handle.state != nullptr && handle.ops != nullptr && handle.ops->release != nullptr)
                        handle.ops->release(handle.state);
                    throw Error(ErrorCode::LibraryOpenFailed, "Wio SDK could not retain the module library for an async task.");
                }
                auto lease = std::shared_ptr<void>(reinterpret_cast<void*>(leaseHandle), [leaseHandle](void*) noexcept
                {
                    detail::closeLibrary(leaseHandle);
                });
                return AsyncTask<TReturn>(handle, bindingState, bindingGeneration, std::move(lease));
            };
        }

        void ensure_binding_live() const
        {
            if (api_ == nullptr)
                throw Error(ErrorCode::ApiUnavailable, "Wio SDK module API is not available.");
            detail::requireLiveBinding(bindingState_, detail::currentBindingGeneration(bindingState_), "module", path_.string());
        }

        [[nodiscard]] std::uint64_t current_binding_generation() const noexcept
        {
            return detail::currentBindingGeneration(bindingState_);
        }

        detail::LibraryHandle handle_ = nullptr;
        wio::native_abi::ModuleGlobalLease globals_;
        const WioModuleApi* api_ = nullptr;
        std::filesystem::path path_;
        bool started_ = false;
        std::shared_ptr<detail::BindingState> bindingState_{};
    };

    struct HotReloadOptions
    {
        std::filesystem::path stagingDirectory{};
        bool preserveState = true;
        bool invokeUnload = true;
        bool autoReload = false;
    };

    class HotReloadModule
    {
    public:
        explicit HotReloadModule(std::filesystem::path libraryPath, HotReloadOptions options = {})
            : sourcePath_(std::filesystem::absolute(std::move(libraryPath)).make_preferred()),
              options_(std::move(options)),
              autoReloadEnabled_(options_.autoReload)
        {
            if (options_.stagingDirectory.empty())
                options_.stagingDirectory = sourcePath_.parent_path() / ".wio_hot_reload";
        }

        [[nodiscard]] static HotReloadModule load(const std::filesystem::path& libraryPath, HotReloadOptions options = {})
        {
            HotReloadModule module(libraryPath, std::move(options));
            module.start();
            return module;
        }

        void start()
        {
            if (module_.has_api())
                return;

            loadFresh(/*allowRestore=*/false);
        }

        void enable_auto_reload(bool enabled = true) noexcept
        {
            autoReloadEnabled_ = enabled;
        }

        [[nodiscard]] bool auto_reload_enabled() const noexcept
        {
            return autoReloadEnabled_;
        }

        void set_source_path(const std::filesystem::path& libraryPath)
        {
            sourcePath_ = std::filesystem::absolute(libraryPath).make_preferred();
        }

        [[nodiscard]] const std::filesystem::path& source_path() const noexcept
        {
            return sourcePath_;
        }

        [[nodiscard]] std::uint64_t generation() const noexcept
        {
            return generation_;
        }

        [[nodiscard]] const Module& current() const noexcept
        {
            return module_;
        }

        [[nodiscard]] const WioModuleApi* raw_api() const noexcept
        {
            return module_.raw_api();
        }

        void validate_api() const
        {
            module_.validate_api();
        }

        bool reload_if_changed()
        {
            if (sourcePath_.empty() || !std::filesystem::exists(sourcePath_))
                return false;

            const auto writeTime = std::filesystem::last_write_time(sourcePath_);
            if (writeTime <= lastLoadedWriteTime_)
                return false;

            reload();
            return true;
        }

        void reload()
        {
            loadFresh(/*allowRestore=*/true);
        }

        void reload_from(const std::filesystem::path& libraryPath)
        {
            set_source_path(libraryPath);
            reload();
        }

        void update(float deltaTime)
        {
            maybeAutoReload();
            module_.update(deltaTime);
        }

        template <typename Signature>
        auto load_export(std::string_view logicalName) -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using StdFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            std::function<StdFunction(std::string_view)> resolver =
                [this](std::string_view name)
                {
                    maybeAutoReload();
                    return module_.template load_export<Signature>(name);
                };
            return detail::bindReloadable<Signature>(std::move(resolver), std::string(logicalName));
        }

        template <typename Signature>
        auto load_command(std::string_view commandName) -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using StdFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            std::function<StdFunction(std::string_view)> resolver =
                [this](std::string_view name)
                {
                    maybeAutoReload();
                    return module_.template load_command<Signature>(name);
                };
            return detail::bindReloadable<Signature>(std::move(resolver), std::string(commandName));
        }

        template <typename Signature>
        auto load_event_hook(std::string_view hookName) -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using StdFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            std::function<StdFunction(std::string_view)> resolver =
                [this](std::string_view name)
                {
                    maybeAutoReload();
                    return module_.template load_event_hook<Signature>(name);
                };
            return detail::bindReloadable<Signature>(std::move(resolver), std::string(hookName));
        }

        template <typename Signature>
        auto load_event(std::string_view eventName) -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using StdFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            std::function<StdFunction(std::string_view)> resolver =
                [this](std::string_view name)
                {
                    maybeAutoReload();
                    return module_.template load_event<Signature>(name);
                };
            return detail::bindReloadable<Signature>(std::move(resolver), std::string(eventName));
        }

        template <typename Signature>
        auto load_function(std::string_view name) -> typename detail::FunctionTraits<Signature>::StdFunction
        {
            using StdFunction = typename detail::FunctionTraits<Signature>::StdFunction;
            std::function<StdFunction(std::string_view)> resolver =
                [this](std::string_view logicalName)
                {
                    maybeAutoReload();
                    return module_.template load_function<Signature>(logicalName);
                };
            return detail::bindReloadable<Signature>(std::move(resolver), std::string(name));
        }

        [[nodiscard]] WioObjectType load_object(std::string_view logicalName)
        {
            maybeAutoReload();
            return module_.load_object(logicalName);
        }

        [[nodiscard]] WioComponentType load_component(std::string_view logicalName)
        {
            maybeAutoReload();
            return module_.load_component(logicalName);
        }

        [[nodiscard]] ModuleInfo inspect()
        {
            maybeAutoReload();
            return module_.inspect();
        }

        [[nodiscard]] std::optional<ProductVersion> module_product_version()
        {
            maybeAutoReload();
            return module_.module_product_version();
        }

    private:
        void maybeAutoReload()
        {
            if (autoReloadEnabled_)
                reload_if_changed();
        }

        std::filesystem::path stageCopy()
        {
            if (!std::filesystem::exists(sourcePath_))
            {
                std::ostringstream message;
                message << "Wio SDK hot reload source library '" << sourcePath_.string() << "' does not exist.";
                throw Error(ErrorCode::ReloadFailed, message.str());
            }

            std::filesystem::create_directories(options_.stagingDirectory);
            ++generation_;

            std::ostringstream fileName;
            fileName << sourcePath_.stem().string() << ".hot." << generation_ << sourcePath_.extension().string();
            std::filesystem::path stagedPath = (options_.stagingDirectory / fileName.str()).make_preferred();

            std::error_code ec;
            std::filesystem::copy_file(sourcePath_, stagedPath, std::filesystem::copy_options::overwrite_existing, ec);
            if (ec)
            {
                std::ostringstream message;
                message << "Wio SDK failed to stage hot reload copy from '" << sourcePath_.string()
                        << "' to '" << stagedPath.string() << "': " << ec.message();
                throw Error(ErrorCode::IoFailure, message.str());
            }

            stagedArtifacts_.push_back(stagedPath);
            return stagedPath;
        }

        void pruneStagedArtifacts() noexcept
        {
            if (stagedArtifacts_.size() <= 1)
                return;

            for (size_t i = 0; i + 1 < stagedArtifacts_.size(); ++i)
            {
                std::error_code ec;
                std::filesystem::remove(stagedArtifacts_[i], ec);
            }

            stagedArtifacts_.erase(stagedArtifacts_.begin(), stagedArtifacts_.end() - 1);
        }

        void loadFresh(bool allowRestore)
        {
            std::optional<std::int32_t> snapshot;
            if (allowRestore && options_.preserveState && module_.supports_save_state())
                snapshot = module_.save_state();

            if (options_.invokeUnload)
                module_.unload();
            module_.close();

            std::filesystem::path stagedPath = stageCopy();
            Module nextModule = Module::open(stagedPath);

            if (snapshot.has_value() && nextModule.supports_restore_state())
            {
                nextModule.restore_state(*snapshot);
            }
            else
            {
                nextModule.start();
            }

            module_ = std::move(nextModule);
            lastLoadedWriteTime_ = std::filesystem::last_write_time(sourcePath_);
            pruneStagedArtifacts();
        }

        std::filesystem::path sourcePath_;
        HotReloadOptions options_;
        Module module_;
        std::filesystem::file_time_type lastLoadedWriteTime_{};
        bool autoReloadEnabled_ = false;
        std::uint64_t generation_ = 0;
        std::vector<std::filesystem::path> stagedArtifacts_;
    };

    template <typename Signature>
    auto wio_load_export(const WioModuleApi* api, std::string_view logicalName) -> typename detail::FunctionTraits<Signature>::StdFunction
    {
        detail::validateModuleApi(api);

        const std::string ownedName(logicalName);
        const WioModuleExport* exportEntry = WioFindModuleExport(api, ownedName.c_str());
        if (exportEntry == nullptr)
        {
            std::ostringstream message;
            message << "Wio SDK could not find export '" << ownedName << "'.";
            throw Error(ErrorCode::ExportNotFound, message.str());
        }

        return detail::bindExport<Signature>(exportEntry, ownedName, "export");
    }

    template <typename Signature>
    auto wio_load_command(const WioModuleApi* api, std::string_view commandName) -> typename detail::FunctionTraits<Signature>::StdFunction
    {
        detail::validateModuleApi(api);

        const std::string ownedName(commandName);
        const WioModuleCommand* commandEntry = WioFindModuleCommand(api, ownedName.c_str());
        if (commandEntry == nullptr || commandEntry->exportEntry == nullptr)
        {
            std::ostringstream message;
            message << "Wio SDK could not find command '" << ownedName << "'.";
            throw Error(ErrorCode::CommandNotFound, message.str());
        }

        return detail::bindExport<Signature>(commandEntry->exportEntry, ownedName, "command");
    }

    template <typename Signature>
    auto wio_load_event_hook(const WioModuleApi* api, std::string_view hookName) -> typename detail::FunctionTraits<Signature>::StdFunction
    {
        detail::validateModuleApi(api);

        const std::string ownedName(hookName);
        const WioModuleEventHook* hookEntry = WioFindModuleEventHook(api, ownedName.c_str());
        if (hookEntry == nullptr || hookEntry->exportEntry == nullptr)
        {
            std::ostringstream message;
            message << "Wio SDK could not find event hook '" << ownedName << "'.";
            throw Error(ErrorCode::EventHookNotFound, message.str());
        }

        return detail::bindExport<Signature>(hookEntry->exportEntry, ownedName, "event hook");
    }

    template <typename Signature>
    auto wio_load_event(const WioModuleApi* api, std::string_view eventName) -> typename detail::FunctionTraits<Signature>::StdFunction
    {
        using Traits = detail::FunctionTraits<Signature>;
        if constexpr (!std::is_void_v<typename Traits::ReturnType>)
        {
            throw Error(ErrorCode::SignatureMismatch, "Wio SDK event broadcasters currently require a void return type.");
        }

        detail::validateModuleApi(api);

        const std::string ownedName(eventName);
        bool foundAny = false;
        if (api->eventHooks != nullptr)
        {
            for (std::uint32_t i = 0; i < api->eventHookCount; ++i)
            {
                const WioModuleEventHook& hook = api->eventHooks[i];
                if (hook.eventName == nullptr || std::strcmp(hook.eventName, ownedName.c_str()) != 0)
                    continue;

                foundAny = true;
                detail::validateExportSignature<Signature>(hook.exportEntry, ownedName, "event hook");
            }
        }

        if (!foundAny)
        {
            std::ostringstream message;
            message << "Wio SDK could not find any event hooks for event '" << ownedName << "'.";
            throw Error(ErrorCode::EventNotFound, message.str());
        }

        return typename Traits::StdFunction(
            [api, ownedName](auto... args) -> void
            {
                std::array<WioValue, sizeof...(args)> wioArgs{ detail::toWioValue(args)... };
                const std::int32_t status = WioBroadcastModuleEvent(
                    api,
                    ownedName.c_str(),
                    sizeof...(args) > 0 ? wioArgs.data() : nullptr,
                    static_cast<std::uint32_t>(sizeof...(args))
                );

                if (status != WIO_INVOKE_OK)
                {
                    std::ostringstream message;
                    message << "Wio SDK failed to broadcast event '" << ownedName
                            << "': " << detail::invokeStatusName(status) << '.';
                    throw Error(ErrorCode::InvokeFailed, message.str());
                }
            }
        );
    }

    template <typename Signature>
    auto wio_load_function(const WioModuleApi* api, std::string_view name) -> typename detail::FunctionTraits<Signature>::StdFunction
    {
        detail::validateModuleApi(api);

        const std::string ownedName(name);

        if (const WioModuleExport* exportEntry = WioFindModuleExport(api, ownedName.c_str()); exportEntry != nullptr)
            return detail::bindExport<Signature>(exportEntry, ownedName, "export");

        if (const WioModuleCommand* commandEntry = WioFindModuleCommand(api, ownedName.c_str());
            commandEntry != nullptr && commandEntry->exportEntry != nullptr)
        {
            return detail::bindExport<Signature>(commandEntry->exportEntry, ownedName, "command");
        }

        if (const WioModuleEventHook* hookEntry = WioFindModuleEventHook(api, ownedName.c_str());
            hookEntry != nullptr && hookEntry->exportEntry != nullptr)
        {
            return detail::bindExport<Signature>(hookEntry->exportEntry, ownedName, "event hook");
        }

        std::ostringstream message;
        message << "Wio SDK could not resolve function '" << ownedName
                << "' as an export, command, or event hook.";
        throw Error(ErrorCode::ExportNotFound, message.str());
    }

    inline WioObjectType wio_load_object(const WioModuleApi* api, std::string_view logicalName)
    {
        return WioObjectType(api, detail::requireModuleType(api, logicalName, WIO_MODULE_TYPE_OBJECT));
    }

    inline WioComponentType wio_load_component(const WioModuleApi* api, std::string_view logicalName)
    {
        return WioComponentType(api, detail::requireModuleType(api, logicalName, WIO_MODULE_TYPE_COMPONENT));
    }

    inline void validate_module_api(const WioModuleApi* api)
    {
        detail::validateModuleApi(api);
    }

    inline void validate_module_api(const Module& module)
    {
        module.validate_api();
    }

    inline void validate_module_api(const HotReloadModule& module)
    {
        module.validate_api();
    }

}

template <typename Signature>
auto wio_load_export(const WioModuleApi* api, std::string_view logicalName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return wio::sdk::wio_load_export<Signature>(api, logicalName);
}

template <typename Signature>
auto wio_load_export(const wio::sdk::Module& module, std::string_view logicalName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_export<Signature>(logicalName);
}

template <typename Signature>
auto wio_load_export(wio::sdk::HotReloadModule& module, std::string_view logicalName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_export<Signature>(logicalName);
}

inline wio::sdk::WioObjectType wio_load_object(const WioModuleApi* api, std::string_view logicalName)
{
    return wio::sdk::wio_load_object(api, logicalName);
}

inline wio::sdk::WioObjectType wio_load_object(const wio::sdk::Module& module, std::string_view logicalName)
{
    return module.load_object(logicalName);
}

inline wio::sdk::WioObjectType wio_load_object(wio::sdk::HotReloadModule& module, std::string_view logicalName)
{
    return module.load_object(logicalName);
}

inline wio::sdk::WioComponentType wio_load_component(const WioModuleApi* api, std::string_view logicalName)
{
    return wio::sdk::wio_load_component(api, logicalName);
}

inline wio::sdk::WioComponentType wio_load_component(const wio::sdk::Module& module, std::string_view logicalName)
{
    return module.load_component(logicalName);
}

inline wio::sdk::WioComponentType wio_load_component(wio::sdk::HotReloadModule& module, std::string_view logicalName)
{
    return module.load_component(logicalName);
}

inline void wio_validate_module_api(const WioModuleApi* api)
{
    wio::sdk::validate_module_api(api);
}

inline void wio_validate_module_api(const wio::sdk::Module& module)
{
    wio::sdk::validate_module_api(module);
}

inline void wio_validate_module_api(const wio::sdk::HotReloadModule& module)
{
    wio::sdk::validate_module_api(module);
}

template <typename Signature>
auto wio_load_command(const WioModuleApi* api, std::string_view commandName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return wio::sdk::wio_load_command<Signature>(api, commandName);
}

template <typename Signature>
auto wio_load_command(const wio::sdk::Module& module, std::string_view commandName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_command<Signature>(commandName);
}

template <typename Signature>
auto wio_load_command(wio::sdk::HotReloadModule& module, std::string_view commandName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_command<Signature>(commandName);
}

template <typename Signature>
auto wio_load_event_hook(const WioModuleApi* api, std::string_view hookName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return wio::sdk::wio_load_event_hook<Signature>(api, hookName);
}

template <typename Signature>
auto wio_load_event_hook(const wio::sdk::Module& module, std::string_view hookName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_event_hook<Signature>(hookName);
}

template <typename Signature>
auto wio_load_event_hook(wio::sdk::HotReloadModule& module, std::string_view hookName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_event_hook<Signature>(hookName);
}

template <typename Signature>
auto wio_load_event(const WioModuleApi* api, std::string_view eventName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return wio::sdk::wio_load_event<Signature>(api, eventName);
}

template <typename Signature>
auto wio_load_event(const wio::sdk::Module& module, std::string_view eventName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_event<Signature>(eventName);
}

template <typename Signature>
auto wio_load_event(wio::sdk::HotReloadModule& module, std::string_view eventName) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_event<Signature>(eventName);
}

template <typename Signature>
auto wio_load_function(const WioModuleApi* api, std::string_view name) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return wio::sdk::wio_load_function<Signature>(api, name);
}

template <typename Signature>
auto wio_load_function(const wio::sdk::Module& module, std::string_view name) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_function<Signature>(name);
}

template <typename Signature>
auto wio_load_function(wio::sdk::HotReloadModule& module, std::string_view name) -> typename wio::sdk::detail::FunctionTraits<Signature>::StdFunction
{
    return module.template load_function<Signature>(name);
}
