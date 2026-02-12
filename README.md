#How to clone

```bash
git clone https://github.com/ivysotskyi/limitsflow.git
cd limitsflow
git submodule update --init --recursive
```

#How to build on Mac (brew gcc installation is a pre-requisite)

```bash
mkdir build
cd build
cmake .. -DCMAKE_CXX_COMPILER=/opt/homebrew/Cellar/gcc/15.2.0_1/bin/g++-15
make
```
