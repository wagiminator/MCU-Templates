# PlatformIO: linker flags which cannot be set in platformio.ini (see makefile)
Import("env")
env.Append(LINKFLAGS = ["--xram-loc", "0x0100"])
