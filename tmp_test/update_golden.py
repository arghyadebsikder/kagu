import glob
import subprocess
import os

print("WARNING: Updating golden files!")

for bnl in glob.glob("tests/cases/*.bnl"):
    exp = bnl.replace(".bnl", ".expected.c")
    try:
        with open(exp, 'w') as f:
            subprocess.run(["./build/bnlangc.exe", bnl], stdout=f, stderr=subprocess.DEVNULL)
    except Exception as e:
        print(f"Error on {bnl}: {e}")

for bnl in glob.glob("tests/errors/*.bnl"):
    exp = bnl.replace(".bnl", ".expected.txt")
    try:
        with open(exp, 'w') as f:
            subprocess.run(["./build/bnlangc.exe", bnl], stdout=f, stderr=subprocess.STDOUT)
    except Exception as e:
        print(f"Error on {bnl}: {e}")

print("Update complete")
