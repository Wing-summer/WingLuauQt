-- Copyright (c) 2026, wingsummer
-- SPDX-License-Identifier: BSD-3-Clause
-- See LICENSE in the project root for license information.

assert(stringlist == nil and variantlist == nil and variantmap == nil)
assert(qt.QStringList == nil and qt.QVariantList == nil and qt.QVariantMap == nil)
local list = variant.new({"一", "two"}, "QStringList"):to_value()
assert(type(list) == "table" and list[1] == "一")
local joined = ""
for i, value in list do joined ..= tostring(i) .. value end
assert(joined == "1一2two")
table.insert(list, "three")
assert(#list == 3)
assert(not pcall(function() variant.new({1}, "QStringList") end))
-- Exercise SDK-discovered value APIs and native default arguments.
local discoveredColor = qt.QColor.new(20, 40, 60)
assert(discoveredColor:lighter():is_valid())
assert(discoveredColor:name():compare("#14283c") == 0)
local discoveredFont = qt.QFont.new()
discoveredFont:set_pixel_size(18)
assert(discoveredFont:pixel_size() == 18)
discoveredFont:set_families({"Sans"})
assert(type(discoveredFont:families()) == "table" and #discoveredFont:families() == 1)

local widget = qt.QWidget.new()
local original = {nested = {1, true, "你好", qt.null}, color = qt.QColor.new(1, 2, 3)}
assert(widget:set_property("payload", original))
original.nested[1] = 99
local copy = widget:property("payload")
assert(copy.nested[1] == 1 and copy.nested[4] == qt.null)
assert(copy.color:green() == 2)
copy.nested[1] = 55
assert(widget:property("payload").nested[1] == 1)
local boxed = variant.new({answer = 42}, "QVariantMap")
assert(boxed:is_valid() and boxed:type_name() == "QVariantMap")
assert(boxed:to_value().answer == 42)
local invalid = variant.new()
assert(not invalid:is_valid() and invalid:to_value() == nil)
assert(variant.new(qt.null):is_null())
local emptyMap = variant.new({}, "QVariantMap")
assert(emptyMap:type_name() == "QVariantMap")
local bytes = bytearray.new("a\0\255")
assert(variant.new(bytes):to_value() == "a\0\255")
local combo = qt.QComboBox.new()
combo:add_item("first")
combo:set_item_data(0, {values = {"a", "b"}}, 256)
assert(combo:item_data(0, 256).values[2] == "b")
combo:add_items({"second", "third"})
assert(combo:count() == 3)
local cycle = {}; cycle.self = cycle
assert(not pcall(function() variant.new(cycle) end))
assert(not pcall(function() variant.new({[1] = 1, [3] = 3}) end))
assert(not pcall(function() variant.new({[1] = 1, key = 2}) end))
assert(not pcall(function() variant.new(function() end) end))
assert(not pcall(function() variant.new({}, "QObject*") end))
assert(widget:set_property("payload", nil) and widget:property("payload") == nil)
local sequence = variant.new({1, qt.null, false}):to_value()
local count = 0
for i, value in ipairs(sequence) do count += 1 end
assert(count == 3)
local mapping = variant.new({first = 1, second = 2}):to_value()
local sum = 0
for _, value in pairs(mapping) do sum += value end
assert(sum == 3)
-- Values outside the safe number range use full-width integer userdata.
local huge = variant.new("9223372036854775807", "qlonglong")
assert(huge:type_name() == "qlonglong")
assert(type(huge:to_value()) == "userdata")
assert(tostring(huge:to_value()) == "9223372036854775807")
assert(not pcall(function() combo:add_items({1}) end))

local splitter = qt.QSplitter.new()
assert(type(splitter:sizes()) == "table")
assert(not pcall(function() splitter:set_sizes({1.5}) end))
local deep = {}; local tail = deep
for _ = 1, 70 do tail.next = {}; tail = tail.next end
assert(not pcall(function() variant.new(deep) end))
-- Failed conversions leave the Luau stack usable.
assert(variant.new({ok = true}):to_value().ok)
