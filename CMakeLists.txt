cmake_minimum_required(VERSION 3.20)
project(pwlck LANGUAGES CXX)

add_executable(pwlck
	src/main.cpp
	src/command.cpp
	src/entry_list.cpp
	src/vault_file.cpp
)

find_package(nlohmann_json REQUIRED)
target_link_libraries(pwlck PRIVATE nlohmann_json::nlohmann_json)

target_compile_options(pwlck PRIVATE -Wextra -Wall)
target_compile_features(pwlck PRIVATE cxx_std_20)
