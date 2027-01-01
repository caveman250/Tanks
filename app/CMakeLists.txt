cmake_minimum_required(VERSION 3.28)
set(CMAKE_CXX_STANDARD 23)

set(ROOT_DIR ../spark)
include(include/Spark)

###### Includes ######
include_directories(src)

setup_spark_target(Tanks false ${CMAKE_CURRENT_SOURCE_DIR}/unity.conf)
setup_spark_networking(Tanks)

if (PACKAGE_BUILD)
    set_target_properties(Tanks PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output$<0:>")
endif ()

#target_compile_options(Tanks PUBLIC -fsanitize=address)
#target_link_options(Tanks PUBLIC -fsanitize=address)