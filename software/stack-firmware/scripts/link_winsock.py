Import("env")
import platform

if platform.system() == "Windows":
    env.Append(LIBS=["ws2_32"])

# easywsclient ships example programs that don't compile
env.AddBuildMiddleware(lambda env, node: None, "*example-client*")
