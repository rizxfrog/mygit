cmake_minimum_required(VERSION 4.00)

# 必须在 project() 之前设置 VCPKG_TARGET_TRIPLET
# 根据编译器选择对应的 triplet
if(MSVC)
    set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "")
elseif(MINGW)
    # MinGW 需要使用 MinGW 编译的库
    # 注意：vcpkg 的 x64-mingw-static 可能不可用
    # 如果编译失败，请尝试：
    # 1. 安装 MinGW 静态库：vcpkg install zlib:x64-mingw-static openssl:x64-mingw-static
    # 2. 或使用动态库：取消下面的注释，并安装 x64-mingw-dynamic
    set(VCPKG_TARGET_TRIPLET "x64-mingw-static" CACHE STRING "")
    
    # 如果 x64-mingw-static 不可用，取消下面的注释使用动态库
    # set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "")
    # message(WARNING "使用 MinGW 动态库，将产生 DLL 依赖")
endif()

project(mygit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
#set(DCMAKE_TOOLCHAIN_FILE "D:/tools/vcpkg/scripts/buildsystems/vcpkg.cmake")

# ======================
# 静态链接 CRT (MSVC)
# ======================
if(MSVC)
    foreach(flag_var
            CMAKE_C_FLAGS_RELEASE CMAKE_C_FLAGS_DEBUG
            CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL
            CMAKE_CXX_FLAGS_RELEASE CMAKE_CXX_FLAGS_DEBUG
            CMAKE_CXX_FLAGS_RELWITHDEBINFO CMAKE_CXX_FLAGS_MINSIZEREL)
        if(${flag_var} MATCHES "/MD")
            string(REGEX REPLACE "/MD" "/MT" ${flag_var} "${${flag_var}}")
        endif()
    endforeach()
endif()

# ======================
# vcpkg 提供的库
# ======================
# 检查是否使用了正确的 triplet
if(MINGW)
    message(STATUS "========================================")
    message(STATUS "使用 MinGW 编译器")
    message(STATUS "VCPKG_TARGET_TRIPLET: ${VCPKG_TARGET_TRIPLET}")
    message(STATUS "========================================")
    message(STATUS "如果链接失败，请清除 CMake 缓存：")
    message(STATUS "  CLion: File -> Invalidate Caches -> Invalidate and Restart")
    message(STATUS "  或删除 cmake-build-debug 目录")
    message(STATUS "========================================")
endif()

find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(cxxopts CONFIG REQUIRED)

# 调试：检查实际链接的库文件
if(MINGW)
    if(TARGET OpenSSL::SSL)
        get_target_property(OPENSSL_SSL_LOCATION OpenSSL::SSL IMPORTED_LOCATION_DEBUG)
        if(NOT OPENSSL_SSL_LOCATION)
            get_target_property(OPENSSL_SSL_LOCATION OpenSSL::SSL IMPORTED_LOCATION)
        endif()
        if(OPENSSL_SSL_LOCATION)
            message(STATUS "OpenSSL::SSL 库路径: ${OPENSSL_SSL_LOCATION}")
            if(OPENSSL_SSL_LOCATION MATCHES "\\.a$")
                message(STATUS "  ✓ 静态库 (.a)")
            elseif(OPENSSL_SSL_LOCATION MATCHES "\\.lib$")
                message(STATUS "  ⚠ MSVC 库文件 (.lib)，可能不是静态库")
            elseif(OPENSSL_SSL_LOCATION MATCHES "\\.dll$")
                message(STATUS "  ✗ 动态库 (.dll)")
            endif()
        endif()
    endif()
    
    if(TARGET ZLIB::ZLIB)
        get_target_property(ZLIB_LOCATION ZLIB::ZLIB IMPORTED_LOCATION_DEBUG)
        if(NOT ZLIB_LOCATION)
            get_target_property(ZLIB_LOCATION ZLIB::ZLIB IMPORTED_LOCATION)
        endif()
        if(ZLIB_LOCATION)
            message(STATUS "ZLIB::ZLIB 库路径: ${ZLIB_LOCATION}")
            if(ZLIB_LOCATION MATCHES "\\.a$")
                message(STATUS "  ✓ 静态库 (.a)")
            elseif(ZLIB_LOCATION MATCHES "\\.lib$")
                message(STATUS "  ⚠ MSVC 库文件 (.lib)，可能不是静态库")
            elseif(ZLIB_LOCATION MATCHES "\\.dll$")
                message(STATUS "  ✗ 动态库 (.dll)")
            endif()
        endif()
    endif()
endif()

# 静态链接 OpenSSL 需要这个宏
add_compile_definitions(OPENSSL_USE_STATIC_LIBS)

# ======================
# 源文件
# ======================
set(CORE_SOURCES
        src/core/add.cpp
        src/core/commit.cpp
        src/core/status.cpp
)

set(CLI_SOURCES
        src/cli/init.cpp
        src/cli/branch.cpp
        src/cli/merge.cpp
        src/cli/log.cpp
)

set(STORAGE_SOURCES
        src/storage/object_manager.cpp
        src/storage/file_manager.cpp
        src/storage/hash_manager.cpp
)

set(UTILS_SOURCES
        src/utils/logger.cpp
        src/utils/config_parser.cpp
)

# ======================
# 可执行文件
# ======================
add_executable(mygit
        main.cpp
        ${CORE_SOURCES}
        ${CLI_SOURCES}
        ${STORAGE_SOURCES}
        ${UTILS_SOURCES}
)

# ======================
# 头文件目录
# ======================
target_include_directories(mygit
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ======================
# 链接静态库
# ======================
if(MINGW)
    # MinGW 需要明确指定静态库路径
    # 因为 vcpkg 的 CMake 配置可能仍然链接动态库
    # 尝试从环境变量或常见路径获取 vcpkg 安装目录
    if(DEFINED ENV{VCPKG_ROOT})
        set(VCPKG_INSTALLED_DIR "$ENV{VCPKG_ROOT}/installed/x64-mingw-static")
    else()
        # 默认路径，根据实际情况修改
        set(VCPKG_INSTALLED_DIR "D:/tools/vcpkg/installed/x64-mingw-static")
    endif()
    
    message(STATUS "MinGW 静态链接：查找库文件")
    message(STATUS "  vcpkg 目录: ${VCPKG_INSTALLED_DIR}")
    
    # 查找实际的库文件（可能在不同的位置或不同的文件名）
    # 尝试多个可能的文件名和路径
    file(GLOB SSL_LIBS_DEBUG 
        "${VCPKG_INSTALLED_DIR}/debug/lib/libssl.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/ssl.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/*ssl*.a"
    )
    file(GLOB CRYPTO_LIBS_DEBUG 
        "${VCPKG_INSTALLED_DIR}/debug/lib/libcrypto.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/crypto.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/*crypto*.a"
    )
    file(GLOB ZLIB_LIBS_DEBUG 
        "${VCPKG_INSTALLED_DIR}/debug/lib/libz.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/zlib.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/*zlib*.a"
        "${VCPKG_INSTALLED_DIR}/debug/lib/*z*.a"
    )
    
    file(GLOB SSL_LIBS_RELEASE 
        "${VCPKG_INSTALLED_DIR}/lib/libssl.a"
        "${VCPKG_INSTALLED_DIR}/lib/ssl.a"
        "${VCPKG_INSTALLED_DIR}/lib/*ssl*.a"
    )
    file(GLOB CRYPTO_LIBS_RELEASE 
        "${VCPKG_INSTALLED_DIR}/lib/libcrypto.a"
        "${VCPKG_INSTALLED_DIR}/lib/crypto.a"
        "${VCPKG_INSTALLED_DIR}/lib/*crypto*.a"
    )
    file(GLOB ZLIB_LIBS_RELEASE 
        "${VCPKG_INSTALLED_DIR}/lib/libz.a"
        "${VCPKG_INSTALLED_DIR}/lib/zlib.a"
        "${VCPKG_INSTALLED_DIR}/lib/*zlib*.a"
        "${VCPKG_INSTALLED_DIR}/lib/*z*.a"
    )
    
    # 选择第一个找到的文件
    list(GET SSL_LIBS_DEBUG 0 SSL_STATIC_LIB_DEBUG)
    list(GET CRYPTO_LIBS_DEBUG 0 CRYPTO_STATIC_LIB_DEBUG)
    list(GET ZLIB_LIBS_DEBUG 0 ZLIB_STATIC_LIB_DEBUG)
    
    list(GET SSL_LIBS_RELEASE 0 SSL_STATIC_LIB_RELEASE)
    list(GET CRYPTO_LIBS_RELEASE 0 CRYPTO_STATIC_LIB_RELEASE)
    list(GET ZLIB_LIBS_RELEASE 0 ZLIB_STATIC_LIB_RELEASE)
    
    # 如果 Debug 版本不存在，使用 Release 版本
    if(NOT SSL_STATIC_LIB_DEBUG)
        set(SSL_STATIC_LIB_DEBUG ${SSL_STATIC_LIB_RELEASE})
    endif()
    if(NOT CRYPTO_STATIC_LIB_DEBUG)
        set(CRYPTO_STATIC_LIB_DEBUG ${CRYPTO_STATIC_LIB_RELEASE})
    endif()
    if(NOT ZLIB_STATIC_LIB_DEBUG)
        set(ZLIB_STATIC_LIB_DEBUG ${ZLIB_STATIC_LIB_RELEASE})
    endif()
    
    if(SSL_STATIC_LIB_DEBUG AND CRYPTO_STATIC_LIB_DEBUG AND ZLIB_STATIC_LIB_DEBUG)
        message(STATUS "  找到静态库:")
        message(STATUS "    SSL: ${SSL_STATIC_LIB_DEBUG}")
        message(STATUS "    Crypto: ${CRYPTO_STATIC_LIB_DEBUG}")
        message(STATUS "    ZLIB: ${ZLIB_STATIC_LIB_DEBUG}")
        
        # 直接链接静态库文件（使用生成器表达式处理 Debug/Release）
        target_link_libraries(mygit PRIVATE
            $<$<CONFIG:Debug>:${SSL_STATIC_LIB_DEBUG}>
            $<$<CONFIG:Release>:${SSL_STATIC_LIB_RELEASE}>
            $<$<CONFIG:Debug>:${CRYPTO_STATIC_LIB_DEBUG}>
            $<$<CONFIG:Release>:${CRYPTO_STATIC_LIB_RELEASE}>
            $<$<CONFIG:Debug>:${ZLIB_STATIC_LIB_DEBUG}>
            $<$<CONFIG:Release>:${ZLIB_STATIC_LIB_RELEASE}>
            cxxopts::cxxopts
        )
        
        # 添加头文件目录
        target_include_directories(mygit PRIVATE
            ${VCPKG_INSTALLED_DIR}/include
        )
    else()
        message(WARNING "未找到所有静态库文件，回退到使用 vcpkg 目标")
        message(WARNING "  SSL: ${SSL_STATIC_LIB_DEBUG}")
        message(WARNING "  Crypto: ${CRYPTO_STATIC_LIB_DEBUG}")
        message(WARNING "  ZLIB: ${ZLIB_STATIC_LIB_DEBUG}")
        
        # 回退到使用 vcpkg 目标
        target_link_libraries(mygit PRIVATE
            OpenSSL::SSL
            OpenSSL::Crypto
            ZLIB::ZLIB
            cxxopts::cxxopts
        )
    endif()
else()
    # MSVC 使用 vcpkg 目标
    target_link_libraries(mygit PRIVATE
        OpenSSL::SSL
        OpenSSL::Crypto
        ZLIB::ZLIB
        cxxopts::cxxopts
    )
endif()

# ======================
# Windows 静态链接配置（生成单 exe，无需 DLL）
# ======================
if(WIN32)
    if(MSVC)
        # MSVC 静态链接配置
        set_target_properties(mygit PROPERTIES
                LINK_FLAGS "/INCREMENTAL:NO"
                MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
        
        # 添加必要的 Windows 系统库（静态链接）
        target_link_libraries(mygit PRIVATE
                crypt32.lib
                ws2_32.lib
        )
    elseif(MINGW)
        # MinGW 静态链接配置
        # 注意：-static 会强制所有库静态链接
        target_link_options(mygit PRIVATE
                -static
                -static-libgcc
                -static-libstdc++
                -Wl,-Bstatic  # 强制静态链接所有库
        )
        
        # MinGW 添加 Windows 系统库
        target_link_libraries(mygit PRIVATE
                -lcrypt32
                -lws2_32
        )
        
        # 确保不使用动态库
        # 如果 vcpkg 提供了动态库，我们需要明确指定静态库路径
        message(STATUS "MinGW 静态链接配置已启用")
    endif()
endif()
