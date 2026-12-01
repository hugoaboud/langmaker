set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

rm -rf tmp/nesoi
cp -r examples/nesoi tmp/nesoi

valgrind -s --leak-check=full ./build/langmaker tmp/nesoi

cd tmp/nesoi
sh build.sh 5

codium --extensionDevelopmentPath=/home/aboud/git/langmaker/tmp/nesoi/vscode/ ~/git/langmaker/examples/nesoi
