set -e

# clear 2>/dev/null || true
# cd build
# cmake ..
# make
# cd ..

rm -rf examples/coc/lang
valgrind -s --leak-check=full ./build/langmaker examples/coc

cd examples/coc/lang

sh build.sh 5
codium --extensionDevelopmentPath=/home/aboud/git/langmaker/examples/coc/lang /home/aboud/git/langmaker/examples/coc

# sh build.sh 3
# ./build/calculus-of-constructions-cli coc "$(cat ../examples/data_types.coc)"