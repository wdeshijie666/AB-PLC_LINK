set(_vision_plc_sources
    src/error.cpp
    src/memory_transport.cpp
    src/vision_plc_driver.cpp
)

if(VISION_PLC_BUILD_SHARED)
    add_library(vision_plc_driver SHARED ${_vision_plc_sources})
    target_compile_definitions(vision_plc_driver PRIVATE VISION_PLC_DRIVER_EXPORTS)
    target_compile_definitions(vision_plc_driver PUBLIC VISION_PLC_BUILD_SHARED)
else()
    add_library(vision_plc_driver STATIC ${_vision_plc_sources})
endif()

add_library(VisionPlc::vision_plc_driver ALIAS vision_plc_driver)

target_include_directories(vision_plc_driver
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(vision_plc_driver PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(vision_plc_driver PUBLIC /utf-8)
endif()

if(VISION_PLC_ENABLE_LIBPLCTAG)
    find_path(LIBPLCTAG_INCLUDE_DIR NAMES libplctag.h
        HINTS "${THIRD_PARTY_LIBRARY_DIR}/libplctag/include")
    find_library(LIBPLCTAG_LIBRARY NAMES plctag
        HINTS "${THIRD_PARTY_LIBRARY_DIR}/libplctag/lib")

    if(LIBPLCTAG_INCLUDE_DIR AND LIBPLCTAG_LIBRARY)
        target_sources(vision_plc_driver PRIVATE src/libplctag_transport.cpp)
        target_include_directories(vision_plc_driver PRIVATE ${LIBPLCTAG_INCLUDE_DIR})
        target_link_libraries(vision_plc_driver PUBLIC ${LIBPLCTAG_LIBRARY})
        target_compile_definitions(vision_plc_driver PUBLIC VISION_PLC_HAS_LIBPLCTAG=1)
        set(VISION_PLC_HAS_LIBPLCTAG ON PARENT_SCOPE)
    else()
        message(WARNING "VISION_PLC_ENABLE_LIBPLCTAG=ON but libplctag not found")
    endif()
endif()

install(TARGETS vision_plc_driver EXPORT VisionPlcDriverTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)
