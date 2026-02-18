## How to clone

```bash
git clone https://github.com/ivysotskyi/limitsflow.git
cd limitsflow
git submodule update --init --recursive
```

## How to build on Mac (brew gcc installation is a prerequisite)

```bash
mkdir build
cd build
cmake .. -DCMAKE_CXX_COMPILER=/opt/homebrew/Cellar/gcc/15.2.0_1/bin/g++-15
make
```

### With desktop app:
```bash
cmake .. -DBUILD_DESKTOP_CLIENT=1 -DCMAKE_PREFIX_PATH=~/Qt/6.10.2/macos/
make
```

## How to build on Windows Visual Studio

### Generate Solution
In *CmakeGui* configure:  
Where is the source code: `<path-to-limitsflow-root>`  
Where to build the binaries: `<path-to-limitsflow-root>/build`

press *Configure*, select compiler, then *Generate*.

### With desktop app:
By default, *DesktopClient* is not included into build, and the Qt dependency is not needed. If you want to include *DesktopClient* as well, set `BUILD_DESKTOP_CLIENT` and *Generate* again. It will ask for Qt6 dir. Set path to your Qt installation e.g. : `C:/Qt/6.10.2/msvc2022_64/lib/cmake/Qt6`, and press *Generate* again.

### Build
Open the generated solution in Visual Studio and build it. Use the Tests Explorer Window to run unittests.
