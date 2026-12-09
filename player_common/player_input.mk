# Shared input sources and host decoder checks; independent of the mixer/SDK.
PLAYER_COMMON_DIR ?= ../player_common
HOSTCC ?= cc
OBJECTS += player_input.o player_keyboard.o
$(TARGET): player_input.o player_keyboard.o
player_input.o: $(PLAYER_COMMON_DIR)/player_input.c $(PLAYER_COMMON_DIR)/player_input.h $(PLAYER_COMMON_DIR)/player_keyboard.h Makefile
	$(CC) $(INCLUDES) $(CFLAGS) -Os -c $< -o $@
player_keyboard.o: $(PLAYER_COMMON_DIR)/player_keyboard.c $(PLAYER_COMMON_DIR)/player_keyboard.h Makefile
	$(CC) $(INCLUDES) $(CFLAGS) -Os -c $< -o $@
.PHONY: test-input player-input-clean
test-input:
	$(HOSTCC) -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined $(PLAYER_COMMON_DIR)/player_keyboard.c $(PLAYER_COMMON_DIR)/tests/player_keyboard_test.c -o player_keyboard_test
	./player_keyboard_test
	$(RM) player_keyboard_test
clean: player-input-clean
player-input-clean:
	$(RM) player_input.o player_keyboard.o player_keyboard_test
