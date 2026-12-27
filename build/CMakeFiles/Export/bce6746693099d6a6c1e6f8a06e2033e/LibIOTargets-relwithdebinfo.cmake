#----------------------------------------------------------------
# Generated CMake target import file for configuration "RelWithDebInfo".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "LibIO::LibIO" for configuration "RelWithDebInfo"
set_property(TARGET LibIO::LibIO APPEND PROPERTY IMPORTED_CONFIGURATIONS RELWITHDEBINFO)
set_target_properties(LibIO::LibIO PROPERTIES
  IMPORTED_IMPLIB_RELWITHDEBINFO "${_IMPORT_PREFIX}/lib/LibIO.lib"
  )

list(APPEND _cmake_import_check_targets LibIO::LibIO )
list(APPEND _cmake_import_check_files_for_LibIO::LibIO "${_IMPORT_PREFIX}/lib/LibIO.lib" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
