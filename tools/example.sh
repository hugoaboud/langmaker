set -e

clear 2>/dev/null || true
cd build
cmake ..
make
cd ..

# the manifest of the example names the project, its languages and their files
rm -rf tmp/cfg
cp -r examples/cfg tmp/cfg

valgrind -s --leak-check=full ./build/langmaker tmp/cfg

cd tmp/cfg/lang
sh build.sh 3
cd ../../..

# a project builds one CLI for every language it declares
CLI=$(ls tmp/cfg/lang/build/*-cli | head -1)

valgrind -s --leak-check=full "./$CLI" cfg "$(cat examples/cfg/examples/simple.cfg)"
