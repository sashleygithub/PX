# Fails if a source file includes from a layer to its right:
#   engine  <-  model  <-  render  <-  ui
# Run by ctest as `cmake -DSRC=<src folder> -P CheckLayers.cmake`.

set(layers engine model render ui)
set(errors "")

foreach(layer IN LISTS layers)
    list(FIND layers ${layer} rank)
    file(GLOB_RECURSE files "${SRC}/${layer}/*.h" "${SRC}/${layer}/*.cpp" "${SRC}/${layer}/*.mm")
    foreach(file IN LISTS files)
        file(STRINGS "${file}" includes REGEX "^[ \t]*#[ \t]*include[ \t]*\"")
        foreach(line IN LISTS includes)
            foreach(other IN LISTS layers)
                list(FIND layers ${other} otherRank)
                if(otherRank GREATER rank AND line MATCHES "\"${other}/")
                    file(RELATIVE_PATH rel "${SRC}" "${file}")
                    string(APPEND errors "  ${rel}: ${line}\n")
                endif()
            endforeach()
        endforeach()
    endforeach()
endforeach()

if(errors)
    message(FATAL_ERROR "A layer includes from a layer to its right:\n${errors}")
endif()
message(STATUS "Layers are in order.")
