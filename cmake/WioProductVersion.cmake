include_guard(GLOBAL)

# CMake's project VERSION accepts only numeric components. Product metadata
# (including beta/RC/build suffixes) comes from the release manifest instead.
function(wio_read_product_version manifest expected_core output)
    file(READ "${manifest}" release_json)
    string(JSON product_version GET "${release_json}" version)
    string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" numeric_core "${product_version}")
    if(NOT numeric_core STREQUAL expected_core)
        message(FATAL_ERROR "CMake version ${expected_core} differs from release manifest ${product_version}")
    endif()
    set(${output} "${product_version}" PARENT_SCOPE)
endfunction()
