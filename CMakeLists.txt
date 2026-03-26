cmake_minimum_required(VERSION 3.15)
project(Flux2 LANGUAGES CXX)

# Enforce C++17 which is widely standard for modern gRPC programs
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 1. Find the required packages (this will be handled by vcpkg)
find_package(gRPC CONFIG REQUIRED)
find_package(Protobuf CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(Crow CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# 2. Locate the grpc compiler plugin provided via vcpkg
get_target_property(GRPC_CPP_PLUGIN gRPC::grpc_cpp_plugin LOCATION)

# 3. Define properties for protoc generation
set(PROTO_FILE "flux.proto")
set(PROTO_SRC "${CMAKE_CURRENT_BINARY_DIR}/flux.pb.cc")
set(PROTO_HDR "${CMAKE_CURRENT_BINARY_DIR}/flux.pb.h")
set(GRPC_SRC "${CMAKE_CURRENT_BINARY_DIR}/flux.grpc.pb.cc")
set(GRPC_HDR "${CMAKE_CURRENT_BINARY_DIR}/flux.grpc.pb.h")

# 4. Command to compile flux.proto into C++ source files using protoc
add_custom_command(
    OUTPUT ${PROTO_SRC} ${PROTO_HDR} ${GRPC_SRC} ${GRPC_HDR}
    COMMAND protobuf::protoc
    ARGS --cpp_out=${CMAKE_CURRENT_BINARY_DIR}
         --grpc_out=${CMAKE_CURRENT_BINARY_DIR}
         --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
         -I${CMAKE_CURRENT_SOURCE_DIR}
         ${CMAKE_CURRENT_SOURCE_DIR}/${PROTO_FILE}
    DEPENDS ${PROTO_FILE}
)

# 5. Compile the generated proto/grpc headers into a linkable library
add_library(flux_proto STATIC ${PROTO_SRC} ${GRPC_SRC})
target_include_directories(flux_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(flux_proto PUBLIC gRPC::grpc++ protobuf::libprotobuf)

# 6. Finally, configure both master_grpc and worker_grpc executables!
add_executable(master_grpc master_grpc.cpp db_manager.cpp)
target_link_libraries(master_grpc PRIVATE flux_proto unofficial::sqlite3::sqlite3 Crow::Crow nlohmann_json::nlohmann_json)

add_executable(worker_grpc worker_grpc.cpp)
target_link_libraries(worker_grpc PRIVATE flux_proto)
