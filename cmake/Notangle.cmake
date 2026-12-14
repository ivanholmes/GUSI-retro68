if(NOT NOTANGLE OR NOT CHUNK OR NOT INPUT OR NOT OUTPUT)
    message(FATAL_ERROR "Notangle.cmake requires NOTANGLE, CHUNK, INPUT and OUTPUT")
endif()
get_filename_component(outdir "${OUTPUT}" DIRECTORY)
file(MAKE_DIRECTORY "${outdir}")
execute_process(
    COMMAND "${NOTANGLE}" -c++ -L -t "-R${CHUNK}" "${INPUT}"
    OUTPUT_FILE "${OUTPUT}"
    RESULT_VARIABLE result
    ERROR_VARIABLE err
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "notangle failed for ${CHUNK}: ${err}")
endif()
