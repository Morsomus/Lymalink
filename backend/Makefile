#########################################################
# File: Makefile
# Date: 2026-05-22
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Makefile for Lymalinkd backend service
#########################################################

CXX ?= g++
BUILD ?= debug
BUILD_ROOT ?= build

TARGET := lymalinkd
TEST_TARGET := SQLiteManagerTests
BUILD_DIR := $(BUILD_ROOT)/$(BUILD)
OBJ_DIR := $(BUILD_DIR)/obj
BIN_DIR := $(BUILD_DIR)/bin
TEST_BIN_DIR := $(BUILD_DIR)/tests

CPPFLAGS := -Isrc -I../frontend/src -I../backend-overlay/include
CPPFLAGS_debug := -DBACKEND_DEBUG
CPPFLAGS += $(CPPFLAGS_$(BUILD))
CXXFLAGS_COMMON := -std=c++20 -Wall -Wextra -pedantic
CXXFLAGS_debug := -O0 -g
CXXFLAGS_release := -O2 -DNDEBUG
CXXFLAGS := $(CXXFLAGS_COMMON) $(CXXFLAGS_$(BUILD))
CATCH2_LIBS := $(shell pkg-config --exists catch2-with-main 2>/dev/null && pkg-config --libs catch2-with-main)
CANBERRA_CFLAGS := $(shell pkg-config --cflags libcanberra 2>/dev/null)
CANBERRA_LIBS := $(shell pkg-config --libs libcanberra 2>/dev/null || echo -lcanberra)
GDK_PIXBUF_CFLAGS := $(shell pkg-config --cflags gdk-pixbuf-2.0 2>/dev/null)
GDK_PIXBUF_LIBS := $(shell pkg-config --libs gdk-pixbuf-2.0 2>/dev/null || echo -lgdk_pixbuf-2.0)
SDBUS_LIBS := $(shell pkg-config --libs sdbus-c++)
AI_ASSISTANT_PACKAGES := Qt6Widgets Qt6DBus x11
AI_ASSISTANT_LIBS := $(shell pkg-config --libs $(AI_ASSISTANT_PACKAGES))
AI_ASSISTANT_LIBS += -lLayerShellQtInterface
QT_LIBEXEC := $(shell pkg-config --variable=libexecdir Qt6Core)
MOC := $(QT_LIBEXEC)/moc
RCC := $(QT_LIBEXEC)/rcc
CPPFLAGS += $(shell pkg-config --cflags $(AI_ASSISTANT_PACKAGES))
CXXFLAGS += -fPIC

SOURCES := \
    src/main.cpp \
    src/Lymalinkd.cpp \
    src/tools/Utils.cpp \
    src/tools/AchievementKeyResolver.cpp \
    src/tools/Logger.cpp \
    src/service/SystemdNotify.cpp \
    src/tray/BackendTrayIcon.cpp \
    src/notification/AchievementNotificationService.cpp \
    src/notification/FreedesktopNotificationService.cpp \
    src/notification/CanberraSoundService.cpp \
    src/overlay/OverlayNotifier.cpp \
    src/database/DatabaseUtils.cpp \
    src/database/SQLiteManager.cpp \
    src/ipc/DBusService.cpp \
    src/watcher/PathScanner.cpp \
    src/watcher/ProcessWatcher.cpp \
    src/watcher/AchievementHandler.cpp \
    src/tools/parsers/RUNECodexParser.cpp \
    src/tools/parsers/GoldbergParser.cpp \
    src/tools/parsers/GoGNParser.cpp \
    src/tools/parsers/RLDParser.cpp \
    src/tools/parsers/SSEParser.cpp \
    src/tools/parsers/TenokeParser.cpp \
    src/tools/parsers/SovereignParser.cpp \
    src/tools/parsers/ALI213Parser.cpp \
    src/service/ai-assistant/AIAssistant.cpp \
    src/service/ai-assistant/components/AIAssistantWorker.cpp \
    src/service/ai-assistant/components/AIAssistantOverlay.cpp \
    src/service/hotkeys/GlobalHotkey.cpp \
    src/service/hotkeys/platform/PortalGlobalHotkey.cpp \
    src/service/hotkeys/platform/X11GlobalHotkey.cpp
MOC_HEADERS := \
    src/service/ai-assistant/AIAssistant.h \
    src/service/ai-assistant/components/AIAssistantWorker.h \
    src/service/hotkeys/GlobalHotkey.h \
    src/service/hotkeys/platform/PortalGlobalHotkey.h \
    src/service/hotkeys/platform/X11GlobalHotkey.h
OBJECTS := $(SOURCES:src/%.cpp=$(OBJ_DIR)/%.o) $(MOC_HEADERS:src/%.h=$(OBJ_DIR)/moc_%.o) $(OBJ_DIR)/qrc_ai_assistant.o $(OBJ_DIR)/shared/Encryption.o $(OBJ_DIR)/shared/moc_Encryption.o

TEST_SOURCES := \
    tests/SQLiteManagerTests.cpp \
    tests/ParserTests.cpp \
    tests/AchievementHandlerTests.cpp \
    tests/AchievementKeyResolverTests.cpp \
    tests/PathScannerTests.cpp \
    src/database/SQLiteManager.cpp \
    src/tools/Utils.cpp \
    src/tools/AchievementKeyResolver.cpp \
    src/tools/Logger.cpp \
    src/watcher/PathScanner.cpp \
    src/watcher/AchievementHandler.cpp \
    src/tools/parsers/RUNECodexParser.cpp \
    src/tools/parsers/GoldbergParser.cpp \
    src/tools/parsers/GoGNParser.cpp \
    src/tools/parsers/RLDParser.cpp \
    src/tools/parsers/SSEParser.cpp \
    src/tools/parsers/TenokeParser.cpp \
    src/tools/parsers/SovereignParser.cpp \
    src/tools/parsers/ALI213Parser.cpp

.PHONY: all clean test

all: $(BIN_DIR)/$(TARGET)

$(BIN_DIR)/$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -Wl,--no-undefined -o $@ $^ $(SDBUS_LIBS) $(CANBERRA_LIBS) $(GDK_PIXBUF_LIBS) $(AI_ASSISTANT_LIBS) -lsqlite3 -lcrypto -lrt -Wl,--disable-new-dtags,-rpath,'$$ORIGIN/../lib/lymalink/frontend/lib'

$(OBJ_DIR)/shared/Encryption.o: ../frontend/src/tools/Encryption.cpp ../frontend/src/tools/Encryption.h
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/shared/moc_Encryption.cpp: ../frontend/src/tools/Encryption.h
	@mkdir -p $(dir $@)
	$(MOC) $(CPPFLAGS) $< -o $@

$(OBJ_DIR)/%.o: src/%.cpp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CANBERRA_CFLAGS) $(GDK_PIXBUF_CFLAGS) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/moc_%.cpp: src/%.h
	@mkdir -p $(dir $@)
	$(MOC) $(CPPFLAGS) $< -o $@

$(OBJ_DIR)/%.o: $(OBJ_DIR)/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/qrc_ai_assistant.cpp: ../frontend/res/fonts/Inter/Inter-VariableFont_opsz,wght.ttf ../frontend/res/fonts/Inter/Inter-Italic-VariableFont_opsz,wght.ttf Makefile
	@mkdir -p $(dir $@)
	printf '<RCC><qresource prefix="/qt/qml/Lymalink"><file alias="res/fonts/Inter/Inter-VariableFont_opsz,wght.ttf">%s</file><file alias="res/fonts/Inter/Inter-Italic-VariableFont_opsz,wght.ttf">%s</file></qresource></RCC>\n' "$(abspath $(word 1,$^))" "$(abspath $(word 2,$^))" > "$(@D)/ai-assistant.qrc"
	$(RCC) "$(@D)/ai-assistant.qrc" -o $@

$(TEST_BIN_DIR)/$(TEST_TARGET): $(TEST_SOURCES) | $(TEST_BIN_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ $^ $(CATCH2_LIBS) -lsqlite3

test: $(TEST_BIN_DIR)/$(TEST_TARGET)
	$(TEST_BIN_DIR)/$(TEST_TARGET)

$(OBJ_DIR) $(BIN_DIR) $(TEST_BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_ROOT)
