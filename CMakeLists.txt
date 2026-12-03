# CMakeList.txt: progetto CMake per stock-price. Includere l'origine e definire
# qui la logica specifica del progetto.
#
cmake_minimum_required (VERSION 3.10)

# Abilita Ricaricamento rapido per i compilatori MSVC, se supportato.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("stock-price")

# 1. Cerca qui i pacchetti esterni installati da vcpkg (es. find_package(cpr CONFIG REQUIRED) e nlohmann_json).
#    Conviene metterli subito dopo project(), prima di definire i target che li useranno.
find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
# 2. Aggiungere i file sorgente all'eseguibile (includi anche "src/stock_client.cpp" e "src/stock_client.hpp").
add_executable (stock-price "src/main.cpp" "src/cli.cpp" "src/cli.hpp" "src/stock_client.cpp" "src/stock_client.hpp")
target_include_directories(stock-price PRIVATE src)

# 3. Collega qui le librerie trovate al target `stock-price` con target_link_libraries(stock-price PRIVATE ...).
#    Deve stare DOPO add_executable(), perche' il target `stock-price` deve gia' esistere.
target_link_libraries(
  stock-price PRIVATE
  cpr::cpr
  nlohmann_json::nlohmann_json
  )
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET stock-price PROPERTY CXX_STANDARD 20)
endif()

# TODO: Aggiungere i test e, se necessario, installare le destinazioni.
