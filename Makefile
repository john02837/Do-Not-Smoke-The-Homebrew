BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk

all: naofume.z64

filesystem/movie.h264: assets/movie.mp4
	@mkdir -p filesystem
	$(N64_INST)/bin/videoconv64 -o filesystem --codec h264 --width 320 --quality 80 $<

$(BUILD_DIR)/naofume.dfs: filesystem/movie.h264
$(BUILD_DIR)/naofume.elf: $(BUILD_DIR)/src/main.o

naofume.z64: N64_ROM_TITLE = "NAO FUME"
naofume.z64: $(BUILD_DIR)/naofume.dfs

clean:
	rm -rf $(BUILD_DIR) filesystem naofume.z64
.PHONY: all clean

-include $(wildcard $(BUILD_DIR)/src/*.d)
