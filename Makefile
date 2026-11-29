CC = gcc
CFLAGS = -std=c99 -Wall -O3 -fvisibility=hidden -fno-pie
NAME = liblmfw.a

LMFW_WL ?= 0
LMFW_XCB ?= 0

INC_DIRS = include external
INC_FLAGS = $(addprefix -I,$(INC_DIRS))

PKGS = ""

ifeq ($(LMFW_WL), 1)
	PKGS += wayland-client xkbcommon
	CFLAGS += -DLMFW_WL
endif

ifeq ($(LMFW_XCB), 1)
	PKGS += xcb xcb-xinput xkbcommon-x11 xkbcommon
	CFLAGS += -DLMFW_XCB
endif

PKG_CFLAGS = ""

ifneq ($(PKGS), "")
	PKG_CFLAGS += $(shell pkg-config --cflags $(PKGS))
endif

ALL_CFLAGS = $(CFLAGS) $(PKG_CFLAGS) $(INC_FLAGS)

SRCS = $(shell find src external -name "*.c")
OBJS = $(SRCS:%.c=build/%.o)
DEPS = $(OBJS:.o=.d)

all: $(NAME)

-include $(DEPS)

$(NAME): $(OBJS)
	@echo "Archiving $@..."
	@ar rcs $@ $(OBJS)

build/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC $<"
	@$(CC) $(ALL_CFLAGS) -MMD -MP -c $< -o $@

clean:
	@echo "Cleaning..."
	rm -rf build $(NAME)

print-libs:
	@echo $(abspath $(NAME))
	@pkg-config --libs $(PKGS)

print-incs:
	@for dir in $(INC_FLAGS); do \
	    case $$dir in \
	        -I*) echo -n "-I$(abspath $${dir#-I}) " ;; \
	        *) echo -n "$$dir " ;; \
	    esac; \
	done
	@echo

.PHONY: all clean print-libs print-incs
