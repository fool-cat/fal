# FAL (Flash Abstraction Layer) - CMake build configuration
# Standalone version: no RT-Thread dependency

cmake_minimum_required(VERSION 3.10)

project(fal LANGUAGES C)

# ==================== FAL library ====================
set(FAL_SOURCES
    src/fal.c
    src/fal_flash.c
    src/fal_partition.c
)

set(FAL_HEADERS
    inc/fal.h
    inc/fal_def.h
    inc/fal_log.h
)

add_library(fal STATIC ${FAL_SOURCES})

target_include_directories(fal PUBLIC inc)

# ==================== FAL configuration ====================
# Users MUST provide fal_cfg.h in their include path.
# Example: target_include_directories(your_app PRIVATE path/to/your_fal_cfg)
#
# The fal_cfg.h should define:
#   - FAL_FLASH_DEV_TABLE          (array of flash devices)
#   - FAL_PART_TABLE               (array of partitions, if FAL_PART_HAS_TABLE_CFG enabled)
#   - FAL_PART_HAS_TABLE_CFG       (optional, static partition table)
#   - FAL_USING_DEBUG              (optional, enable debug log)
#   - FAL_DEV_NAME_MAX             (optional, max device/partition name length)
#   - FAL_DEV_BLK_MAX              (optional, max flash device blocks)

# ==================== Options ====================
option(FAL_USING_DEBUG "Enable FAL debug output" OFF)
if(FAL_USING_DEBUG)
    target_compile_definitions(fal PRIVATE FAL_USING_DEBUG)
endif()

# ==================== Sample porting files ====================
# Uncomment and modify to include platform-specific porting examples
# target_sources(fal PRIVATE samples/porting/fal_flash_sfud_port.c)
# target_sources(fal PRIVATE samples/porting/fal_flash_stm32f2_port.c)

# ==================== Install ====================
include(GNUInstallDirs)
install(TARGETS fal
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(FILES ${FAL_HEADERS}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/fal
)
