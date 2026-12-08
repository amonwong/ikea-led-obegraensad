import subprocess

Import("env")


def get_rev():
    try:
        return (
            subprocess.check_output(["git", "rev-parse", "--short", "HEAD"])
            .strip()
            .decode()
        )
    except Exception:
        return "unknown"


rev = get_rev()
env.Append(CPPDEFINES=[("FW_VERSION", env.StringifyMacro(rev))])
print("Firmware version (git): %s" % rev)
