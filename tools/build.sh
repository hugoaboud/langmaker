rm src/semantics/impl.cpp
rm src/styling/impl.cpp

rm -rf build
mkdir build

cd build
cmake ..
make