.SUFFIXES: .c .o .h
TARGET := gimmepkg 
SHELL ?= /bin/sh
SRCS_DIR ?= src
BUILD_DIR ?= build
INC_DIR ?= include
CC ?= cc

vpath %.c $(SRCS_DIR)
vpath %.h $(INC_DIR)

SRCS := $(notdir $(wildcard $(SRCS_DIR)/*.c))
OBJS := $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRCS))

CFLAGS  = -Wall -Wextra -O2
CPPFLAGS = -I $(INC_DIR)
LDFLAGS =
LDLIBS  =

PACKAGE = gimmepkg
VERSION = 0.0.1
DISTDIR = $(PACKAGE)-$(VERSION)
DISTFILES = Makefile README.md src/
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DESTDIR ?=

.PHONY: all run clean debug dist distclean install 

all: $(TARGET)

# Compile objects
$(BUILD_DIR)/%.o : %.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Link
$(TARGET): $(OBJS) 
	$(CC) $(OBJS) $(LDFLAGS) -o $(TARGET) $(LDLIBS)

run:
	./$(TARGET)

clean:
	@rm -rf $(BUILD_DIR) $(TARGET)
	@rm -rf $(SRCS_DIR)/.deps 

dist: $(DISTDIR).tar.gz

$(DISTDIR).tar.gz: $(DISTFILES)
	rm -rf $(DISTDIR)
	mkdir -p $(DISTDIR)
	cp -R $(DISTFILES) $(DISTDIR)/
	tar -czf $@ $(DISTDIR)
	rm -rf $(DISTDIR)

distclean: 	
	@rm $(DISTDIR).tar.gz

debug: CFLAGS += -g -fsanitize=address,undefined | $(OBJECTS) $(TARGET) 

install: $(TARGET)
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 755 $(TARGET) "$(DESTDIR)$(BINDIR)/$(TARGET)"

# find dependencies
-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)
