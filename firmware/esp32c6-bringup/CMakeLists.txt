# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/../components)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Build only the components that main actually requires, so the Wi-Fi stack (whose Kconfig
# switch cannot be turned off from sdkconfig.defaults in v5.5.7) is not linked into the image.
idf_build_set_property(MINIMAL_BUILD ON)
project(sniffer_bringup)
