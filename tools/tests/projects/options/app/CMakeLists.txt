# SPDX-License-Identifier: MIT
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE alife::headers)
