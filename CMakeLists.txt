cmake_minimum_required(VERSION 3.10)
set(CMAKE_CXX_STANDARD 20)

project(yandere_scraper)

execute_process(
		COMMAND bash -c "pg_config --includedir"
		OUTPUT_VARIABLE PG_INCLUDE_PATH)

include_directories(/usr/include/libxml2 ${PG_INCLUDE_PATH})

add_executable(yandere_scraper
	main.cpp
	yandere_scraper.cpp
	yandere_db.cpp
	yandere_cli.cpp)

target_link_libraries(yandere_scraper curl xml2 pq)
