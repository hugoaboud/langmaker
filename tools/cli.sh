set -e

clear 2>/dev/null || true
cd build
cmake ..
make

cd ..
valgrind -s --leak-check=full build/langmaker parser zoo examples/zoo/zoo.peg examples/zoo/zoo.gsf -e