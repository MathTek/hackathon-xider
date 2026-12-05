# Application assets are copied over the engine assets. Mirror the building
# directory first: copy_directory alone retains an atlas or scan removed from
# the sources, which could apply an old building's texture after replacement.

if(NOT IS_DIRECTORY "${SOURCE_DIR}" OR NOT OUTPUT_DIR)
    message(FATAL_ERROR "SOURCE_DIR and OUTPUT_DIR must name asset/runtime directories")
endif()

file(REAL_PATH "${SOURCE_DIR}" source_path)
file(REAL_PATH "${OUTPUT_DIR}" output_path)
if(source_path STREQUAL output_path)
    message(FATAL_ERROR "The runtime directory must differ from the source assets")
endif()

file(REMOVE_RECURSE "${OUTPUT_DIR}/building")
file(COPY "${SOURCE_DIR}/" DESTINATION "${OUTPUT_DIR}")
