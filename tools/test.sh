set -e

clear 2>/dev/null || true
cd build
cmake ..
make

cd ..
valgrind -s --leak-check=full build/test

# valgrind --tool=massif --stacks=yes build/blink
# ms_print massif.out.