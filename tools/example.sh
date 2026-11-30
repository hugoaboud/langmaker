set -e

clear 2>/dev/null || true
cd build
cmake ..
make
cd ..

rm -rf tmp/sandbox
mkdir -p tmp/sandbox
cd tmp/sandbox

valgrind -s --leak-check=full ../../build/langmaker sandbox ../../examples/sandbox/syntax.ebnf ../../examples/sandbox/semantics.gsf --lss=../../examples/sandbox/style.lss

cd sandbox
sh build.sh 3
cd ..

valgrind -s --leak-check=full ./sandbox/build/sandbox-cli "$(cat ../../examples/sandbox/example.sandbox)"