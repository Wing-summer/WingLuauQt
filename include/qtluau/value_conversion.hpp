// Copyright (c) 2026, wingsummer
// SPDX-License-Identifier: BSD-3-Clause
// See LICENSE in the project root for license information.

#ifndef QTLUAU_INCLUDE_QTLUAU_VALUE_CONVERSION_HPP
#define QTLUAU_INCLUDE_QTLUAU_VALUE_CONVERSION_HPP
#include "qtluau/bindings.hpp"
#include "qtluau/integer64.hpp"
#include "qtluau/qobject_value.hpp"
#include "qtluau/widget_wrappers.hpp"
#include <QFlags>
#include <QHash>
#include <QList>
#include <QMap>
#include <QVariant>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace qtluau {
// A QVariant carrier preserves QObject lifetime checks across VM boundaries.
struct QObjectValue {
    QPointer<QObject> object;
    std::function<void()> guard;
    bool readOnly = false;
};
struct VariantBox {
  QVariant value;
  bool isValid() const;
  bool isNull() const;
  std::string typeName() const;
  luabridge::LuaRef toValue(lua_State *L) const;
};
QVariant variantFromLua(const luabridge::LuaRef &value);
luabridge::LuaRef variantToLua(lua_State *L, const QVariant &value);
void pushNullValue(lua_State *L);

template <class T, class Enable = void> struct LuaCodec {
    inline static T read(const luabridge::LuaRef &value) {
        auto result = value.template cast<T>();
        if (!result) {
            throw std::invalid_argument("Expected registered Qt value type");
        }
        return *result;
    }

    inline static luabridge::LuaRef write(lua_State *L, const T &value) {
        return luabridge::LuaRef(L, value);
    }
};
template <class T>
struct LuaCodec<T *, std::enable_if_t<std::is_base_of_v<QObject, T>>> {
    inline static T *read(const luabridge::LuaRef &value) {
        if (value.isNil()) {
            return nullptr;
        }
        QObject *object = nullptr;
        if (auto native = value.template cast<QObjectRef>()) {
            if constexpr (!std::is_const_v<T>) {
                native->requireWritable();
            }
            object = native->get();
        } else if (auto widget = value.template cast<QtWidgetRef>()) {
            object = widget->get();
        } else if (auto layout = value.template cast<QtLayoutRef>()) {
            object = layout->get();
        }
        auto *converted = qobject_cast<T *>(object);
        if (!converted) {
            throw std::invalid_argument("Incompatible QObject argument");
        }
        return converted;
    }

    inline static luabridge::LuaRef write(lua_State *L, T *value,
                                          bool owned = false) {
        if (!value) {
            return luabridge::LuaRef(L);
        }
        if constexpr (std::is_base_of_v<QWidget, T>) {
            pushQtWidget(L, value, owned);
            auto result = luabridge::LuaRef::fromStack(L, -1);
            lua_pop(L, 1);
            return result;
        } else if constexpr (std::is_base_of_v<QLayout, T>) {
            return luabridge::LuaRef(L, QtLayoutRef(value, owned));
        } else {
            return luabridge::LuaRef(L, QObjectRef(value, owned));
        }
    }
};
template <class T>
struct LuaCodec<T, std::enable_if_t<std::is_arithmetic_v<T>>> {
    inline static T read(const luabridge::LuaRef &value) {
        if constexpr (std::is_same_v<T, bool>) {
            if (!value.isBool()) {
                throw std::invalid_argument(
                    "Expected boolean container element");
            }
            return value.template unsafe_cast<bool>();
        } else {
            if constexpr (std::is_integral_v<T>) {
                value.push();
                std::int64_t signedValue = 0;
                std::uint64_t unsignedValue = 0;
                const bool signedInteger =
                    readInteger64(value.state(), -1, signedValue);
                const bool unsignedInteger =
                    readUnsignedInteger64(value.state(), -1, unsignedValue);
                const bool wideInteger = isInteger64(value.state(), -1);
                lua_pop(value.state(), 1);
                if (wideInteger) {
                    if constexpr (std::is_signed_v<T>) {
                        if (signedInteger &&
                            signedValue >= std::numeric_limits<T>::lowest() &&
                            signedValue <= std::numeric_limits<T>::max()) {
                            return static_cast<T>(signedValue);
                        }
                    } else if (unsignedInteger &&
                               unsignedValue <= std::numeric_limits<T>::max()) {
                        return static_cast<T>(unsignedValue);
                    }
                    throw std::invalid_argument(
                        "Integer is outside the target range");
                }
                if (value.template isInstance<VariantBox>()) {
                    const auto boxed = value.template cast<VariantBox>();
                    const auto type = boxed->value.metaType().id();
                    if (type == QMetaType::ULongLong ||
                        type == QMetaType::ULong) {
                        const auto number = boxed->value.toULongLong();
                        if (number <= static_cast<qulonglong>(
                                          std::numeric_limits<T>::max())) {
                            return static_cast<T>(number);
                        }
                    } else if (type == QMetaType::LongLong ||
                               type == QMetaType::Long) {
                        const auto number = boxed->value.toLongLong();
                        if constexpr (std::is_signed_v<T>) {
                            if (number >= std::numeric_limits<T>::lowest() &&
                                number <= std::numeric_limits<T>::max()) {
                                return static_cast<T>(number);
                            }
                        } else if (number >= 0 &&
                                   static_cast<qulonglong>(number) <=
                                       std::numeric_limits<T>::max()) {
                            return static_cast<T>(number);
                        }
                    }
                    throw std::invalid_argument(
                        "Integer variant is outside the target range");
                }
            }
            if (!value.isNumber()) {
                throw std::invalid_argument(
                    "Expected numeric container element");
            }
            const double number = value.template unsafe_cast<double>();
            if (!std::isfinite(number)) {
                throw std::invalid_argument("Non-finite container element");
            }
            if constexpr (std::is_integral_v<T>) {
                if (std::floor(number) != number ||
                    std::abs(number) > static_cast<double>(MaxSafeInteger)) {
                    throw std::invalid_argument(
                        "Container integer is out of range or not exact");
                }
                const auto integer = qint64(number);
                if constexpr (std::is_signed_v<T>) {
                    if (integer >= std::numeric_limits<T>::lowest() &&
                        integer <= std::numeric_limits<T>::max()) {
                        return T(integer);
                    }
                } else if (integer >= 0 &&
                           quint64(integer) <= std::numeric_limits<T>::max()) {
                    return T(integer);
                }
                throw std::invalid_argument(
                    "Container integer is out of range or not exact");
            } else if (std::abs(static_cast<long double>(number)) >
                       std::numeric_limits<T>::max()) {
                throw std::invalid_argument("Container number is out of range");
            }
            return static_cast<T>(number);
        }
    }

    inline static luabridge::LuaRef write(lua_State *L, T value) {
        return variantToLua(L, QVariant::fromValue(value));
    }
};
template <> struct LuaCodec<QVariant> {
    inline static QVariant read(const luabridge::LuaRef &value) {
        return variantFromLua(value);
    }

    inline static luabridge::LuaRef write(lua_State *L, const QVariant &value) {
        return variantToLua(L, value);
    }
};
template <class T> struct LuaCodec<T, std::enable_if_t<std::is_enum_v<T>>> {
    inline static T read(const luabridge::LuaRef &value) {
        return static_cast<T>(LuaCodec<std::underlying_type_t<T>>::read(value));
    }

    inline static luabridge::LuaRef write(lua_State *L, T value) {
        return LuaCodec<std::underlying_type_t<T>>::write(
            L, static_cast<std::underlying_type_t<T>>(value));
    }
};
template <class Enum> struct LuaCodec<QFlags<Enum>> {
    using Flags = QFlags<Enum>;

    inline static Flags read(const luabridge::LuaRef &value) {
        return Flags::fromInt(LuaCodec<typename Flags::Int>::read(value));
    }

    inline static luabridge::LuaRef write(lua_State *L, Flags value) {
        return LuaCodec<typename Flags::Int>::write(L, value.toInt());
    }
};
template <> struct LuaCodec<std::string> {
  static std::string read(const luabridge::LuaRef &value);
  static luabridge::LuaRef write(lua_State *L, const std::string &value);
};
template <> struct LuaCodec<QString> {
  static QString read(const luabridge::LuaRef &value);
  static luabridge::LuaRef write(lua_State *L, const QString &value);
};
template <> struct LuaCodec<QByteArray> {
  static QByteArray read(const luabridge::LuaRef &value);
  static luabridge::LuaRef write(lua_State *L, const QByteArray &value);
};
template <class T> struct LuaCodec<QList<T>> {
    inline static QList<T> read(const luabridge::LuaRef &value) {
        if (!value.isTable()) {
            throw std::invalid_argument("Expected dense sequence table");
        }
        const int size = value.length();
        int count = 0;
        for (luabridge::Iterator it(value); !it.isNil(); ++it) {
            const auto key = it.key();
            if (!key.isNumber()) {
                throw std::invalid_argument("Expected dense sequence table");
            }
            const auto index = key.template unsafe_cast<double>();
            if (!std::isfinite(index) || std::floor(index) != index ||
                index < 1 || index > size) {
                throw std::invalid_argument("Expected dense sequence table");
            }
            ++count;
        }
        if (count != size) {
            throw std::invalid_argument("Expected dense sequence table");
        }
        QList<T> result;
        for (int i = 1; i <= size; ++i) {
            result.append(LuaCodec<T>::read(value[i]));
        }
        return result;
    }

    inline static luabridge::LuaRef write(lua_State *L, const QList<T> &value) {
        auto result = luabridge::LuaRef::newTable(L);
        int index = 1;
        for (const T &entry : value) {
            result[index++] = LuaCodec<T>::write(L, entry);
        }
        return result;
    }
};
template <class T> struct LuaCodec<QMap<QString, T>> {
    inline static QMap<QString, T> read(const luabridge::LuaRef &value) {
        if (!value.isTable()) {
            throw std::invalid_argument("Expected string-keyed map table");
        }
        QMap<QString, T> result;
        for (luabridge::Iterator it(value); !it.isNil(); ++it) {
            const auto key = it.key();
            if (!key.isString()) {
                throw std::invalid_argument("Expected string-keyed map table");
            }
            const auto text = key.template unsafe_cast<std::string>();
            result.insert(QString::fromUtf8(
                              text.data(), static_cast<qsizetype>(text.size())),
                          LuaCodec<T>::read(it.value()));
        }
        return result;
    }

    inline static luabridge::LuaRef write(lua_State *L,
                                          const QMap<QString, T> &value) {
        auto result = luabridge::LuaRef::newTable(L);
        for (auto it = value.begin(); it != value.end(); ++it) {
            const QByteArray key = it.key().toUtf8();
            result[std::string(key.constData(), key.size())] =
                LuaCodec<T>::write(L, it.value());
        }
        return result;
    }
};
template <class T> struct LuaCodec<QHash<QString, T>> {
    inline static QHash<QString, T> read(const luabridge::LuaRef &value) {
        const auto map = LuaCodec<QMap<QString, T>>::read(value);
        QHash<QString, T> result;
        for (auto it = map.begin(); it != map.end(); ++it) {
            result.insert(it.key(), it.value());
        }
        return result;
    }

    inline static luabridge::LuaRef write(lua_State *L,
                                          const QHash<QString, T> &value) {
        QMap<QString, T> sorted;
        for (auto it = value.begin(); it != value.end(); ++it) {
            sorted.insert(it.key(), it.value());
        }
        return LuaCodec<QMap<QString, T>>::write(L, sorted);
    }
};

template <class T>
inline T qtFromLua(const luabridge::LuaRef &value) {
    return LuaCodec<T>::read(value);
}

template <class T>
inline luabridge::LuaRef qtOwnedToLua(lua_State *L, T *value) {
    return LuaCodec<T *>::write(L, value, true);
}

template <class T>
inline luabridge::LuaRef qtToLua(lua_State *L, const T &value) {
    return LuaCodec<T>::write(L, value);
}
} // namespace qtluau

// Distinct argument types let LuaBridge resolve equal-arity overloads before
// invoking them, while keeping all Qt conversion in the shared codecs.
namespace qtluau {
template <class T, auto... Values> struct QtArgument {
  T value;
};
} // namespace qtluau
namespace luabridge {
template <class T, auto... Values>
struct Stack<qtluau::QtArgument<T, Values...>> {
    inline static TypeResult<qtluau::QtArgument<T, Values...>> get(lua_State *L,
                                                                   int index) {
        try {
            auto value = qtluau::qtFromLua<T>(LuaRef::fromStack(L, index));
            if constexpr (sizeof...(Values) > 0) {
                if (!((value == static_cast<T>(Values)) || ...)) {
                    return makeErrorCode(ErrorCode::InvalidTypeCast);
                }
            }
            return qtluau::QtArgument<T, Values...>{std::move(value)};
        } catch (const std::exception &) {
            return makeErrorCode(ErrorCode::InvalidTypeCast);
        }
    }

    inline static bool isInstance(lua_State *L, int index) {
        return bool(get(L, index));
    }

    inline static Result push(lua_State *L,
                              const qtluau::QtArgument<T, Values...> &value) {
        qtluau::qtToLua(L, value.value).push();
        return {};
    }
};
} // namespace luabridge

Q_DECLARE_METATYPE(qtluau::QObjectValue)

#endif // QTLUAU_INCLUDE_QTLUAU_VALUE_CONVERSION_HPP
