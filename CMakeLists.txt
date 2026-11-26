cmake_minimum_required(VERSION 3.16)
project(tpp8_nadiiko VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Підключення SQLite3 та sqlite_orm (підтримка vcpkg manifest або автоматичного завантаження через FetchContent)
find_package(SQLite3 REQUIRED)
find_package(SqliteOrm CONFIG QUIET)

if(NOT SqliteOrm_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        sqlite_orm
        GIT_REPOSITORY https://github.com/fnc12/sqlite_orm.git
        GIT_TAG v1.9.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(sqlite_orm)
endif()

add_executable(weather_orm_app
    src/main.cpp
    src/SQLiteWeatherStationRepository.cpp
    src/ObservationDataAccess.cpp
    src/RawSqliteComparison.cpp
)

target_include_directories(weather_orm_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(weather_orm_app PRIVATE
    SQLite::SQLite3
    sqlite_orm::sqlite_orm
)
