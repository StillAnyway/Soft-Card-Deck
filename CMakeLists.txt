cmake_minimum_required(VERSION 3.29.3)

project(SoftCardDeck LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)
option(SAAT_AATH_HEADLESS_ONLY "Build only the Saat Aath engine and tests (no SFML GUI)" OFF)

add_library(SaatAathEngine STATIC
	"src/games/saat_aath/Rules.cpp"
	"src/games/saat_aath/Game.cpp"
	"src/games/saat_aath/Bot.cpp"
)
target_include_directories(SaatAathEngine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(SaatAathEngine PUBLIC cxx_std_17)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
	target_compile_options(SaatAathEngine PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(NOT SAAT_AATH_HEADLESS_ONLY)
	if(EXISTS "${CMAKE_BINARY_DIR}/conan_toolchain.cmake")
		include("${CMAKE_BINARY_DIR}/conan_toolchain.cmake")
	endif()
	if(APPLE AND CMAKE_OSX_SYSROOT STREQUAL "macosx")
		execute_process(
			COMMAND xcrun --show-sdk-path
			OUTPUT_VARIABLE SAAT_APPLE_SDK_PATH
			OUTPUT_STRIP_TRAILING_WHITESPACE
			RESULT_VARIABLE SAAT_APPLE_SDK_RESULT
		)
		if(SAAT_APPLE_SDK_RESULT EQUAL 0 AND EXISTS "${SAAT_APPLE_SDK_PATH}")
			set(CMAKE_OSX_SYSROOT "${SAAT_APPLE_SDK_PATH}" CACHE STRING "" FORCE)
		endif()
	endif()
	find_package(SFML REQUIRED)

	add_executable(SoftCardDeck
		"src/main.cpp"
		"src/constants/Card_Constants.cpp"
		"src/models/Card/Card.cpp"
		"src/models/Deck/Deck.cpp"
		"src/models/Board/Board.cpp"
		"src/utils/UUID/UUID.cpp"
		"src/views/Card/Card.cpp"
		"src/views/Deck/Deck.cpp"
		"src/views/Board/Board.cpp"
		"src/views/shared/AssetCache.cpp"
		"src/views/shared/UI.cpp"
		"src/views/SaatAath/RulesPage.cpp"
		"src/views/SaatAath/SaatAathView.cpp"
		"src/views/Sandbox/SandboxScreen.cpp"
		"src/views/App/App.cpp"
	)
	target_include_directories(SoftCardDeck PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
	target_link_libraries(SoftCardDeck PRIVATE SaatAathEngine sfml::sfml)

	add_custom_command(TARGET SoftCardDeck POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/assets"
			"$<TARGET_FILE_DIR:SoftCardDeck>/assets"
		COMMENT "Copying card assets and fonts next to SoftCardDeck"
	)
endif()

if(BUILD_TESTING)
	add_executable(SaatAathTests "tests/SaatAathTests.cpp")
	target_link_libraries(SaatAathTests PRIVATE SaatAathEngine)
	target_compile_features(SaatAathTests PRIVATE cxx_std_17)
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
		target_compile_options(SaatAathTests PRIVATE -Wall -Wextra -Wpedantic)
	endif()
	add_test(NAME SaatAathTests COMMAND SaatAathTests)
endif()
