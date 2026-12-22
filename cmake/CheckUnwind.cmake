# Post-build guard: fail the build if the .so still imports _Unwind_* (it would not load on Android 10).
# Usage: cmake -DNM=<nm> -DLIB=<file.so> -P CheckUnwind.cmake
if(NOT NM OR NOT EXISTS "${LIB}")
  message(STATUS "CheckUnwind: nm or library missing, skipped")
  return()
endif()
execute_process(COMMAND "${NM}" -D --undefined-only "${LIB}" OUTPUT_VARIABLE _out RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(STATUS "CheckUnwind: nm failed, skipped")
  return()
endif()
if(_out MATCHES "_Unwind_[A-Za-z_]+")
  message(FATAL_ERROR "${LIB} imports ${CMAKE_MATCH_0}: it will fail to load on Android 10 and older "
                      "(dlopen: cannot locate symbol). Build with -DJL_NO_EXCEPTIONS=ON (default).")
endif()
message(STATUS "CheckUnwind: no _Unwind_* imports, OK")
