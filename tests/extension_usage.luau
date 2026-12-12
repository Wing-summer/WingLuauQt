-- Copyright (c) 2026, wingsummer
-- SPDX-License-Identifier: BSD-3-Clause
-- See LICENSE in the project root for license information.

--!strict
local service = app.ScriptService.new()
local text: ustring = service:echo_view("hello")
local utf8: string = service:echo_utf8(text)
local total: number = service:add(1, 2)
local kind: ustring = service:kind(2)
local map: {[string]: any} = service:identity_map({name = text})
local dialog = app.ScriptDialog.new()
dialog:resize(320, 200)
dialog:set_window_title(kind)
dialog:rename(text)
local title: ustring = dialog:title()
return {total = total, utf8 = utf8, map = map, title = title}
