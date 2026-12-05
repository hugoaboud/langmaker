rm langs/*.h

rm -rf build
mkdir build

cd build
cmake ..
make