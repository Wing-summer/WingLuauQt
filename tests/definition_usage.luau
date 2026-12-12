-- Copyright (c) 2026, wingsummer
-- SPDX-License-Identifier: BSD-3-Clause
-- See LICENSE in the project root for license information.

--!strict
local button = qt.QPushButton.new("Hello")
local flat: boolean = button:is_flat()
button:set_auto_repeat(true)
local font = qt.QFont.new()
font:set_point_size(18)
button:set_font(font)
local size: number = button:font():point_size()
local text: ustring = button:text()
local length: number = ustring("hello"):length()
local nativeText = ustring("你好😀")
local sameText: boolean = nativeText:equals("你好😀")
local sameNativeText: boolean = nativeText:equals(ustring("你好😀"))
local encoded: bytearray = nativeText:to_bytearray()
button:set_text(nativeText)
local luauText: string = nativeText:to_utf8()
local copiedText: string = ustring(nativeText):to_utf8()
local roundtripText: string = ustring(luauText):to_utf8()
local color = qt.QColor.new(10, 20, 30)
local red: number = color:red()
local browser = qt.QTextBrowser.new()
browser:set_plain_text("inherited")
local plain: ustring = browser:to_plain_text()

local values: {string} = {"a", "b"}
for index, value in values do
    local numeric: number = index
    local text: string = value
end
local box = qt.QVariant.new({answer = 42})
local name: string = box:type_name()
button:set_property("data", {color = color, values = values})
