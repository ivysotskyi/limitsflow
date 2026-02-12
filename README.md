#How to clone

git clone  git@github.com:ivysotskyi/limitsflow.git
git submodule add https://github.com/google/googletest.git external/googletest

#How to build on Mac (brew gcc installation is a pre-requisite)
mkdir build
cd build
cmake .. -DCMAKE_CXX_COMPILER=/opt/homebrew/Cellar/gcc/15.2.0_1/bin/g++-15 -DCMAKE_C_COMPILER=/opt/homebrew/Cellar/gcc/15.2.0_1/bin/gcc-15
make
