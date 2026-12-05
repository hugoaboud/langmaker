set -e

clear 2>/dev/null || true
cd build
cmake ..
make

cd ..

# the cases of the cli run the programs of the project through valgrind themselves, so a
# leak of the cli, or of a parser it wrote, fails a case as well as one of the tests
valgrind -s --leak-check=full build/test

# valgrind --tool=massif --stacks=yes build/blink
# ms_print massif.out.