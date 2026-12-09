set(ZIG_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(ZIG_EXE "${ZIG_DIR}/zig.exe")

set(CMAKE_C_COMPILER "${ZIG_EXE}" cc)
set(CMAKE_CXX_COMPILER "${ZIG_EXE}" c++)
set(CMAKE_AR "${ZIG_DIR}/zig-ar.cmd")
set(CMAKE_RANLIB "${ZIG_DIR}/zig-ranlib.cmd")
set(CMAKE_RC_COMPILER "${ZIG_DIR}/zig-rc.cmd")

set(CMAKE_C_FLAGS_INIT "-fno-sanitize=undefined")
set(CMAKE_CXX_FLAGS_INIT "-fno-sanitize=undefined")
