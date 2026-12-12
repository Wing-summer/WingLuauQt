# 类型策略、QVariant 与容器

## 统一的类型注册表

配置使用 Qt 类型名作键。别名、启用状态和方法允许列表使用同一结构：

```json
{
  "common": {
    "types": {
      "QString": {"alias": "ustring", "enabled": true, "methods": ["*"]},
      "QByteArray": {"alias": "bytearray"},
      "QVariant": {"alias": "variant"},
      "QColor": {"alias": "color"},
      "QSpinBox": {"alias": "spinner"}
    }
  }
}
```

已具备后端的 Qt 类型可直接配置全局别名；例如 `color == qt.QColor`、`spinner == qt.QSpinBox`。给已有类型添加别名无需增加 C++ 配置字段。未知、未编译的类型会报错，不能仅通过一个名称创建出尚未实现的绑定。

QString、QByteArray、QVariant 的适配器有默认策略；其他显式配置的 Qt 类型通过已注册的 `qt` 类表发布别名。通过 common.types 配置。

`enabled: false` 隐藏该类型的构造入口。`methods` 控制 userdata 的实例方法，支持 `['*']` 或指定名称，成员排除规则优先。列表和映射容器不参与此别名注册表，也不提供包装构造入口；它们直接转换为 Luau table，使用 table 库操作。构造器排除仍使用 `exclude.members`。

## QString、ustring 与 Luau string

`QString` 返回 `ustring`，`std::string` 返回 Luau `string`。`QString` 和文本 `std::string` 参数都接受 `string | ustring`。两种类型间按 UTF-8 转换，Luau `string` 直接传入 `std::string` 时保留原始字节。默认情况下 `qt.QString == ustring`。启用 `QString` 的 `__concat` 后，`string` 和 `ustring` 可以用 `..` 双向拼接，返回 Luau `string`。

```lua
local source = "你好😀"
local text = ustring(source)          -- Luau string 按 UTF-8 解码为 QString
local result: string = text:to_utf8()  -- QString 编码为 UTF-8 Luau string
local bytes: bytearray = text:to_bytearray()  -- QString 编码为 UTF-8 字节数组
assert(result == source)
local copy = ustring(text)            -- 复制已有 ustring
```

有效 UTF-8 文本中的内嵌零字符也能保留。QString/ustring 的长度按 UTF-16 代码单元计算，Luau string 的 `#` 按字节计算，两者长度不必相同。任意二进制数据使用 QByteArray/bytearray。

将 Qt 文本存为字节时使用 `to_bytearray()`；调用 Luau 字符串库时使用 `to_utf8()`。两者都保留内嵌零字符。

`text:equals(other)` 接受 UTF-8 `string` 或 `ustring`，返回区分大小写的内容比较结果。

## 容器与迭代

不配置 `stringlist`、`variantlist`、`variantmap` 或其他容器别名，也不构造 `qt.QStringList.new()`、`qt.QVariantList.new()`、`qt.QVariantMap.new()`。在 `common.types` 配置容器或将其作为 Qt 类选中会报错；转换层仍接受对应原生签名。

QStringList、QVariantList、QList/Qt6 QVector 转为从 **1** 开始的连续 table；QVariantMap、QVariantHash、QMap<QString, T>、QHash<QString, T> 转为字符串键 table。泛型容器递归转换元素，支持数值、bool、QString、QByteArray、已注册的 QColor/QFont 值类型和已支持的嵌套容器。生成器只接受元素本身具有转换支持的容器签名。

```lua
local names = {"张三", "李四"}
table.insert(names, "王五")
for index, name in names do
    print(index, name)
end
-- ipairs(names)、pairs(names) 同样可用。

local combo = qt.QComboBox.new()
combo:add_items(names)
combo:set_item_data(0, {id = 123, tags = {"a", "b"}}, 256)
local data = combo:item_data(0, 256)
assert(data.tags[2] == "b")
```

C++ 的 begin/end、cbegin/cend、反向迭代器和 iterator 签名不导出。容器是独立快照：修改返回的 table 不会隐式修改 Qt 对象；通过 setter 或方法参数显式写回。table 的元表、对象身份与共享子表身份不跨边界保留。

输入序列必须连续且没有空洞；映射必须只有字符串键。混合数字/字符串键、其他键类型、循环 table、函数、线程和未支持的 userdata 会报错。一次转换最多递归 64 层、100000 个值。通用注册提供 `int64` / `uint64` userdata：超过普通 number 安全整数范围的原生整数保留完整 64 位，Qt 容器与 QVariant 往返转换不会经过 double。

## QVariant：自动拆装箱与显式保留类型

此前只有 property 的零散标量转换，没有统一 QVariant 接口。现在自动生成的方法、`property/setProperty`、容器与显式 QVariant 共享同一转换层。

默认映射：

| Qt 值 | Luau 值 |
| --- | --- |
| 无效 QVariant | nil |
| bool / 可精确表示的整数 / 浮点数 | boolean / number |
| QString / QByteArray | UTF-8 string / 二进制 string |
| QStringList / QVariantList | 序列 table |
| QVariantMap / QVariantHash | 字符串键 table |
| QColor / QFont | 已注册的 Qt 值 userdata |
| nullptr 或容器内的无效 QVariant | `qt.null` 哨兵 |

Luau table 不能保留 nil 元素，因此 `qt.null` 表示容器中的显式空值；它不是 nil，迭代不会因此中断。顶层 nil 转为无效 QVariant。

普通 Lua number 默认装为 double，普通 string 默认装为 QString，空 table 默认装为 QVariantList。需要精确 Qt 类型（包括空映射、整数类型、二进制内容）时显式装箱：

```lua
local box = qt.QVariant.new({answer = 42}, "QVariantMap")
assert(box:type_name() == "QVariantMap")
local copy = box:to_value()
assert(copy.answer == 42)

local emptyMap = variant.new({}, "QVariantMap")
local bytes = variant.new(bytearray.new("a\0\255"))
local exact = variant.new("9223372036854775807", "qlonglong")
-- 超出 number 安全范围时，to_value() 返回完整位宽的 int64 / uint64 userdata。
```

QVariant 包装提供 `is_valid()`、`is_null()`、`type_name()`、`to_value()`，不暴露任意 Qt 类型转换、裸指针或 QObject*。目前支持显式请求 bool、int、uint、qlonglong、qulonglong、double、QString、QByteArray、QStringList、QVariantList、QVariantMap、QColor、QFont。未知 metatype 会报错，新增 Qt 值类型需同时增加绑定和 QVariant 转换后端。

`setProperty` 先通过此转换层，再按已声明 Qt 属性类型转换；只读属性拒绝写入。动态属性支持 table 与嵌套值，nil 删除属性。Qt 原生 setter 对动态属性即使成功也返回 false，这里按实际存储结果报告成功。

新声明仍使用 Luau extern type 语法；容器声明为 `{T}` / `{[string]: T}`。QVariant 是动态类型，自动拆箱结果声明为 `any`，显式包装的元信息方法有确定类型。

## Type policy summary

Use canonical Qt type names under `common.types` for aliases, enabled state and method selection. QString remains `ustring` with explicit UTF-8 conversion. Ordinary lists and maps convert to detached Luau tables; C++ iterators and container aliases are not exposed. Naming follows the configured native or snake_case policy.

Native `QString` results return `ustring`. Native `std::string` results return Luau `string`. Parameters bound as `QString` or text `std::string` accept `string | ustring` and use UTF-8 when converting between the two. A Luau `string` passed directly to `std::string` preserves its original bytes. Use `to_bytearray()` for UTF-8 bytes and `to_utf8()` at a Lua string API boundary. Dynamically unpacked QVariant values retain their documented mapping.

With `QString.__concat` enabled, `..` concatenates `string` and `ustring` in either order and returns a Luau `string`. Use `text:equals(other)` for case-sensitive comparison with a UTF-8 `string` or another `ustring`.

QVariant preserves explicit native types when boxed. Null elements use the shared sentinel. Containers reject cycles, unsupported keys and unsupported userdata, and have depth/value limits. Common registration supplies `int64` / `uint64` userdata. Native integers outside the safe number range retain all 64 bits across QVariant and typed-container conversions.

Construct full-width integers with strings, such as `int64("-9223372036854775808")` and `uint64("0xffffffffffffffff")`. Arithmetic checks overflow; `to_number()` rejects precision loss. `Int64` and `UInt64` are aliases of the common `Integer64` declaration so Luau can compare both domains; runtime constructors and conversions check their signed ranges. Registration is once per VM, independent of Qt module loading.

完整位宽数值应使用字符串构造，例如 `int64("-9223372036854775808")` 和 `uint64("0xffffffffffffffff")`。算术检查溢出，`to_number()` 拒绝精度损失。`Int64` 和 `UInt64` 在声明中共享通用 `Integer64` 类型，以支持跨域比较；构造及转换时仍按有符号/无符号范围检查。每个 VM 只注册一次，不依赖 Qt 模块加载。
