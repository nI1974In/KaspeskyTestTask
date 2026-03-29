cmake_minimum_required(VERSION 3.20)
project(KasperskyTestTask VERSION 7.7.7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS program_options)
find_package(OpenSSL REQUIRED)

set(INCLUDE_DIR ${CMAKE_SOURCE_DIR}/include)
include_directories(${INCLUDE_DIR})

set(SERVER_SOURCES
    server/server.cpp
    server/HashManager.cpp
    server/SocketServer.cpp
    server/StatsManager.cpp
)

set(CLIENT_SOURCES
    client/client.cpp
)

set(STATS_SOURCES
    stats/stats.cpp
)

add_executable(server ${SERVER_SOURCES})
target_include_directories(server PRIVATE
    ${INCLUDE_DIR}
    ${Boost_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(server PRIVATE
    Boost::program_options
    OpenSSL::SSL
    OpenSSL::Crypto
)


add_executable(client ${CLIENT_SOURCES})
target_include_directories(client PRIVATE
    ${INCLUDE_DIR}
)

target_link_libraries(client PRIVATE Boost::program_options)

add_executable(stats ${STATS_SOURCES})
target_include_directories(stats PRIVATE
    ${INCLUDE_DIR}
)