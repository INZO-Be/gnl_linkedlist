CC = cc
CFLAGS = -Wall -Wextra -Werror
BUFFER_SIZE ?= 42
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D BUFFER_SIZE=$(BUFFER_SIZE)

BUILD_DIR = .build/$(BUFFER_SIZE)
MANDATORY_DIR = $(BUILD_DIR)/mandatory
BONUS_DIR = $(BUILD_DIR)/bonus
MANDATORY_BIN = $(BUILD_DIR)/gnl_mandatory
BONUS_BIN = $(BUILD_DIR)/gnl_bonus

ifeq ($(ASAN),1)
CFLAGS += -g -O1 -fsanitize=address -fno-omit-frame-pointer
endif

.PHONY: all mandatory bonus clean fclean re asan help

all:
	@$(MAKE) mandatory BUFFER_SIZE=$(BUFFER_SIZE); \
	mandatory_status=$$?; \
	$(MAKE) bonus BUFFER_SIZE=$(BUFFER_SIZE); \
	bonus_status=$$?; \
	if [ $$mandatory_status -ne 0 ] || [ $$bonus_status -ne 0 ]; then \
		exit 1; \
	fi

mandatory: $(MANDATORY_BIN)
	@if [ -t 1 ] && [ -z "$$NO_COLOR" ]; then \
		printf '\n\033[1;36m=== Mandatory tests | BUFFER_SIZE=$(BUFFER_SIZE) ===\033[0m\n'; \
	else \
		printf '\n=== Mandatory tests | BUFFER_SIZE=$(BUFFER_SIZE) ===\n'; \
	fi
	@./$(MANDATORY_BIN)

bonus: $(BONUS_BIN)
	@if [ -t 1 ] && [ -z "$$NO_COLOR" ]; then \
		printf '\n\033[1;35m=== Bonus tests | BUFFER_SIZE=$(BUFFER_SIZE) ===\033[0m\n'; \
	else \
		printf '\n=== Bonus tests | BUFFER_SIZE=$(BUFFER_SIZE) ===\n'; \
	fi
	@./$(BONUS_BIN)

$(MANDATORY_BIN): $(MANDATORY_DIR)/get_next_line.o \
	$(MANDATORY_DIR)/get_next_line_utils.o \
	$(MANDATORY_DIR)/test_support.o $(MANDATORY_DIR)/main.o
	@printf '  LINK %s\n' "$@"
	@$(CC) $(CFLAGS) $^ -o $@

$(BONUS_BIN): $(BONUS_DIR)/get_next_line.o \
	$(BONUS_DIR)/get_next_line_utils.o \
	$(BONUS_DIR)/test_support.o $(BONUS_DIR)/main.o
	@printf '  LINK %s\n' "$@"
	@$(CC) $(CFLAGS) $^ -o $@

$(MANDATORY_DIR)/get_next_line.o: ../get_next_line.c ../get_next_line.h
	@mkdir -p $(MANDATORY_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(MANDATORY_DIR)/get_next_line_utils.o: ../get_next_line_utils.c \
	../get_next_line.h
	@mkdir -p $(MANDATORY_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(MANDATORY_DIR)/test_support.o: test_support.c test_support.h
	@mkdir -p $(MANDATORY_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(MANDATORY_DIR)/main.o: main_mandatory.c test_support.h ../get_next_line.h
	@mkdir -p $(MANDATORY_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(BONUS_DIR)/get_next_line.o: ../get_next_line_bonus.c \
	../get_next_line_bonus.h
	@mkdir -p $(BONUS_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(BONUS_DIR)/get_next_line_utils.o: ../get_next_line_utils_bonus.c \
	../get_next_line_bonus.h
	@mkdir -p $(BONUS_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(BONUS_DIR)/test_support.o: test_support.c test_support.h
	@mkdir -p $(BONUS_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

$(BONUS_DIR)/main.o: main_bonus.c test_support.h ../get_next_line_bonus.h
	@mkdir -p $(BONUS_DIR)
	@printf '  CC   %s\n' "$<"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -I.. -I. -c $< -o $@

clean:
	rm -rf .build

fclean: clean

re:
	@$(MAKE) fclean
	@$(MAKE) all BUFFER_SIZE=$(BUFFER_SIZE)

asan:
	@$(MAKE) fclean
	@$(MAKE) all BUFFER_SIZE=$(BUFFER_SIZE) \
		CFLAGS="-Wall -Wextra -Werror -g -O1 -fsanitize=address -fno-omit-frame-pointer"

help:
	@printf '%s\n' \
		'GNL test suite targets:' \
		'  make                 Build and run mandatory and bonus tests' \
		'  make mandatory       Build and run mandatory tests only' \
		'  make bonus           Build and run bonus tests only' \
		'  make clean           Remove generated objects and test binaries' \
		'  make fclean          Remove all generated build files' \
		'  make re              Clean and rebuild/run both suites' \
		'  make asan            Clean, then run both suites with AddressSanitizer' \
		'  make help            Show this help' \
		'' \
		'Variables:' \
		'  BUFFER_SIZE=42       Set the read buffer size (default: 42)'
