CXX        := g++
CXXFLAGS   := -std=c++20 -Wall -Wextra -Werror -g -MMD -MP -fPIC -O4
CXXFLAGS   += -I3DViewer -Iui
QT_CFLAGS  := $(shell pkg-config --cflags Qt6Widgets  Qt6OpenGLWidgets)
QT_LIBS    := $(shell pkg-config --libs   Qt6Widgets  Qt6OpenGLWidgets)
MOC := /usr/lib/qt6/moc
TEST_LIBS  := -lgtest -lgtest_main -pthread

BIN        := build/s21_3DViewer
TEST_BIN   := build/run_tests
BUILD_DIR  := build
OBJ_DIR    := $(BUILD_DIR)/obj
MOC_DIR    := $(BUILD_DIR)/moc

SRC         := $(shell find 3DViewer ui controller -name '*.cc')

MOC_HEADERS := \
    ui/QT_main_window.h \
    ui/QT_OpenGLWidget.h \
	controller/controller.h \


OBJS        := $(patsubst %.cc,$(OBJ_DIR)/%.o,$(SRC))
MOC_SRCS    := $(patsubst %.h,$(MOC_DIR)/moc_%.cpp,$(MOC_HEADERS))
MOC_OBJS    := $(MOC_SRCS:.cpp=.o)
ALL_OBJS    := $(OBJS) $(MOC_OBJS)


TEST_SRC    := $(shell find 3DViewer tests -name '*.cc' ! -name 'main.cc')
TEST_OBJS   := $(patsubst %.cc,$(OBJ_DIR)/test_%.o,$(TEST_SRC))

DEPS        := $(ALL_OBJS:.o=.d) $(TEST_OBJS:.o=.d)

SRC_ALL     := $(shell find 3DViewer ui tests -name '*.cc' -o -name '*.h')

.PHONY: all clean rebuild test tests gcov_report install uninstall dvi dist format style valgrind open

all: $(BIN)

$(BIN): $(ALL_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(ALL_OBJS) -o $@ $(QT_LIBS)


$(OBJ_DIR)/%.o: %.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) -c $< -o $@


$(MOC_DIR)/moc_%.cpp: %.h
	@mkdir -p $(dir $@)
	$(MOC) $< -o $@

$(MOC_DIR)/moc_%.o: $(MOC_DIR)/moc_%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) -c $< -o $@


$(TEST_BIN): $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(TEST_OBJS) -o $@ $(TEST_LIBS)

$(OBJ_DIR)/test_%.o: %.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) -c $< -o $@

-include $(DEPS)

test: $(TEST_BIN)
	./$(TEST_BIN)

tests: test

gcov_report:
	@rm -rf build/coverage
	$(MAKE) test BUILD_DIR=build/coverage TEST_BIN=build/coverage/run_tests \
	    CXXFLAGS='$(CXXFLAGS) --coverage' LDFLAGS='$(LDFLAGS) --coverage'
	@mkdir -p report
	gcovr -r . build/coverage --filter '3DViewer/' \
	    --exclude-unreachable-branches --exclude-throw-branches \
	    --html --html-details -o report/index.html --print-summary
	@echo "report/index.html"

open: gcov_report
	xdg-open report/index.html

PREFIX ?= $(HOME)/.local
install: all
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(notdir $(BIN))

clean:
	rm -rf build report dist.tar.gz dist

rebuild: clean all

dvi:
	@mkdir -p doc
	@cp README.md doc/documentation.md

dist: clean
	@mkdir -p dist
	@cp -r 3DViewer ui tests Makefile README.md dist/
	tar -czf dist.tar.gz dist/
	@rm -rf dist

format:
	clang-format -i $(SRC_ALL)

style:
	clang-format -n $(SRC_ALL)

valgrind: $(TEST_BIN)
	valgrind --tool=memcheck --leak-check=full ./$(TEST_BIN)
