# Tama Habit simulator. LVGL must be the version pinned in dependencies.lock (9.5.0).
#   make -C sim test LVGL_DIR=<lvgl 9.5.0 checkout>            native walkthrough + screenshots
#   make -C sim web  LVGL_DIR=<lvgl 9.5.0 checkout> EMCC=emcc  build/sim/tama-habit.html
LVGL_DIR ?= ../managed_components/lvgl__lvgl
EMCC     ?= emcc
OUT      := ../build/sim

APP  := ../main/bd_core.c ../main/bd_backup.c ../main/bd_habit.c ../main/bd_lang.c ../main/bd_own.c ../main/bd_ui.c ../main/bd_pet.c ../main/bd_art.c ../main/bd_games.c ../main/bd_pixels.c ../main/bd_synth.c $(wildcard ../main/assets/*.c) \
        sim_main.c
LV   := $(shell find $(LVGL_DIR)/src -name '*.c' 2>/dev/null)
# Mirrors the LVGL options in sdkconfig.defaults.
DEFS := -DLV_CONF_SKIP -DLV_COLOR_DEPTH=16 -DLV_USE_STDLIB_MALLOC=1 -DLV_DEF_REFR_PERIOD=20 -DLV_USE_QRCODE=1
INC  := -I. -I../main -I$(LVGL_DIR)
HOST_OBJ := $(patsubst %.c,$(OUT)/host/%.o,$(subst ../,_/,$(APP) sim_test.c)) \
            $(patsubst $(LVGL_DIR)/%.c,$(OUT)/host/lvgl/%.o,$(LV))
WEB_OBJ  := $(patsubst %.c,$(OUT)/web/%.o,$(subst ../,_/,$(APP))) \
            $(patsubst $(LVGL_DIR)/%.c,$(OUT)/web/lvgl/%.o,$(LV))
WARN := -Wall -Wextra -Werror
SAN  ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined

.PHONY: test test-story test-home test-collection test-habits test-names test-arcade test-keys web clean check-lvgl
PARTS := test-story test-home test-collection test-habits test-names test-arcade test-keys
test: $(PARTS)
$(PARTS): test-%: check-lvgl $(OUT)/sim_test
	@mkdir -p $(OUT)/shots $(OUT)/shots-hans $(OUT)/shots-hant $(OUT)/shots-ja
	$(OUT)/sim_test $* $(OUT)/shots
	for l in hans hant ja; do $(OUT)/sim_test $* $(OUT)/shots-$$l $$l || exit 1; done
web: check-lvgl $(OUT)/tama-habit.html

check-lvgl:
	@grep -q 'LVGL_VERSION_MINOR 5' $(LVGL_DIR)/lv_version.h || { echo "Set LVGL_DIR to an LVGL 9.5.0 checkout"; exit 1; }

$(OUT)/sim_test: $(HOST_OBJ)
	$(CC) $(SAN) $^ -lm -o $@
$(OUT)/host/lvgl/%.o: $(LVGL_DIR)/%.c Makefile
	@mkdir -p $(@D)
	@$(CC) -std=gnu11 -g -O1 $(SAN) $(DEFS) $(INC) -c $< -o $@
$(OUT)/web/lvgl/%.o: $(LVGL_DIR)/%.c Makefile
	@mkdir -p $(@D)
	@$(EMCC) -std=gnu11 -O2 $(DEFS) $(INC) -c $< -o $@
.SECONDEXPANSION:
$(OUT)/host/%.o: $$(subst _/,../,%.c) Makefile
	@mkdir -p $(@D)
	$(CC) -std=gnu11 -g -O1 -MMD $(SAN) $(WARN) $(DEFS) $(INC) -c $< -o $@
$(OUT)/web/%.o: $$(subst _/,../,%.c) Makefile
	@mkdir -p $(@D)
	$(EMCC) -std=gnu11 -O2 -MMD $(WARN) $(DEFS) $(INC) -c $< -o $@

$(OUT)/tama-habit.html: $(WEB_OBJ) index.html device.svg restore.js vendor/jsQR.js pack.py
	$(EMCC) -O2 $(WEB_OBJ) -sSINGLE_FILE=1 -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1 \
	    -sMODULARIZE=1 -sEXPORT_NAME=TamaHabit -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP16,ccall -o $(OUT)/sim.js
	python3 pack.py index.html $@ DEVICE_SVG=device.svg SIM_JS=$(OUT)/sim.js JSQR=vendor/jsQR.js RESTORE_JS=restore.js
clean:
	rm -rf $(OUT)
-include $(shell find $(OUT) -name '*.d' 2>/dev/null)
