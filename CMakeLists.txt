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

# Aggiungere l'origine all'eseguibile di questo progetto.
add_executable (stock-price "src/main.cpp" "src/cli.cpp" "src/cli.hpp")
target_include_directories(stock-price PRIVATE src)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET stock-price PROPERTY CXX_STANDARD 20)
endif()

# TODO: Aggiungere i test e, se necessario, installare le destinazioni.
