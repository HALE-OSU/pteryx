Import("env")
import platform

if platform.system() == "Windows":
    env.Append(LIBS=["ws2_32"])