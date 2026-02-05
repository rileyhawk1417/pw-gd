#!/usr/bin/env python
import os
import sys

# Try to detect the host platform automatically
if sys.platform == "linux" or sys.platform == "linux2":
    default_platform = "linux"
elif sys.platform == "darwin":
    default_platform = "macos"
elif sys.platform == "win32" or sys.platform == "msys":
    default_platform = "windows"
else:
    default_platform = "linux"

env = SConscript("godot-cpp/SConstruct")

# For reference:
# - CCFLAGS are compilation flags shared between C and C++
# - CFLAGS are for C-specific compilation flags
# - CXXFLAGS are for C++-specific compilation flags
# - CPPFLAGS are for pre-processor flags
# - CPPDEFINES are for pre-processor defines
# - LINKFLAGS are for linking flags

# Add PipeWire on Linux
if env["platform"] == "linux":
    # Use pkg-config to get PipeWire flags
    env.ParseConfig("pkg-config --cflags --libs libpipewire-0.3")
    env.Append(CPPDEFINES=["PIPEWIRE_ENABLED"])
    
    # Add C++17 support (needed for some features)
    env.Append(CXXFLAGS=["-std=c++17"])

# tweak this if you want to use different folders, or more folders, to store your source code in.
env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp")

if env["platform"] == "macos":
    library = env.SharedLibrary(
        "demo/bin/libpipewire_gd.{}.{}.framework/libpipewire_gd.{}.{}".format(
            env["platform"], env["target"], env["platform"], env["target"]
        ),
        source=sources,
    )
else:
    library = env.SharedLibrary(
        "demo/bin/libpipewire_gd{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
        source=sources,
    )

Default(library)
