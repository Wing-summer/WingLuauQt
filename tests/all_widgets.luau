-- Copyright (c) 2026, wingsummer
-- SPDX-License-Identifier: BSD-3-Clause
-- See LICENSE in the project root for license information.

-- Instantiate every wrapper type registered by runtime/qt_bindings.cpp.
local widgets = {
    qt.QWidget.new(), qt.QPushButton.new(), qt.QLabel.new(), qt.QLineEdit.new(), qt.QCheckBox.new(), qt.QComboBox.new(),
    qt.QFrame.new(), qt.QTextEdit.new(), qt.QPlainTextEdit.new(), qt.QRadioButton.new(), qt.QToolButton.new(),
    qt.QSpinBox.new(), qt.QDoubleSpinBox.new(), qt.QSlider.new(), qt.QScrollBar.new(), qt.QProgressBar.new(),
    qt.QListWidget.new(), qt.QTreeWidget.new(), qt.QTableWidget.new(), qt.QListView.new(), qt.QTreeView.new(),
    qt.QTableView.new(), qt.QTabWidget.new(), qt.QTabBar.new(), qt.QStackedWidget.new(), qt.QToolBox.new(),
    qt.QGroupBox.new(), qt.QSplitter.new(), qt.QScrollArea.new(), qt.QMenu.new(), qt.QMenuBar.new(), qt.QToolBar.new(),
    qt.QStatusBar.new(), qt.QDialogButtonBox.new(), qt.QDateEdit.new(), qt.QTimeEdit.new(), qt.QDateTimeEdit.new(),
    qt.QLCDNumber.new(), qt.QCalendarWidget.new(), qt.QDial.new(), qt.QKeySequenceEdit.new(), qt.QFontComboBox.new(),
    qt.QGraphicsView.new(), qt.QCommandLinkButton.new(), qt.QVBoxLayout.new(), qt.QHBoxLayout.new(), qt.QGridLayout.new()
}
for _, widget in ipairs(widgets) do
    assert(widget ~= nil)
end

assert(qt.QTextEdit.new("hello"):to_plain_text():to_utf8() == "hello")
assert(qt.QPlainTextEdit.new("plain"):to_plain_text():to_utf8() == "plain")
assert(qt.QRadioButton.new("radio"):text():to_utf8() == "radio")
assert(qt.QCommandLinkButton.new("command"):text():to_utf8() == "command")
assert(qt.QGroupBox.new("group"):title():to_utf8() == "group")
assert(qt.QMenu.new("menu"):title():to_utf8() == "menu")
assert(qt.QToolBar.new("toolbar"):window_title():to_utf8() == "toolbar")

local tabBar = qt.QTabBar.new()
assert(tabBar:count() == 0)
local toolbox = qt.QToolBox.new()
assert(toolbox:count() == 0)
assert(type(toolbox:current_index()) == "number")

local tableWidget = qt.QTableWidget.new()
assert(tableWidget:row_count() == 0)
tableWidget:clear()
local tree = qt.QTreeWidget.new()
assert(tree:top_level_item_count() == 0)
local list = qt.QListWidget.new()
list:add_item(ustring("item"))
assert(list:count() == 1)

-- Typed child lookups return concrete wrappers for controls loaded by QUiLoader.
local lookupRoot = qt.QWidget.new()
local lookupToolBox = qt.QToolBox.new()
lookupToolBox:set_object_name("lookupToolBox")
lookupToolBox:set_parent(lookupRoot)
local typedToolBox = lookupRoot:find_child_tool_box("lookupToolBox")
assert(typedToolBox:count() == 0)
local lookupDoubleSpin = qt.QDoubleSpinBox.new()
lookupDoubleSpin:set_object_name("lookupDoubleSpin")
lookupDoubleSpin:set_parent(lookupRoot)
local typedDoubleSpin = lookupRoot:find_child_double_spin_box("lookupDoubleSpin")
typedDoubleSpin:set_value(12.5)
assert(typedDoubleSpin:value() == 12.5)

assert(qt.QMainWindow == nil and qt.QDialog == nil and qt.QDockWidget == nil)
assert(qt.QFile == nil and qt.QThread == nil and qt.QProcess == nil)
assert(qt.QLibrary == nil and qt.QPluginLoader == nil and qt.QOpenGLWidget == nil)
print("all widget wrappers passed")
